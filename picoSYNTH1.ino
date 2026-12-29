// picoSYNTH1 for Raspberry Pi Pico 2 / RP2350.
// Core 0: USB MIDI + UART MIDI, and helps with voices. Core 1: synth engine + I2S.
//
// Arduino IDE (Earle Philhower "Raspberry Pi Pico/RP2040/RP2350" core):
//   Board: Raspberry Pi Pico 2    USB Stack: Adafruit TinyUSB
//   Flash Size: 4MB (Sketch: 2MB, FS: 2MB)   for preset banks in flash (banks.h)
//   CPU Speed: 250 MHz (overclock)    Optimize: -O3
//
// I2S DAC (PCM5102 etc.): DIN = GP9, BCK = GP10, LRCK = GP11
// DIN/TRS MIDI in (through an opto-isolator): GP1
//
// Load .sy1 files: open sy1_controller.html (the panel) in Chrome or Edge.
// MIDI CC map: CC_MAP.md (CC 7 = volume).
// USB serial (115200): n / p = next / previous preset, t = test note on/off

#include <Adafruit_TinyUSB.h>
#include <I2S.h>
#include <MIDI.h>              // "MIDI Library" by Francois Best (Forty Seven Effects)
#include <pico/util/queue.h>
#include <hardware/sync.h>
#include "hardware/vreg.h"
#include "hardware/clocks.h"
#include "hardware/structs/qmi.h"

// Keep types above the first function: the Arduino IDE puts its prototypes there
struct Msg { uint8_t status, d1, d2; int32_t value; };
#define MSG_PARAM 0xF6                       // any parameter, full value

extern "C" {
#include "src/engine/s1_synth.h"
#include "src/engine/s1_patch.h"
}
#define BANK_PAYLOAD 226
#include "src/factory500.h"
#include "src/cc_map.h"

#define PIN_I2S_DATA 9
#define PIN_I2S_BCLK 10        // LRCK is BCLK + 1
#define PIN_MIDI_RX  1
#define SAMPLE_RATE  44100
#define BLOCK        128
// MIDI input channel for both USB and serial (DIN/TRS) MIDI: 1..16, or 0 to listen on all channels.
// The web editor and the hardware panel work whatever this is set to.
#define MIDI_CHANNEL 0
#define OUT_GAIN     1.0f
#define DELAY_LEN    32768u    // 0.74 s per side, 128 KB
#define CHORUS_LEN   4096u
#define USE_PANEL    1         // OLED + encoder + 3 pots (ui.h); 0 to build without
#define VOICES 16              // the ceiling; heavy patches get fewer (see the overload guard)

#define SYS_CLOCK_HZ 350000000u

void apply_overclock(void) {
    vreg_set_voltage(VREG_VOLTAGE_1_30);
    sleep_ms(10);

    set_sys_clock_hz(SYS_CLOCK_HZ, false);
}

static s1_synth synth;
static int16_t delayBuf[2 * DELAY_LEN];
static float chorusBuf[2 * CHORUS_LEN];
static float bufL[BLOCK], bufR[BLOCK];

static I2S i2s(OUTPUT);
static Adafruit_USBD_MIDI usbMidi;

static queue_t midiQueue;
static volatile bool ready = false;
static volatile uint32_t loadPercent = 0, i2sFailed = 0;
static volatile int currentPreset = 0;      // -1: a patch loaded from the browser
static char currentName[S1_NAME_LEN];

// A .sy1 file sent as SysEx: F0 7D 50 32 01 <7-bit text> F7
#define MSG_PATCH 0xF4                       // internal queue message, not MIDI
#define SYSEX_MAX 4096
static s1_patch incoming;                    // core 0 fills, core 1 reads
static volatile bool patchPending = false;

// A patch read request: core 1 copies the patch, core 0 sends it
#define MSG_DUMP 0xF5
static int32_t dumpValues[S1_NPARAMS];
static char dumpName[S1_NAME_LEN];
static volatile bool dumpReady = false;

// ------------------------------------------------------------ presets (core 1)
static void loadPreset(int n) {
  n = (n + (int)FACTORY500_COUNT) % (int)FACTORY500_COUNT;
  const uint8_t *r = FACTORY500[n];          // [28..225]: 99 values, int16 LE
  int32_t values[S1_NPARAMS];
  for (int i = 0; i < S1_NPARAMS; i++)
    values[i] = (int16_t)(r[28 + 2 * i] | (r[29 + 2 * i] << 8));
  for (int i = 86; i <= 89; i++)
    if (values[i] != -1) values[i] &= 0xFFFF;
  s1_set_patch(&synth, values);
  memset(currentName, 0, sizeof currentName);
  memcpy(currentName, r + 4, 24);
  currentPreset = n;
}

