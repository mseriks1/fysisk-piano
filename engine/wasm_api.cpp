// wasm_api.cpp - C interface for the WebAssembly build (no libc).
#include "piano.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

// The compiler may emit calls to these for struct copies / zeroing.
extern "C" void* memset(void* d, int c, unsigned long n) {
  unsigned char* p = (unsigned char*)d;
  while (n--) *p++ = (unsigned char)c;
  return d;
}
extern "C" void* memcpy(void* d, const void* s, unsigned long n) {
  unsigned char* p = (unsigned char*)d;
  const unsigned char* q = (const unsigned char*)s;
  while (n--) *p++ = *q++;
  return d;
}
extern "C" void* memmove(void* d, const void* s, unsigned long n) {
  unsigned char* p = (unsigned char*)d;
  const unsigned char* q = (const unsigned char*)s;
  if (p < q) { while (n--) *p++ = *q++; }
  else { p += n; q += n; while (n--) *--p = *--q; }
  return d;
}

static piano::Piano gPiano;
static float gOutL[piano::MAX_BLOCK];
static float gOutR[piano::MAX_BLOCK];

#ifdef PIANO_WEB_UPRIGHT
static const piano::Model kModel = piano::UPRIGHT;
#else
static const piano::Model kModel = piano::GRAND;
#endif

EXPORT(piano_init) void piano_init(double sr) { gPiano.init(sr, nullptr, kModel); }
EXPORT(piano_note_on) void piano_note_on(int midi, int vel) { gPiano.noteOn(midi, vel); }
EXPORT(piano_note_off) void piano_note_off(int midi) { gPiano.noteOff(midi); }
EXPORT(piano_sustain) void piano_sustain(float v) { gPiano.sustain(v); }
EXPORT(piano_soft) void piano_soft(float v) { gPiano.softPedal(v); }
EXPORT(piano_all_off) void piano_all_off() { gPiano.allNotesOff(); }
EXPORT(piano_set_param) void piano_set_param(int id, float v) { gPiano.setParam(id, v); }
EXPORT(piano_process) void piano_process(int n) { gPiano.process(gOutL, gOutR, n); }
EXPORT(piano_out_l) float* piano_out_l() { return gOutL; }
EXPORT(piano_out_r) float* piano_out_r() { return gOutR; }
EXPORT(piano_active_keys) int piano_active_keys() { return gPiano.activeKeys(); }
