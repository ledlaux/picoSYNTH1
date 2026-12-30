#pragma once
#include <LittleFS.h>

namespace bank {

static const int MAX_BANKS = 64, NAME = 24, RECORD = NAME + 2 * S1_NPARAMS;
static bool mounted = false;
static int count = 0;
static char names[MAX_BANKS][NAME + 1];
static uint8_t sizes[MAX_BANKS];
static int wanted = -1;
static int fileNumber = 0;
static char fileBank[NAME + 1];

static uint8_t staged[NAME + 128 * RECORD];
static int stagedCount = -1;

static void path(char *out, int n) { sprintf(out, "/banks/%03d", n); }

static void scan() {
  count = 0;
  while (mounted && count < MAX_BANKS) {
    char p[16];
    path(p, count);
    File f = LittleFS.open(p, "r");
    if (!f) break;
    memset(names[count], 0, sizeof names[count]);
    f.read((uint8_t *)names[count], NAME);
    sizes[count] = min((int)((f.size() - NAME) / RECORD), 128);
    f.close();
    count++;
  }
}

static bool read(int index, s1_patch &p);
static void begin() {
  mounted = LittleFS.begin();
  if (mounted) LittleFS.mkdir("/banks");
  scan();
  read(0, incoming);
}

static int total() { return (2 + count) * 128; }
static bool exists(int i) {
  if (i < 0 || i >= total()) return false;
  return i < 256 || (i % 128) < sizes[i / 128 - 2];
}
static int step(int from, int by) {
  const int dir = by > 0 ? 1 : -1;
  int i = from < 0 ? 0 : from;
  for (int n = abs(by); n; n--)
    do { i = (i + dir + total()) % total(); } while (!exists(i));
  return i;
}

static void unpack(const uint8_t *name, const uint8_t *v, s1_patch &p) {
  memset(p.name, 0, sizeof p.name);
  memcpy(p.name, name, NAME);
  for (int i = 0; i < S1_NPARAMS; i++) {
    const uint16_t raw = v[2 * i] | (v[2 * i + 1] << 8);
    p.values[i] = (i >= 86 && i <= 89 && raw != 0xFFFF) ? (int32_t)raw : (int32_t)(int16_t)raw;
  }
}

static bool read(int index, s1_patch &p) {
  if (index < 256) {
    const uint8_t *r = FACTORY500[index];
    unpack(r + 4, r + 28, p);
    return true;
  }
  char file[16];
  path(file, index / 128 - 2);
  File f = LittleFS.open(file, "r");
  if (!f) return false;
  uint8_t rec[RECORD];
  const bool ok = f.seek(NAME + (index % 128) * RECORD) && f.read(rec, RECORD) == RECORD;
  f.close();
  if (ok) unpack(rec, rec + NAME, p);
  return ok;
}

static void service() {
  if (wanted < 0 || patchPending.load(std::memory_order_acquire)) return;
  const int index = wanted;
  wanted = -1;
  if (!read(index, incoming)) return;
  patchPending.store(true, std::memory_order_release);
  if (!send(MSG_PATCH, 0, 0, index)) patchPending.store(false, std::memory_order_release);
}

static void select(int index) {
  if (!exists(index)) return;
  wanted = index;
  service();
}

static bool edited() {
  if (patchPending.load(std::memory_order_acquire)) return false;
  for (int i = 0; i < S1_NPARAMS; i++) {
    const int32_t v = constrain(incoming.values[i], (int32_t)s1_param_min[i], (int32_t)s1_param_max[i]);
    if (s1_get_param(&synth, i) != v) return true;
  }
  return false;
}

static int save() {
  if (!mounted || patchPending.load(std::memory_order_acquire) || wanted >= 0) return -1;
  static s1_patch p;
  memset(p.name, 0, sizeof p.name);
  memcpy(p.name, currentName, min((int)sizeof p.name - 1, NAME));
  uint8_t rec[RECORD] = {};
  memcpy(rec, p.name, NAME);
  for (int i = 0; i < S1_NPARAMS; i++) {
    p.values[i] = s1_get_param(&synth, i);
    rec[NAME + 2 * i] = p.values[i] & 0xFF;
    rec[NAME + 2 * i + 1] = (p.values[i] >> 8) & 0xFF;
  }
  int b = -1, n = 0;
  const int cur = currentPreset.load(std::memory_order_acquire);
  if (cur >= 256 && exists(cur)) {
    b = cur / 128 - 2;
    n = cur % 128;
  } else {
    for (int i = 0; i < count && b < 0; i++)
      if (!strncmp(names[i], "User", 4) && sizes[i] < 128) { b = i; n = sizes[i]; }
    if (b < 0 && count < MAX_BANKS) b = count;
  }
  if (b < 0) return -1;
  char file[16];
  path(file, b);
  const bool fresh = b == count;
  send(0xB0, 120, 0);
  delay(30);
  File f = LittleFS.open(file, fresh ? "w" : "r+");
  bool ok = (bool)f;
  if (ok && fresh) {
    uint8_t head[NAME] = { 'U', 's', 'e', 'r' };
    ok = f.write(head, NAME) == NAME;
  }
  ok = ok && f.seek(NAME + n * RECORD) && f.write(rec, RECORD) == RECORD;
  if (f) f.close();
  if (!ok && fresh) LittleFS.remove(file);
  scan();
  if (!ok) return -1;
  incoming = p;
  const int savedPreset = (b + 2) * 128 + n;
  currentPreset.store(savedPreset, std::memory_order_release);
  static const uint8_t changed[] = { 0xF0, 0x7D, 0x50, 0x32, 0x56, 0xF7 };
  sysexOut(changed, sizeof changed);
  return savedPreset;
}

static void command(uint8_t cmd, const uint8_t *data, int len) {
  const uint8_t answer = cmd + 0x40;
  if (cmd == 0x10) {
    const bool ok = mounted && count < MAX_BANKS;
    if (ok) {
      memset(staged, 0, NAME);
      memcpy(staged, data, min(len, NAME));
      stagedCount = 0;
    }
    reply(answer, ok, nullptr);
  } else if (cmd == 0x11) {
    static s1_patch p;
    bool ok = stagedCount >= 0 && stagedCount < 128 && s1_patch_parse(&p, (const char *)data, len) > 0;
    if (ok) {
      uint8_t *rec = staged + NAME + stagedCount++ * RECORD;
      memcpy(rec, p.name, NAME);
      for (int i = 0; i < S1_NPARAMS; i++) {
        rec[NAME + 2 * i] = p.values[i] & 0xFF;
        rec[NAME + 2 * i + 1] = (p.values[i] >> 8) & 0xFF;
      }
    }
    reply(answer, ok, nullptr);
  } else if (cmd == 0x12) {
    bool ok = stagedCount > 0 && count < MAX_BANKS;
    if (ok) {
      const size_t size = NAME + stagedCount * RECORD;
      char file[16];
      path(file, count);
      send(0xB0, 120, 0);
      delay(30);
      File f = LittleFS.open(file, "w");
      ok = f && f.write(staged, size) == size;
      if (f) f.close();
      if (!ok) LittleFS.remove(file);
      scan();
    }
    stagedCount = -1;
    reply(answer, ok, nullptr);
  } else if (cmd == 0x13 && len >= 2) {
    fileNumber = data[0] | (data[1] << 7);
    memset(fileBank, 0, sizeof fileBank);
    memcpy(fileBank, data + 2, min(len - 2, NAME));
  } else if (cmd == 0x13) {
    static uint8_t out[16 + MAX_BANKS * (NAME + 3)];
    FSInfo info = {};
    if (mounted) LittleFS.info(info);
    const uint32_t kb = (info.totalBytes - info.usedBytes) / 1024;
    int n = 0;
    for (uint8_t b : { 0xF0, 0x7D, 0x50, 0x32, (int)answer, mounted ? 1 : 0 }) out[n++] = b;
    out[n++] = kb & 0x7F; out[n++] = (kb >> 7) & 0x7F; out[n++] = count;
    for (int i = 0; i < count; i++) {
      out[n++] = sizes[i] & 0x7F; out[n++] = sizes[i] >> 7;
      for (const char *c = names[i]; *c; c++) out[n++] = *c & 0x7F;
      out[n++] = 0;
    }
    out[n++] = 0xF7;
    sysexOut(out, n);
  } else if (cmd == 0x14 && len >= 1) {
    static uint8_t out[16 + 128 * (NAME + 1)];
    const int b = data[0];
    int n = 0;
    for (uint8_t c : { 0xF0, 0x7D, 0x50, 0x32, (int)answer, b < count ? 1 : 0 }) out[n++] = c;
    if (b < count) {
      char file[16], name[NAME];
      path(file, b);
      File f = LittleFS.open(file, "r");
      for (int i = 0; f && i < sizes[b]; i++) {
        f.seek(NAME + i * RECORD);
        f.read((uint8_t *)name, NAME);
        for (int k = 0; k < NAME && name[k]; k++) out[n++] = name[k] & 0x7F;
        out[n++] = 0;
        yield();
      }
      if (f) f.close();
    }
    out[n++] = 0xF7;
    sysexOut(out, n);
  } else if (cmd == 0x15 && len >= 1) {
    const int b = data[0];
    const bool ok = b == 0x7F || b < count;
    if (ok) {
      char from[16], to[16];
      send(0xB0, 120, 0);
      delay(30);
      if (b == 0x7F) {
        for (int i = count - 1; i >= 0; i--) { path(from, i); LittleFS.remove(from); }
      } else {
        path(to, b);
        LittleFS.remove(to);
        for (int i = b + 1; i < count; i++) { path(from, i); path(to, i - 1); LittleFS.rename(from, to); }
      }
      scan();
      const int cur = currentPreset.load(std::memory_order_acquire);
      if (cur >= 256 && (b == 0x7F || cur / 128 - 2 >= b))
        currentPreset.store(-1, std::memory_order_release);
    }
    reply(answer, ok, nullptr);
  }
}

}