static void controlChange(uint8_t cc, uint8_t v) {
  if (cc == 7) { s1_set_volume(&synth, v / 127.0f); return; }
  const uint8_t p = CC_PARAM[cc & 127];
  if (p == 255) { s1_control_change(&synth, cc, v); return; }   // wheel, pedal, all off...
  const int32_t lo = s1_param_min[p], range = s1_param_max[p] - lo;
  s1_set_param(&synth, p, lo + (v * range + 63) / 127);
}

static void apply(const Msg &m) {
  const uint8_t type = m.status & 0xF0;
  if (m.status == MSG_PATCH) {
    s1_set_patch(&synth, incoming.values);
    memcpy(currentName, incoming.name, sizeof currentName);
    currentPreset = m.value;              // -1: sent by the editor, not from a bank
    __dmb();
    patchPending = false;
    return;
  }
  if (m.status == MSG_PARAM) { s1_set_param(&synth, m.d1, m.value); return; }
  if (m.status == MSG_DUMP) {
    for (int i = 0; i < S1_NPARAMS; i++) dumpValues[i] = s1_get_param(&synth, i);
    memcpy(dumpName, currentName, sizeof dumpName);
    __dmb();
    dumpReady = true;
    return;
  }
  if (m.status == 0xF8) { s1_clock(&synth, S1_CLOCK_TICK); return; }
  if (m.status == 0xFA) { s1_clock(&synth, S1_CLOCK_START); return; }
  if (m.status == 0xFC) { s1_clock(&synth, S1_CLOCK_OFF); return; }
  switch (type) {
    case 0x80: s1_note_off(&synth, m.d1); break;
    case 0x90: s1_note_on(&synth, m.d1, m.d2); break;   // velocity 0 = off
    case 0xB0: controlChange(m.d1, m.d2); break;
    case 0xD0: s1_pressure(&synth, m.d1); break;
    case 0xE0: s1_pitch_bend(&synth, m.d1 | (m.d2 << 7)); break;
  }
}

// ------------------------------------------------------------ voices on both cores
// Core 1 posts a job every 16 samples; both cores take voices from it one at a time.
// If core 0 is busy with MIDI or USB, core 1 simply takes them all.
static spin_lock_t *voiceLock;
static volatile int jobNext = 0, jobCount = 0, jobDone = 0, jobFrames = 0;
static volatile bool jobHelped = false;
static uint8_t jobVoice[S1_MAX_VOICES];
static float helpL[S1_CHUNK], helpR[S1_CHUNK];          // core 0's share

static bool __not_in_flash_func(renderNextVoice)(float *L, float *R, bool helper) {
  if (jobNext >= jobCount) return false;
  uint32_t irq = spin_lock_blocking(voiceLock);
  if (jobNext >= jobCount) { spin_unlock(voiceLock, irq); return false; }
  const int voice = jobVoice[jobNext++], n = jobFrames;
  spin_unlock(voiceLock, irq);
  s1_render_voice(&synth, voice, L, R, n);
  irq = spin_lock_blocking(voiceLock);
  if (helper) jobHelped = true;
  jobDone = jobDone + 1;
  spin_unlock(voiceLock, irq);
  return true;
}

static inline void helpRender() {                        // core 0
  while (renderNextVoice(helpL, helpR, true)) {}
}

static void __not_in_flash_func(renderVoices)(s1_synth *s, float *L, float *R, int n) {   // core 1
  int count = 0;
  for (int i = 0; i < s->cfg.max_voices; i++)
    if (s->voice[i].active) jobVoice[count++] = i;
  if (!count) return;
  for (int i = 0; i < n; i++) helpL[i] = helpR[i] = 0.0f;
  uint32_t irq = spin_lock_blocking(voiceLock);
  jobFrames = n; jobHelped = false; jobDone = 0; jobNext = 0; jobCount = count;
  spin_unlock(voiceLock, irq);
  while (renderNextVoice(L, R, false)) {}
  while (jobDone < count) tight_loop_contents();
  __dmb();
  if (jobHelped)
    for (int i = 0; i < n; i++) { L[i] += helpL[i]; R[i] += helpR[i]; }
}

