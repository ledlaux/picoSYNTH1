// // Hardware panel: SSD1306 128x64 OLED, rotary encoder with button, 3 pots. Runs on core 0.
// // Included by SY1_Pico2.ino (not a tab of its own, so the IDE adds no prototypes here).
// //
// //   Encoder turn          next / previous preset
// //   Encoder short press   next pot page
// //   Hold button and turn  next / previous bank (same patch number)
// //   Encoder long press    edit mode on / off (hold about 0.6 s, then release)
// //   Encoder extra long    save the preset to flash (keep holding 1.5 s); * marks an edited one
// //   In edit mode          turn: choose a parameter, press: change it, press again: back
// //
// // A pot takes over only once you move it, so changing page or preset does not jump the sound.
#pragma once
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>

static const uint8_t NameBits[] PROGMEM = {
  0xFF, 0x40, 0xB6, 0x80, 0x24, 0x4B, 0xF9, 0x22, 0x89, 0x3F, 0xA4, 0x48, 0x90, 0x10,
  0xF9, 0x52, 0x85, 0x0F, 0x07, 0x09, 0x13, 0xAD, 0xF0, 0x80, 0x70, 0x84, 0x88, 0x89,
  0x04, 0xA0, 0x72, 0x00, 0x4E, 0x05, 0x20, 0x91, 0x11, 0x21, 0x0E, 0x1C, 0x11, 0x08,
  0x83, 0x87, 0x12, 0x4B, 0x38, 0x8C, 0x7B, 0x80, 0xE0, 0x6B, 0x49, 0x24, 0x93, 0x26,
  0xC9, 0x92, 0x49, 0x25, 0xAC, 0x25, 0x5C, 0xA5, 0x00, 0x20, 0x82, 0x3F, 0x20, 0x82,
  0x00, 0xD8, 0xC0, 0xC0, 0x13, 0x22, 0x24, 0x44, 0xC8, 0x38, 0x89, 0x12, 0x2C, 0x78,
  0xD1, 0x22, 0x44, 0x70, 0x21, 0x8A, 0x08, 0x20, 0x82, 0x08, 0x23, 0xF0, 0x74, 0x42,
  0x11, 0x99, 0x88, 0x87, 0xC0, 0x74, 0x42, 0x13, 0x04, 0x31, 0x8B, 0x80, 0x08, 0x30,
  0x61, 0x42, 0x89, 0x12, 0x7F, 0x08, 0x10, 0xFC, 0x21, 0x0F, 0x44, 0x21, 0x8B, 0x80,
  0x76, 0x61, 0x0F, 0x46, 0x31, 0x8B, 0x80, 0xF8, 0x46, 0x23, 0x10, 0x84, 0x62, 0x00,
  0x74, 0x63, 0x17, 0x46, 0x31, 0x8B, 0x80, 0x74, 0x63, 0x18, 0xC5, 0xE1, 0x9B, 0x80,
  0xC0, 0x0C, 0xC0, 0x0D, 0x80, 0x04, 0x66, 0x20, 0xE0, 0x60, 0x40, 0xFC, 0x00, 0x3F,
  0x81, 0x81, 0x81, 0x1D, 0x88, 0x00, 0xF2, 0x20, 0xC3, 0x08, 0x42, 0x08, 0x00, 0x80,
  0x0F, 0x06, 0x19, 0x01, 0x27, 0x59, 0x13, 0x22, 0x68, 0x4D, 0x9A, 0x9D, 0x88, 0x01,
  0x82, 0x0F, 0x80, 0x08, 0x0A, 0x05, 0x02, 0xC2, 0x21, 0x11, 0xFC, 0x82, 0x41, 0x40,
  0x40, 0xFD, 0x0E, 0x0C, 0x2F, 0x90, 0xE0, 0xC1, 0x83, 0xF8, 0x3C, 0x86, 0x04, 0x08,
  0x10, 0x20, 0x40, 0x42, 0x78, 0xF9, 0x0A, 0x0C, 0x18, 0x30, 0x60, 0xC1, 0x85, 0xF0,
  0xFF, 0x02, 0x04, 0x0F, 0xF0, 0x20, 0x40, 0x81, 0xFC, 0xFE, 0x08, 0x20, 0x83, 0xF8,
  0x20, 0x82, 0x00, 0x3E, 0x43, 0x80, 0x80, 0x80, 0x8F, 0x81, 0x81, 0x43, 0x3C, 0x83,
  0x06, 0x0C, 0x1F, 0xF0, 0x60, 0xC1, 0x83, 0x04, 0xFF, 0xC0, 0x38, 0x42, 0x10, 0x84,
  0x21, 0xCB, 0x80, 0x87, 0x0A, 0x24, 0x8A, 0x1A, 0x22, 0x46, 0x87, 0x04, 0x82, 0x08,
  0x20, 0x82, 0x08, 0x20, 0x83, 0xF0, 0xC1, 0xE0, 0xE8, 0xB4, 0x5A, 0x2C, 0xA6, 0x53,
  0x29, 0x88, 0xC4, 0x40, 0xC3, 0x86, 0x8D, 0x19, 0x32, 0x62, 0xC5, 0x87, 0x0C, 0x3C,
  0x42, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0x42, 0x3C, 0xFD, 0x06, 0x0C, 0x18, 0x3F,
  0xA0, 0x40, 0x81, 0x00, 0x3C, 0x42, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0x42, 0x3C,
  0x08, 0x06, 0xFD, 0x0E, 0x0C, 0x18, 0x7F, 0xA2, 0x42, 0x87, 0x04, 0x7D, 0x86, 0x06,
  0x07, 0x81, 0xC0, 0x81, 0x82, 0xF8, 0xFE, 0x20, 0x40, 0x81, 0x02, 0x04, 0x08, 0x10,
  0x20, 0x83, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xC1, 0x44, 0x70, 0xC1, 0xA0, 0x90, 0x4C,
  0x62, 0x21, 0x10, 0x50, 0x28, 0x14, 0x04, 0x00, 0x82, 0x0E, 0x28, 0xD1, 0x44, 0x8A,
  0x26, 0x53, 0x16, 0x50, 0xA2, 0x85, 0x14, 0x38, 0xE0, 0x82, 0x00, 0x44, 0x88, 0xA1,
  0x41, 0x02, 0x0A, 0x16, 0x45, 0x8C, 0x83, 0x8D, 0x11, 0x43, 0x82, 0x04, 0x08, 0x10,
  0x20, 0x7C, 0x08, 0x20, 0x41, 0x06, 0x08, 0x30, 0x41, 0xFC, 0xF2, 0x49, 0x24, 0x92,
  0x4E, 0x8C, 0x44, 0x42, 0x22, 0x31, 0xE4, 0x92, 0x49, 0x24, 0x9E, 0x22, 0x94, 0xA8,
  0x80, 0xFE, 0x90, 0x72, 0x20, 0xBE, 0x8A, 0x6E, 0xC0, 0x84, 0x21, 0xF8, 0xC6, 0x31,
  0x8F, 0xC0, 0x7A, 0x28, 0x20, 0x82, 0x37, 0x80, 0x08, 0x43, 0xF8, 0xC6, 0x31, 0x8F,
  0xC0, 0x74, 0x63, 0xF8, 0x45, 0xC0, 0x69, 0x74, 0x92, 0x48, 0xEC, 0xE3, 0x18, 0xCF,
  0xA1, 0x8B, 0x80, 0x84, 0x21, 0x7C, 0xC6, 0x31, 0x8C, 0x40, 0x9F, 0xC0, 0x41, 0x55,
  0x55, 0xC0, 0x82, 0x08, 0x22, 0x92, 0x8E, 0x24, 0x9A, 0x30, 0xFF, 0xC0, 0xBB, 0xE6,
  0x62, 0x31, 0x18, 0x8C, 0x46, 0x22, 0xBE, 0x63, 0x18, 0xC6, 0x20, 0x74, 0x63, 0x18,
  0xC5, 0xC0, 0xFC, 0x63, 0x18, 0xC7, 0xF0, 0x84, 0x00, 0xFC, 0x63, 0x18, 0xCF, 0xE1,
  0x08, 0x40, 0xF2, 0x49, 0x20, 0x7D, 0x14, 0x0F, 0x07, 0x17, 0xC0, 0x44, 0xF4, 0x44,
  0x44, 0x70, 0x8C, 0x63, 0x18, 0xCF, 0xA0, 0x8E, 0xD4, 0xA5, 0x28, 0x80, 0x88, 0xCA,
  0x55, 0x4A, 0xA5, 0x52, 0xA8, 0x88, 0x8E, 0xD4, 0x45, 0x4E, 0x20, 0x82, 0x89, 0x11,
  0x62, 0x85, 0x04, 0x08, 0x21, 0xC0, 0xF8, 0xC4, 0x44, 0x43, 0xE0, 0x36, 0x66, 0x48,
  0x46, 0x66, 0x62, 0x30, 0xFF, 0xF8, 0xC6, 0x66, 0x21, 0x26, 0x66, 0x64, 0xC0, 0xE0,
  0x70 };
