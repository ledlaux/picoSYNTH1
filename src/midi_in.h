// MIDI inputs, USB and serial. Included by SY1_Pico2.ino. It is a header so that the
// Arduino IDE does not add its own function prototypes, which fail for the template below.
#pragma once

// ---- both MIDI inputs, parsed by the MIDI library, which also filters the channel
struct UsbMidiSettings : public midi::DefaultSettings {
  static const unsigned SysExMaxSize = SYSEX_MAX;      // a whole .sy1 patch from the editor
  static const long BaudRate = 31250;                  // unused by USB, but MIDI Library 5.0.2 asks
};
// Not MIDI_CREATE_CUSTOM_INSTANCE: in MIDI Library 5.0.2 it gives the settings to the port only,
// the parser keeps a 128 byte sysex buffer and patches from the editor arrive in pieces.
static midi::SerialMIDI<Adafruit_USBD_MIDI, UsbMidiSettings> usbTransport(usbMidi);
static midi::MidiInterface<midi::SerialMIDI<Adafruit_USBD_MIDI, UsbMidiSettings>, UsbMidiSettings> midiUsb(usbTransport);
MIDI_CREATE_INSTANCE(SerialUART, Serial1, midiDin);    // GP1, runs alongside USB

// serial MIDI is also copied to USB, so the web editor shows what is played
static void toEditor(uint8_t status, uint8_t d1, int d2) {
  if (!TinyUSBDevice.mounted()) return;
  const uint8_t msg[3] = { status, d1, (uint8_t)(d2 < 0 ? 0 : d2) };
  const int n = d2 < 0 ? 2 : 3;
  for (int i = 0, tries = 0; i < n && tries < 100; tries++)
    if (usbMidi.write(msg[i])) i++; else helpRender();
}

// d2 < 0: a two byte message. din: came from the serial input
static void received(uint8_t type, uint8_t channel, uint8_t d1, int d2, bool din) {
  static uint8_t bankSelect = 0;           // CC 32: see banks.h
  const uint8_t status = type | ((channel - 1) & 15);
  if (type == 0xB0 && d1 == 32) bankSelect = d2;
  else if (type == 0xC0) bank::select(bankSelect * 128 + d1);
  else send(status, d1, d2 < 0 ? 0 : d2);
  if (din) toEditor(status, d1, d2);
}

template <bool DIN, class Port>
static void attach(Port &port) {
  port.setHandleNoteOn([](byte ch, byte note, byte vel) { received(0x90, ch, note, vel, DIN); });
  port.setHandleNoteOff([](byte ch, byte note, byte vel) { received(0x80, ch, note, vel, DIN); });
  port.setHandleControlChange([](byte ch, byte cc, byte v) { received(0xB0, ch, cc, v, DIN); });
  port.setHandleProgramChange([](byte ch, byte n) { received(0xC0, ch, n, -1, DIN); });
  port.setHandleAfterTouchChannel([](byte ch, byte v) { received(0xD0, ch, v, -1, DIN); });
  port.setHandlePitchBend([](byte ch, int bend) {
    const int v = bend + 8192;
    received(0xE0, ch, v & 127, v >> 7, DIN);
  });
  port.setHandleClock([]() { send(0xF8, 0, 0); });
  port.setHandleStart([]() { send(0xFA, 0, 0); });
  port.setHandleContinue([]() { send(0xFA, 0, 0); });
  port.setHandleStop([]() { send(0xFC, 0, 0); });
}