// Too close to the deadline: drop one voice (a released one first, else the oldest) before it crackles
static void dropVoice() {
  int pick = -1;
  for (int i = 0; i < synth.cfg.max_voices; i++) {
    const s1_voice &v = synth.voice[i];
    if (!v.active) continue;
    if (pick < 0) { pick = i; continue; }
    const s1_voice &p = synth.voice[pick];
    if (v.gate != p.gate ? !v.gate : v.age < p.age) pick = i;
  }
  if (pick >= 0 && s1_active_voices(&synth) > 1) synth.voice[pick].active = synth.voice[pick].gate = 0;
}

// ------------------------------------------------------------ audio (core 1)
static inline int16_t toSample(float x) {
  x *= OUT_GAIN;
  const float a = fabsf(x);
  if (a > 0.75f) x = copysignf(1.0f - 0.0625f / (a - 0.5f), x);   // soft limit
  return (int16_t)(x * 32767.0f);
}

void setup1() {
  while (!ready) delay(1);
  s1_config cfg = {};
  cfg.sample_rate = SAMPLE_RATE;
  cfg.max_voices = VOICES;
  cfg.delay_buf = delayBuf;
  cfg.delay_len = DELAY_LEN;
  cfg.chorus_buf = chorusBuf;
  cfg.chorus_len = CHORUS_LEN;
  cfg.voices_fn = renderVoices;
  s1_init(&synth, &cfg);
  s1_set_volume(&synth, 1.0f);
  loadPreset(0);

  i2s.setBCLK(PIN_I2S_BCLK);
  i2s.setDATA(PIN_I2S_DATA);
  i2s.setBitsPerSample(16);
  i2s.setBuffers(4, BLOCK);                 // about 6 ms of output buffering
  if (!i2s.begin(SAMPLE_RATE)) i2sFailed = 1;
}

void loop1() {
  Msg m;
  while (queue_try_remove(&midiQueue, &m)) apply(m);

  const uint32_t t0 = micros();
  s1_render(&synth, bufL, bufR, BLOCK);
  const uint32_t used = micros() - t0;
  loadPercent = used * 100u / (BLOCK * 1000000u / SAMPLE_RATE);
  static uint8_t late = 0;
  if (loadPercent <= 90) late = 0;
  else if (++late >= 2) { dropVoice(); late = 0; }

  for (int i = 0; i < BLOCK; i++)
    i2s.write16(toSample(bufL[i]), toSample(bufR[i]));
}

// ------------------------------------------------------------ MIDI (core 0)
static bool send(uint8_t s, uint8_t d1, uint8_t d2, int32_t value = 0) {
  const Msg m = { s, d1, d2, value };
  return queue_try_add(&midiQueue, &m);
}

// TinyUSB's buffer is small: write byte by byte, waiting for room
static void sysexOut(const uint8_t *d, int n) {
  const uint32_t t0 = millis();
  for (int i = 0; i < n && millis() - t0 < 200; )
    if (usbMidi.write(d[i])) i++; else { helpRender(); yield(); }
}

// reply: F0 7D 50 32 <cmd> <ok> <name> F7
static void reply(uint8_t cmd, bool ok, const char *name) {
  uint8_t out[8 + S1_NAME_LEN] = { 0xF0, 0x7D, 0x50, 0x32, cmd, (uint8_t)(ok ? 1 : 0) };
  int n = 6;
  for (int i = 0; name && i < S1_NAME_LEN && name[i]; i++) out[n++] = name[i] & 0x7F;
  out[n++] = 0xF7;
  sysexOut(out, n);
}

// F0 7D 50 32 44 01 <name, 24> <99 x (value + 8192) as 3 x 7 bits> F7
static void sendDump() {
  static uint8_t out[6 + 24 + 3 * S1_NPARAMS + 1] = { 0xF0, 0x7D, 0x50, 0x32, 0x44, 1 };
  int n = 6;
  for (int i = 0; i < 24; i++) out[n++] = dumpName[i] & 0x7F;
  for (int i = 0; i < S1_NPARAMS; i++) {
    const uint32_t v = dumpValues[i] + 8192;
    out[n++] = v & 0x7F; out[n++] = (v >> 7) & 0x7F; out[n++] = (v >> 14) & 0x7F;
  }
  out[n++] = 0xF7;
  sysexOut(out, n);
}

