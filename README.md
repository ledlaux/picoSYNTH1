# picoSYNTH1

An RP2350 / Pico 2 virtual analog polysynth ported from **[fenderberg/fm1-sy1](https://github.com/fenderberg/fm1-sy1)** (SY1, originally built for the M-VAVE FM-1) to play Synth1 (`.sy1`) patches.

## What It Is

- **Upstream lineage:** Port of **SY1** (`fm1-sy1`), a Synth1-compatible polysynth firmware covering Synth1's 99 parameters (numbered to match `.sy1` patches directly).
- **This port (`picoSYNTH1`):** Runs on RP2350 / Pico 2 (`picoSYNTH1.ino`), pairing a core-0 hardware panel (SSD1306 128×64 OLED, rotary encoder with switch, 3 pots) with USB MIDI and Serial MIDI (selectable MIDI channel in the sketch) and a standalone single-file Web MIDI controller (`picoSYNTH1_web.html`). Available [online](https://ledlaux.github.io/picoSYNTH1/).
- **Attribution & licensing:** SY1 is MIT-licensed and is not affiliated with or endorsed by Daichi Laboratory; its engine contains no Synth1 code, and parameter curves reference published Synth1 measurements (`THIRD_PARTY.md` in upstream). See [fenderberg/fm1-sy1](https://github.com/fenderberg/fm1-sy1) for upstream documentation, `.sy1` tooling, and third-party notices.

## Synth Engine

- **Oscillators & Sub:**
  - **Osc 1:** Sine, Saw, Pulse, Triangle.
  - **Osc 2:** Saw, Pulse, Triangle, Noise, with key shift, detune, FM, ring modulation, and hard sync.
  - **Sub-oscillator:** Sine, Triangle, Saw, Square, with octave selection (same or `-1 octave`).
  - **Modulation envelope:** Dedicated envelope routing options for pitch/FM/pulse width.
- **Filters:** Multi-mode filter section with velocity switch and filter types (including LP 12, LP 24, HP 12, BP 12, and LPDL as exposed in the parameter tables).
- **Envelopes & LFOs:** 3 envelopes (filter, amp, mod) and 2 LFOs with waveform selection (Saw, Triangle, Square, Sample & Hold, Random, Sine) and destinations (Osc 2, Osc 1+2, Filter, Amp, Pulse width, FM, Pan).
- **Arpeggiator & Voicing:** Built-in arpeggiator (Up/down, Up, Down, Random, octave range, beat divisions), Poly/Mono/Legato play modes, unison with detune/phase spread, portamento (including auto mode), and wheel/MIDI routing.
- **Effects & Output:** 10 effect algorithms (analog/digital distortion, decimator, ring mod, compressor, phasers), EQ/pan, chorus/flanger (Single, Stereo 1/2, Quad), and tempo-synced stereo delay (Stereo, Cross, Ping-pong).
- **Compatibility notes:** Original Synth1 presets can sound different in this lighter embedded engine; see upstream `fm1-sy1` documentation for engine caveats.

## Features

### Hardware Panel (Core 0)

- **MIDI & Connectivity:** Supports both USB MIDI (TinyUSB, including SysEx and controller sync) and Serial MIDI (UART/DIN), with the MIDI channel selectable in `picoSYNTH1.ino`.
- **Display:** 128×64 SSD1306 OLED over I2C (`Wire`, 400 kHz, auto-detects `0x3C` / `0x3D`), with non-blocking chunked buffer flushes, waveform previews, and parameter editing views.
- **Controls:**
  - Rotary encoder with push button (interrupt-driven quadrature decoding, `ENC_STEPS = 4`).
  - 3 analog potentiometers with smoothing and **pickup/takeover** (`holdPots()`) so switching pages or presets does not jump parameters.

| Control | Action |
| --- | --- |
| Encoder turn | Next / previous preset |
| Encoder short press | Next pot page (`FILTER`, `FILTER ENV`, `AMP ENV`, `OSC`, `LFO 1`, `OUTPUT`) |
| Hold button + turn | Next / previous bank (same patch number) |
| Encoder long press (~0.6 s, release) | Edit mode on / off |
| Encoder extra-long hold (1.5 s) | Save preset to flash (`*` indicates an edited patch) |
| In edit mode | Turn: select parameter; press: adjust; press again: back |

### Web MIDI Controller 

[Open Web Controller](https://ledlaux.github.io/picoSYNTH1/)

- **Full Synth Panel:** Interactive controls for Oscillators (including sub, ring mod, sync, mod env, key shift), Amplifier, Filter (including type LEDs and velocity switch), LFO 1/2, Arpeggiator, Wheel/MIDI routing, Effects, EQ/Pan, Tempo Delay, Chorus/Flanger, and Voice/Unison/Portamento.
- **Preset & Bank Browser:**
  - Browse Factory 1 & 2 banks plus banks stored in synth flash (LittleFS).
  - Import `.sy1` files, folders, or `.zip` archives (persisted locally in IndexedDB).
  - Save/export individual patches as `.sy1` or synth flash banks as `.zip`.
  - Upload/delete banks on synth flash via SysEx (`0x7D 0x50 0x32`).
- **On-Screen, PC & External MIDI Keyboards:**
  - Velocity-sensitive pointer keyboard, octave shifting, PC key mapping, and Hold (MIDI CC 64) support with `releaseSustainedNote(n)` re-press handling.
  - Route external MIDI controllers via **MIDI keyboard** (*All inputs*, *None*, or a specific input).
- **Skins & Themes:** Switch between Classic, Dark, Blue, Silver, and Red skins, or customize individual CSS color variables.

![picoSYNTH1 Web Controller](https://raw.githubusercontent.com/ledlaux/picoSYNTH1/github-pages/picoSynth1_editor.jpg)

## Hardware Wiring

### OLED Panel & Controls (`src/ui.h`)

| Signal | GPIO Pin | Notes |
| --- | --- | --- |
| OLED SDA | `4` | I2C (`Wire`) |
| OLED SCL | `5` | I2C (`Wire`) |
| Encoder SW | `6` | Active-low, internal pull-up |
| Encoder B | `7` | Quadrature, internal pull-up |
| Encoder A | `8` | Quadrature, internal pull-up |
| Pot 0 / 1 / 2 | `26`, `27`, `28` | 12-bit ADC  |

### I2S Audio

| Signal | GPIO Pin | Notes |
| --- | --- | --- |
| I2S BCLK | `10` | Bit clock / SCK |
| I2S LRCLK / 11 | `—` | Word select / LRCK |
| I2S DIN / SD | `9` | Serial data out to DAC |

## Getting Started

### 1. Firmware (Arduino / Pico 2)

1. Open `picoSYNTH1.ino` with the OLED panel header included on core 0 (kept as a header/included file so the Arduino IDE does not generate extra prototypes).
2. Configure USB MIDI / TinyUSB as needed in the board menu, set the MIDI channel in `picoSYNTH1.ino`, and wire Serial MIDI if using hardware DIN/UART.
3. Install `Adafruit_GFX`, `Adafruit_SSD1306`, and `MIDI Library` by Francois Best (Forty Seven Effects).
4. Flash with a filesystem size enabled if you plan to use flash bank storage/reads.

### 2. Web Controller

1. Open `picoSYNTH1_web.html` in a Web MIDI + SysEx capable browser (Chrome or Edge) and allow MIDI/SysEx access.
2. Connect **picoSYNTH1** over USB; if auto-connect does not trigger, click the status bar to reconnect.
3. Choose your external MIDI keyboard under **MIDI keyboard** (or leave on *All inputs*).

### 3. Presets

You can download over 16,000 presets (16,698 patch entries / 16,376 byte-unique across 175 banks) from the [Internet Archive Synth1 collection](https://archive.org/details/synth1_202202). It can be loaded as is in the preset browser.

## Licence

MIT: see `LICENSE`. Third-party material keeps its own licence: `THIRD_PARTY.md`.