static const GFXglyph NameGlyphs[] PROGMEM = {
  {0,0,0,4,0,0}, {0,1,10,4,1,-10}, {2,3,3,5,1,-10}, {4,7,10,7,0,-10}, {13,7,12,7,0,-11},
  {24,12,10,12,0,-10}, {39,9,9,9,0,-9}, {50,1,3,2,1,-10}, {51,3,13,4,1,-10}, {56,3,13,4,0,-10},
  {61,5,5,5,0,-10}, {65,6,7,8,1,-8}, {71,2,3,4,1,-1}, {72,2,1,4,1,-4}, {73,2,1,4,1,-1},
  {74,4,10,4,0,-10}, {79,7,10,7,0,-10}, {88,6,10,7,1,-10}, {96,5,10,7,1,-10}, {103,5,10,7,1,-10},
  {110,7,10,7,0,-10}, {119,5,10,7,1,-10}, {126,5,10,7,1,-10}, {133,5,10,7,1,-10}, {140,5,10,7,1,-10},
  {147,5,10,7,1,-10}, {154,2,7,4,1,-7}, {156,2,9,4,1,-7}, {159,6,7,8,1,-8}, {165,6,4,8,1,-6},
  {168,6,7,8,1,-8}, {174,6,10,7,1,-10}, {182,11,12,13,1,-10}, {199,9,10,9,0,-10}, {211,7,10,9,1,-10},
  {220,7,10,9,1,-10}, {229,7,10,9,1,-10}, {238,7,10,9,1,-10}, {247,6,10,8,1,-10}, {255,8,10,10,1,-10},
  {265,7,10,9,1,-10}, {274,1,10,4,1,-10}, {276,5,10,6,0,-10}, {283,7,10,9,1,-10}, {292,6,10,7,1,-10},
  {300,9,10,11,1,-10}, {312,7,10,9,1,-10}, {321,8,10,10,1,-10}, {331,7,10,9,1,-10}, {340,8,12,10,1,-10},
  {352,7,10,9,1,-10}, {361,7,10,9,1,-10}, {370,7,10,8,0,-10}, {379,7,10,9,1,-10}, {388,9,10,9,0,-10},
  {400,13,10,12,0,-10}, {417,7,10,9,0,-10}, {426,7,10,9,1,-10}, {435,7,10,8,0,-10}, {444,3,13,4,1,-10},
  {449,4,10,4,0,-10}, {454,3,13,4,0,-10}, {459,5,5,6,0,-10}, {463,7,1,7,-1,2}, {464,2,2,4,1,-10},
  {465,6,7,7,1,-7}, {471,5,10,7,1,-10}, {478,6,7,6,1,-7}, {484,5,10,7,1,-10}, {491,5,7,7,1,-7},
  {496,3,10,4,0,-10}, {500,5,10,7,1,-7}, {507,5,10,7,1,-10}, {514,1,10,3,1,-10}, {516,2,13,3,-1,-10},
  {520,6,10,6,1,-10}, {528,1,10,3,1,-10}, {530,9,7,11,1,-7}, {538,5,7,7,1,-7}, {543,5,7,7,1,-7},
  {548,5,10,7,1,-7}, {555,5,10,7,1,-7}, {562,3,7,4,1,-7}, {565,6,7,6,0,-7}, {571,4,9,4,0,-9},
  {576,5,7,7,1,-7}, {581,5,7,6,0,-7}, {586,9,7,9,-1,-7}, {594,5,7,6,1,-7}, {599,7,10,6,0,-7},
  {608,5,7,6,1,-7}, {613,4,13,4,0,-10}, {620,1,13,3,1,-10}, {622,4,13,4,0,-10}, {629,6,2,8,1,-6} };