#include "src/banks.h"

static void handleSysex(const uint8_t *d, int len) {   // without F0 / F7
  if (len < 4 || d[0] != 0x7D || d[1] != 0x50 || d[2] != 0x32) return;
  if (d[3] == 0x03) {                     // hello: F0 7D 50 32 43 01 <name> 00 <channel> F7
    static const uint8_t HELLO[] = { 0xF0, 0x7D, 0x50, 0x32, 0x43, 1,
                                     'p', 'i', 'c', 'o', 'S', 'Y', 'N', 'T', 'H', '1', 0, MIDI_CHANNEL, 0xF7 };
    sysexOut(HELLO, sizeof HELLO);
    return;
  }
  if (d[3] == 0x04) { send(MSG_DUMP, 0, 0); return; }
  if (d[3] == 0x05) {                      // F0 7D 50 32 05 <id> <value + 8192, 3 x 7 bits> F7
    if (len >= 8) send(MSG_PARAM, d[4], 0, (int32_t)(d[5] | (d[6] << 7) | (d[7] << 14)) - 8192);
    return;
  }
  if (d[3] >= 0x10 && d[3] <= 0x15) { bank::command(d[3], d + 4, len - 4); return; }
  if (d[3] != 0x01) return;
  if (patchPending || s1_patch_parse(&incoming, (const char *)d + 4, len - 4) == 0) {
    reply(0x41, false, nullptr);
    return;
  }
  patchPending = true;
  if (!send(MSG_PATCH, 0, 0, -1)) { patchPending = false; reply(0x41, false, nullptr); return; }
  reply(0x41, true, incoming.name);
}

#include "src/midi_in.h"

#if USE_PANEL
#include "src/ui.h"
#endif

void setup() {
  bank::begin();
  apply_overclock();
  queue_init(&midiQueue, sizeof(Msg), 128);
  voiceLock = spin_lock_init(spin_lock_claim_unused(true));

  if (!TinyUSBDevice.isInitialized()) TinyUSBDevice.begin(0);
  TinyUSBDevice.setProductDescriptor("picoSYNTH1");
  usbMidi.setStringDescriptor("picoSYNTH1");
  attach<false>(midiUsb);
  midiUsb.setHandleSystemExclusive([](byte *data, unsigned size) {
    if (size >= 2 && data[0] == 0xF0 && data[size - 1] == 0xF7) handleSysex(data + 1, size - 2);
  });
  midiUsb.begin(MIDI_CHANNEL);              // 0 is MIDI_CHANNEL_OMNI
  midiUsb.turnThruOff();
  Serial.begin(115200);
  if (TinyUSBDevice.mounted()) {     // re-enumerate so the host sees the MIDI port
    TinyUSBDevice.detach();
    delay(10);
    TinyUSBDevice.attach();
  }

  Serial1.setRX(PIN_MIDI_RX);
  Serial1.setFIFOSize(256);
  attach<true>(midiDin);
  midiDin.begin(MIDI_CHANNEL);              // opens Serial1 at 31250 baud
  midiDin.turnThruOff();
  gpio_pull_up(PIN_MIDI_RX);       // idle level when nothing is wired to the MIDI input
#if USE_PANEL
  panel::begin();
#endif
  ready = true;
}

void loop() {
  helpRender();
  bank::service();
#if USE_PANEL
  panel::loop();
#endif
  while (usbMidi.available()) { midiUsb.read(); helpRender(); }
  if (dumpReady) { dumpReady = false; sendDump(); }
  while (Serial1.available()) { midiDin.read(); helpRender(); }

  static bool testOn = false;
  static int wanted = 0;
  if (Serial.available()) {
    const char c = Serial.read();
    if (c == 'n' || c == 'p') {
      wanted = bank::step(wanted, c == 'n' ? 1 : -1);
      bank::select(wanted);
    } else if (c == 't') {
      testOn = !testOn;
      send(0x90, 60, testOn ? 100 : 0);
    }
  }

  static uint32_t last = 0;
  if (millis() - last > 2000 && Serial) {
    last = millis();
    Serial.printf("preset %d '%s'  CPU %lu%%  voices %d%s\n", currentPreset, currentName,
                  (unsigned long)loadPercent, s1_active_voices(&synth), i2sFailed ? "  I2S FAILED" : "");
  }
}