static const GFXfont NameFont PROGMEM = { (uint8_t *)NameBits, (GFXglyph *)NameGlyphs, 32, 126, 16 };

#define PIN_OLED_SDA 4
#define PIN_OLED_SCL 5
#define PIN_ENC_SW   6
#define PIN_ENC_A    7
#define PIN_ENC_B    8

static const uint8_t PIN_POT[3] = { 26, 27, 28 };
#define ENC_STEPS    4
#define ENC_REVERSE  0

namespace panel {

#define ITEM_VOL 255
struct Knob { uint8_t id; const char *label; };
struct Page { const char *name; Knob knob[3]; };
static const Page PAGES[] = {
  { "FILTER",     { {19, "CUT"}, {20, "RES"}, {21, "ENV"} } },
  { "FILTER ENV", { {15, "ATK"}, {16, "DEC"}, {18, "REL"} } },
  { "AMP ENV",    { {25, "ATK"}, {26, "DEC"}, {28, "REL"} } },
  { "OSC",        { { 5, "MIX"}, {76, "DET"}, {45, "FM"} } },
  { "LFO 1",      { {43, "SPD"}, {44, "DEP"}, { 8, "PW"} } },
  { "OUTPUT",     { {37, "DLY"}, {56, "CHO"}, {ITEM_VOL, "VOL"} } },
};
static const int NPAGES = sizeof PAGES / sizeof PAGES[0];

static Adafruit_SSD1306 oled(128, 64, &Wire, -1, 400000, 400000);
static uint8_t oledAddr = 0;
static int flushAt = -1;
static bool dirty = true;
static uint32_t splashUntil = 0;
static uint32_t drawn = 0;

static int page = 0, volume = 127;
static int mode = 0;
static int item = 0;
static int preset = 0;
static uint32_t presetSent = 0;

static volatile int encSteps = 0;
static void encIsr() {
  static const int8_t TABLE[16] = { 0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0 };
  static uint8_t state = 3;
  state = ((state << 2) | (digitalRead(PIN_ENC_B) << 1) | digitalRead(PIN_ENC_A)) & 15;
  encSteps += TABLE[state];
}

struct Pot { float smooth; int last; bool live; };
static Pot pots[3];
static void holdPots() {
  for (auto &p : pots) { p.live = false; p.last = (int)p.smooth; }
}

static int lowOf(int id)  { return id == ITEM_VOL ? 0 : s1_param_min[id]; }
static int highOf(int id) { return id == ITEM_VOL ? 127 : s1_param_max[id]; }
static int valueOf(int id) { return id == ITEM_VOL ? volume : s1_get_param(&synth, id); }
static bool editable(int id) { return id == ITEM_VOL || id < 86 || id > 89; }

static int numberOf(int id) { return id == ITEM_VOL ? S1_NPARAMS + 1 : id + 1; }
static const char *labelOf(int id) {
  switch (id) {
    case ITEM_VOL: return "volume";
    case 7:  return "osc2 ring mod";
    case 10: return "mod env on/off";
    case 11: return "mod env amount";
    case 12: return "mod env attack";
    case 13: return "mod env decay";
    case 24: return "filter vel switch";
    case 32: return "arp oct range";
    case 59: return "arp on/off";
    case 74: return "portament auto";
    case 92: return "unison phase";
    default: return s1_param_name[id];
  }
}
static const char *const OSC1[] = { "Sine", "Saw", "Pulse", "Triangle" };
static const char *const OSC2[] = { "Saw", "Pulse", "Triangle", "Noise" };
static const char *const SUB[]  = { "Sine", "Triangle", "Saw", "Square" };
static const char *const LFOW[] = { "Saw", "Triangle", "Square", "S & hold", "Random", "Sine" };
static const char *const FTYPE[] = { "LP 12", "LP 24", "HP 12", "BP 12", "LPDL" };
static const char *const ARP[]  = { "Up/down", "Up", "Down", "Random" };
static const char *const ARPOCT[]  = { "1", "2", "3", "4" };
static const char *const BEAT[] = { "4", "7/2", "3", "2", "7/4", "3/2", "4/3", "1", "7/8", "3/4",
                                    "2/3", "1/2", "3/8", "1/3", "1/4", "1/6", "1/8", "1/12", "1/24" };
static const char *const PLAY[] = { "Poly", "Mono", "Legato" };
static const char *const DEST[] = { "Osc 2", "Osc 1+2", "Filter", "Amp", "Pulse width", "FM", "Pan" };
static const char *const CHOR[] = { "Single", "Stereo 1", "Stereo 2", "Quad" };
static const char *const MODD[] = { "Osc 2", "FM", "Pulse width" };
static const char *const FX[]   = { "Analog dist 1", "Analog dist 2", "Digital dist", "Decimator",
                                    "Ring mod", "Compressor", "Phaser 1", "Phaser 2", "Phaser 3", "Phaser 4" };
static const char *const DTYPE[] = { "Stereo", "Cross", "Ping-pong" };
static const char *const SOCT[] = { "Same", "-1 octave" };
static const char *choiceOf(int id, int v) {
  const char *const *list = NULL;
  switch (id) {
    case 0: list = OSC1; break;              case 1: list = OSC2; break;
    case 14: list = FTYPE; break;            case 31: list = ARP; break;
    case 32: list = ARPOCT; break;              case 33: list = BEAT; break;
    case 38: list = PLAY; break;             case 41: case 46: list = DEST; break;
    case 42: case 47: list = LFOW; break;    case 64: list = CHOR; break;
    case 71: list = MODD; break;             case 78: list = FX; break;
    case 82: list = DTYPE; break;            case 96: list = SUB; break;
    case 97: list = SOCT; break;
    default:
      if (id != ITEM_VOL && lowOf(id) == 0 && highOf(id) == 1) return v ? "On" : "Off";
      return NULL;
  }
  return list[constrain(v, lowOf(id), highOf(id)) - lowOf(id)];
}

enum Wave { W_NONE, W_SINE, W_SAW, W_SQUARE, W_PULSE, W_TRI, W_NOISE, W_STEPS, W_RANDOM };
static Wave waveOf(int id, int v) {
  static const Wave O1[] = { W_SINE, W_SAW, W_PULSE, W_TRI };
  static const Wave O2[] = { W_SAW, W_PULSE, W_TRI, W_NOISE };
  static const Wave S[]  = { W_SINE, W_TRI, W_SAW, W_SQUARE };
  static const Wave L[]  = { W_SAW, W_TRI, W_SQUARE, W_STEPS, W_RANDOM, W_SINE };
  if (id == 0) return O1[v & 3];
  if (id == 1) return O2[(v - 1) & 3];
  if (id == 96) return S[v & 3];
  if (id == 42 || id == 47) return L[constrain(v, 0, 5)];
  return W_NONE;
}

static void toUsb(uint8_t status, uint8_t d1, int d2) {
  if (!TinyUSBDevice.mounted()) return;
  const uint8_t msg[3] = { status, d1, (uint8_t)(d2 < 0 ? 0 : d2) };
  const int n = d2 < 0 ? 2 : 3;
  for (int i = 0, tries = 0; i < n && tries < 50; tries++)
    if (usbMidi.write(msg[i])) i++;
}

static void setValue(int id, int v) {
  v = constrain(v, lowOf(id), highOf(id));
  if (v == valueOf(id)) return;
  int cc = -1;
  if (id == ITEM_VOL) { volume = v; cc = 7; send(0xB0, 7, v); }
  else {
    if (!send(MSG_PARAM, id, 0, v)) return;
    for (int c = 0; c < 128; c++) if (CC_PARAM[c] == id) { cc = c; break; }
  }
  if (cc >= 0) {
    const int lo = lowOf(id), range = highOf(id) - lo;
    toUsb(0xB0, cc, ((v - lo) * 127 + range / 2) / range);
  }
  dirty = true;
}

static void load(int index) {
  preset = index;
  bank::select(preset);
  toUsb(0xB0, 32, preset >> 7);
  toUsb(0xC0, preset & 127, -1);
  presetSent = millis();
  holdPots();
  dirty = true;
}
static void choosePreset(int step) { load(bank::step(preset, step)); }
static void chooseBank(int step) {
  const int banks = 2 + bank::count, from = max(preset, 0);
  const int b = ((from / 128 + step) % banks + banks) % banks;
  int n = from % 128;
  if (b >= 2) n = max(0, min(n, bank::sizes[b - 2] - 1));
  load(b * 128 + n);
}

static char note[2][22];
static uint32_t noteUntil = 0;

static void savePreset() {
  const bool unsaved = bank::edited() || currentPreset < 0;
  const int index = unsaved ? bank::save() : -1;
  strcpy(note[0], !unsaved ? "NO CHANGES" : index < 0 ? "NOT SAVED" : "SAVED");
  note[1][0] = 0;
  if (index >= 0) {
    preset = index;
    presetSent = millis();
  }
  noteUntil = millis() + 1500;
  holdPots();
  dirty = true;
}


static bool turnedWhileHeld = false;
static void readEncoder() {
  noInterrupts();
  int clicks = encSteps / ENC_STEPS;
  encSteps -= clicks * ENC_STEPS;
  interrupts();
  if (ENC_REVERSE) clicks = -clicks;
  if (!clicks) return;
  if (mode == 0 && digitalRead(PIN_ENC_SW) == LOW) { turnedWhileHeld = true; chooseBank(clicks); }
  else if (mode == 0) choosePreset(clicks);
  else if (mode == 1) {
    const int dir = clicks > 0 ? 1 : -1;
    for (int n = abs(clicks); n; n--) {
      item = item == ITEM_VOL ? (dir > 0 ? 0 : S1_NPARAMS - 1) : item + dir;
      if (item < 0 || item >= S1_NPARAMS) item = ITEM_VOL;
    }
  } else {
    const int fast = highOf(item) - lowOf(item) > 40 && abs(clicks) > 1 ? 3 : 1;
    setValue(item, valueOf(item) + clicks * fast);
  }
  dirty = true;
}

static void readButton() {
  static bool down = false, raw = false, saved = false;
  static uint32_t changed = 0, pressed = 0;
  const bool now = digitalRead(PIN_ENC_SW) == LOW;
  if (now != raw) { raw = now; changed = millis(); }
  if (millis() - changed > 15 && raw != down) {
    down = raw;
    if (down) { pressed = millis(); saved = false; }
    else if (!turnedWhileHeld && !saved) {
      if (millis() - pressed > 600) { mode = mode ? 0 : 1; holdPots(); }
      else if (mode == 0) { page = (page + 1) % NPAGES; holdPots(); }
      else if (mode == 2) mode = 1;
      else if (editable(item)) mode = 2;
      dirty = true;
    }
  }
  if (down && now && !saved && !turnedWhileHeld && millis() - pressed > 1500) { saved = true; savePreset(); }
  if (!down && !now) turnedWhileHeld = false;
}

static void readPots() {
  static uint32_t last = 0;
  if (millis() - last < 5) return;
  last = millis();
  for (int i = 0; i < 3; i++) {
    Pot &p = pots[i];
    p.smooth += 0.2f * (analogRead(PIN_POT[i]) - p.smooth);
    const int now = (int)p.smooth, moved = abs(now - p.last);
    if (!p.live && moved > 120) p.live = true;
    if (!p.live || moved < 20) continue;
    p.last = now;
    const int id = PAGES[page].knob[i].id, lo = lowOf(id);
    const int pos = constrain((now - 40) * 1000 / 4015, 0, 1000);
    if (mode == 0) setValue(id, lo + (pos * (highOf(id) - lo) + 500) / 1000);
  }
}

static void drawWave(Wave w, int top, int height) {
  static const int8_t NOISE[] = { 2, -7, 5, 9, -3, -9, 1, 7, -5, 3, -8, 6, 0, -2, 8, -6 };
  int previous = 0;
  for (int i = 0; i <= 112; i++) {
    const int t = i % 56;
    float y = 0;
    switch (w) {
      case W_SINE:   y = sinf(t * 6.2832f / 56); break;
      case W_SAW:    y = 1.0f - t / 28.0f; break;
      case W_SQUARE: y = t < 28 ? 1 : -1; break;
      case W_PULSE:  y = t < 16 ? 1 : -1; break;
      case W_TRI:    y = t < 28 ? -1.0f + t / 14.0f : 3.0f - t / 14.0f; break;
      case W_NOISE:  y = ((i * 73 + i * i * 37 + i * i * i * 11) % 101 - 50) / 50.0f; break;
      case W_STEPS:  y = NOISE[(i / 14) % 16] / 9.0f; break;
      case W_RANDOM: {
        const int a = i / 14, f = i % 14;
        y = (NOISE[a % 16] * (14 - f) + NOISE[(a + 1) % 16] * f) / (14 * 9.0f);
        break;
      }
      default: break;
    }
    const int py = top + (int)((1.0f - y) * (height - 1) / 2.0f + 0.5f);
    if (i) oled.drawLine(7 + i, previous, 8 + i, py, SSD1306_WHITE);
    previous = py;
  }
}
static int widthOf(const char *s, const GFXfont *font) {
  int16_t x, y; uint16_t w, h;
  oled.setFont(font);
  oled.getTextBounds(s, 0, 0, &x, &y, &w, &h);
  return w;
}
static void centre(const char *s, int x, int y, const GFXfont *font, uint16_t colour = SSD1306_WHITE) {
  const int w = widthOf(s, font);
  oled.setTextColor(colour);
  oled.setCursor(x - w / 2, y);
  oled.print(s);
}
static bool twoLines(const char *s, int y) {
  char first[48];
  for (int i = (int)strlen(s) - 2; i > 0; i--) {
    if (s[i] != ' ' || i >= (int)sizeof first) continue;
    memcpy(first, s, i);
    first[i] = 0;
    if (widthOf(first, &FreeSansBold9pt7b) > 126 || widthOf(s + i + 1, &FreeSansBold9pt7b) > 126) continue;
    centre(first, 64, y - 11, &FreeSansBold9pt7b);
    centre(s + i + 1, 64, y + 4, &FreeSansBold9pt7b);
    return true;
  }
  return false;
}
static void fitted(const char *s, int y) {
  if (widthOf(s, &FreeSansBold12pt7b) <= 124) centre(s, 64, y, &FreeSansBold12pt7b);
  else if (widthOf(s, &FreeSansBold9pt7b) <= 124) centre(s, 64, y - 2, &FreeSansBold9pt7b);
  else if (twoLines(s, y)) return;
  else if (strlen(s) <= 21) centre(s, 64, y - 11, NULL);
  else {
    char line[22] = { 0 };
    int cut = 21;
    while (cut > 8 && s[cut] != ' ') cut--;
    memcpy(line, s, cut);
    centre(line, 64, y - 16, NULL);
    centre(s + cut + (s[cut] == ' '), 64, y - 7, NULL);
  }
}
static void nameLine(const char *s) {
  const int length = strlen(s);
  const int slotTop = 8, slotBottom = 52;
  const int slotMid = (slotTop + slotBottom) / 2;
  if (widthOf(s, &FreeSansBold9pt7b) <= 126) { centre(s, 64, slotMid + 5, &FreeSansBold9pt7b); return; }
  char first[48];
  for (int i = length - 2; i > 0; i--) {
    if (s[i] != ' ' || i >= (int)sizeof first) continue;
    memcpy(first, s, i);
    first[i] = 0;
    if (widthOf(first, &FreeSansBold9pt7b) > 126 || widthOf(s + i + 1, &FreeSansBold9pt7b) > 126) continue;
    centre(first, 64, slotMid - 4, &FreeSansBold9pt7b);
    centre(s + i + 1, 64, slotMid + 14, &FreeSansBold9pt7b);
    return;
  }
  int cut = length;
  while (cut > 1 && widthOf(s, &FreeSansBold9pt7b) > 126) {
    char tmp[48];
    cut--;
    memcpy(tmp, s, cut);
    tmp[cut] = 0;
    if (widthOf(tmp, &FreeSansBold9pt7b) <= 126) {
      centre(tmp, 64, slotMid - 4, &FreeSansBold9pt7b);
      centre(s + cut, 64, slotMid + 14, &FreeSansBold9pt7b);
      return;
    }
  }
  centre(s, 64, slotMid + 5, &FreeSansBold9pt7b);
}
static void header(const char *left, const char *right) {
  oled.setFont(NULL);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print(left);
  oled.setCursor(128 - widthOf(right, NULL), 0);
  oled.print(right);
}

static void draw() {
  if ((int32_t)(splashUntil - millis()) > 0) {
    oled.clearDisplay();
    centre("picoSYNTH1", 64, 34, &FreeSansBold9pt7b);
    centre("v.0.0.1", 64, 52, NULL);
    return;
  }
  if ((int32_t)(noteUntil - millis()) > 0) {
    oled.clearDisplay();
    if (widthOf(note[0], &FreeSansBold9pt7b) <= 124) centre(note[0], 64, 30, &FreeSansBold9pt7b);
    else centre(note[0], 64, 26, NULL);
    centre(note[1], 64, 46, NULL);
    return;
  }
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextWrap(false);
  char text[32];
  if (mode == 0) {
    const int b = currentPreset / 128;
    int number = currentPreset % 128 + 1;
    if (currentPreset < 0) {
      number = bank::fileNumber;
      snprintf(text, sizeof text, "%.16s", number ? bank::fileBank : "FILE");
    } else if (b < 2) snprintf(text, sizeof text, "%03d: Factory %d", b + 1, b + 1);
    else snprintf(text, sizeof text, "%03d: %.11s", b + 1, bank::names[b - 2]);
    header(text, "");
    char name[8 + S1_NAME_LEN + 1] = { 0 };
    const int prefix = number ? snprintf(name, sizeof name, "%02d: ", number) : 0;
    memcpy(name + prefix, currentName, S1_NAME_LEN);
    if (bank::edited()) strcat(name, "*");
    nameLine(name);
    for (int i = 0; i < 3; i++) {
      const Knob &k = PAGES[page].knob[i];
      const int x0 = i * 43;
      const int w = 42;
      oled.fillRect(x0, 52, w, 12, SSD1306_WHITE);
      oled.setFont(NULL);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(x0 + 2, 55);
      oled.print(k.label);
      snprintf(text, sizeof text, "%d", valueOf(k.id));
      const int vw = widthOf(text, NULL);
      oled.setCursor(x0 + w - 2 - vw, 55);
      oled.print(text);
    }
    for (int i = 0; i < NPAGES; i++) {
      const int x = 128 - (NPAGES - i) * 5;
      if (i == page) oled.fillRect(x, 1, 4, 4, SSD1306_WHITE);
      else oled.fillRect(x + 1, 2, 2, 2, SSD1306_WHITE);
    }
  } else {
    const char *label = labelOf(item);
    const int v = valueOf(item), lo = lowOf(item), hi = highOf(item);
    const char *choice = choiceOf(item, v);
    if (choice) snprintf(text, sizeof text, "%s", choice);
    else if (!editable(item) && v < 0) strcpy(text, "Off");
    else snprintf(text, sizeof text, "%d", v);
    char number[32];
    if (mode == 1) {
      snprintf(number, sizeof number, "%03d/%d", numberOf(item), S1_NPARAMS + 1);
      header(editable(item) ? "EDIT" : "VIEW ONLY", number);
      fitted(label, 31);
      oled.fillRect(0, 37, 128, 27, SSD1306_WHITE);
      if (widthOf(text, &FreeSansBold12pt7b) <= 124) centre(text, 64, 56, &FreeSansBold12pt7b, SSD1306_BLACK);
      else centre(text, 64, 55, &FreeSansBold9pt7b, SSD1306_BLACK);
    } else {
      char title[48];
      snprintf(title, sizeof title, "%03d %.17s", numberOf(item), label);
      header(title, "");
      const Wave w = waveOf(item, v);
      if (w != W_NONE) {
        drawWave(w, 13, 24);
        centre(text, 64, 58, &FreeSansBold12pt7b);
      } else {
        if (widthOf(text, &FreeSansBold18pt7b) <= 126) centre(text, 64, 42, &FreeSansBold18pt7b);
        else fitted(text, 38);
        if (choice) {
          snprintf(number, sizeof number, "%d of %d", v - lo + 1, hi - lo + 1);
          centre(number, 64, 54, NULL);
        } else {
          oled.drawRect(0, 50, 128, 14, SSD1306_WHITE);
          oled.fillRect(3, 53, (v - lo) * 122 / max(1, hi - lo), 8, SSD1306_WHITE);
        }
      }
    }
  }
  oled.setFont(NULL);
}

static void flushStep() {
  if (flushAt < 0) return;
  if (flushAt == 0) {
    static const uint8_t WINDOW[] = { 0x00, 0x21, 0, 127, 0x22, 0, 7 };
    Wire.beginTransmission(oledAddr);
    Wire.write(WINDOW, sizeof WINDOW);
    Wire.endTransmission();
  }
  Wire.beginTransmission(oledAddr);
  Wire.write(0x40);
  Wire.write(oled.getBuffer() + flushAt, 16);
  Wire.endTransmission();
  flushAt += 16;
  if (flushAt >= 1024) flushAt = -1;
}

static void begin() {
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encIsr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encIsr, CHANGE);
  analogReadResolution(12);
  for (int i = 0; i < 3; i++) pots[i].smooth = analogRead(PIN_POT[i]);
  holdPots();

  Wire.setSDA(PIN_OLED_SDA);
  Wire.setSCL(PIN_OLED_SCL);
  Wire.begin();
  Wire.setClock(400000);
  for (uint8_t a = 0x3C; a <= 0x3D && !oledAddr; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) oledAddr = a;
  }
  if (oledAddr && !oled.begin(SSD1306_SWITCHCAPVCC, oledAddr, false, false)) oledAddr = 0;
  if (oledAddr) {
    splashUntil = millis() + 1800;
    draw();
    drawn = millis();
    dirty = false;
    flushAt = 0;
  }
}

static void loop() {
  readEncoder();
  readButton();
  readPots();
  if (currentPreset >= 0 && millis() - presetSent > 200) preset = currentPreset;
  static int shownPreset = -2;
  static char shownName[S1_NAME_LEN];
  if (currentPreset != shownPreset || memcmp(shownName, currentName, S1_NAME_LEN)) {
    shownPreset = currentPreset;
    memcpy(shownName, currentName, S1_NAME_LEN);
    holdPots();
    dirty = true;
  }
  if (!oledAddr) return;
  const uint32_t age = millis() - drawn;
  if (flushAt < 0 && ((dirty && age > 40) || age > 300)) {
    draw();
    drawn = millis();
    dirty = false;
    flushAt = 0;
  }
  flushStep();
}

}