// render.cpp - offline renderer for testing the engine natively.
//
//   render <score.txt> <out.wav> [samplerate]
//
// score.txt lines:  <time_s> on <midi> <velocity>
//                   <time_s> off <midi>
//                   <time_s> ped <0..1>
//                   <time_s> soft <0..1>
//                   <time_s> end
//                   <time_s> param <id> <value>
//   render --upright ...         the upright instead of the grand
//   render --info [samplerate]   prints per-key design info and a CPU benchmark
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>

#include "../engine/piano.h"

static piano::Piano P;

struct Ev { double t; int type; int a; float b; };

static void writeWav(const char* path, const std::vector<float>& L,
                     const std::vector<float>& R, int sr) {
  FILE* f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  int n = (int)L.size();
  int dataBytes = n * 2 * 2;
  auto w32 = [&](unsigned v) { fwrite(&v, 4, 1, f); };
  auto w16 = [&](unsigned short v) { fwrite(&v, 2, 1, f); };
  fwrite("RIFF", 1, 4, f); w32(36 + dataBytes); fwrite("WAVE", 1, 4, f);
  fwrite("fmt ", 1, 4, f); w32(16); w16(1); w16(2); w32(sr); w32(sr * 4);
  w16(4); w16(16);
  fwrite("data", 1, 4, f); w32(dataBytes);
  for (int i = 0; i < n; ++i) {
    for (float v : {L[i], R[i]}) {
      float c = std::max(-1.f, std::min(1.f, v));
      short s = (short)(c * 32767.f);
      fwrite(&s, 2, 1, f);
    }
  }
  fclose(f);
}

int main(int argc, char** argv) {
  // --upright (first argument): the upright instead of the grand
  piano::Model model = piano::GRAND;
  if (argc >= 2 && !strcmp(argv[1], "--upright")) { model = piano::UPRIGHT; --argc; ++argv; }
  if (argc >= 2 && !strcmp(argv[1], "--info")) {
    double sr = argc >= 3 ? atof(argv[2]) : 48000.0;
    P.init(sr, nullptr, model);
    int totalAp = 0, totalStr = 0;
    printf("midi n   f1(Hz)     B        Zb     loop   M  nb   a       err(c)\n");
    for (int i = 0; i < piano::NUM_KEYS; ++i) {
      const auto& k = P.key(i);
      for (int s = 0; s < k.n; ++s) { totalAp += k.s[s].M + 2 * k.s[s].nb; ++totalStr; }
      printf("%3d %d %9.2f %.2e %7.0f %7.1f %3d %3d %7.4f %6.2f\n", k.midi, k.n,
             k.f1, k.B, k.Zb, k.s[0].loopDelay, k.s[0].M, k.s[0].nb, k.s[0].apA,
             k.s[0].designErrCents);
    }
    printf("strings %d, allpass orders %d\n", totalStr, totalAp);
    // CPU benchmark: all keys sounding (pedal down)
    P.sustain(1.f);
    for (int m = 21; m <= 108; ++m) P.noteOn(m, 80);
    float L[128], R[128];
    int blocks = (int)(sr * 5 / 128);
    auto t0 = std::chrono::steady_clock::now();
    for (int b = 0; b < blocks; ++b) P.process(L, R, 128);
    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    printf("88 keys ringing: %.1f%% of one core (realtime factor %.1fx)\n",
           100.0 * sec / 5.0, 5.0 / sec);
    return 0;
  }
  if (argc < 3) { fprintf(stderr, "usage: render score.txt out.wav [sr]\n"); return 1; }
  int sr = argc >= 4 ? atoi(argv[3]) : 48000;
  P.init(sr, nullptr, model);
  std::vector<Ev> ev;
  FILE* f = fopen(argv[1], "r");
  if (!f) { perror(argv[1]); return 1; }
  char line[256];
  double end = 0;
  while (fgets(line, sizeof line, f)) {
    double t; char cmd[16]; int a = 0; float b = 0;
    if (line[0] == '#' || sscanf(line, "%lf %15s", &t, cmd) < 2) continue;
    if (!strcmp(cmd, "on")) { sscanf(line, "%lf %*s %d %f", &t, &a, &b); ev.push_back({t, 0, a, b}); }
    else if (!strcmp(cmd, "off")) { sscanf(line, "%lf %*s %d", &t, &a); ev.push_back({t, 1, a, 0}); }
    else if (!strcmp(cmd, "ped")) { sscanf(line, "%lf %*s %f", &t, &b); ev.push_back({t, 2, 0, b}); }
    else if (!strcmp(cmd, "soft")) { sscanf(line, "%lf %*s %f", &t, &b); ev.push_back({t, 3, 0, b}); }
    else if (!strcmp(cmd, "param")) { sscanf(line, "%lf %*s %d %f", &t, &a, &b); ev.push_back({t, 4, a, b}); }
    else if (!strcmp(cmd, "end")) end = t;
  }
  fclose(f);
  std::stable_sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return x.t < y.t; });
  long total = (long)(end * sr);
  std::vector<float> L(total), R(total);
  size_t ei = 0;
  float peak = 0;
  for (long pos = 0; pos < total; pos += 64) {
    while (ei < ev.size() && ev[ei].t * sr <= pos) {
      const Ev& e = ev[ei++];
      if (e.type == 0) P.noteOn(e.a, (int)e.b);
      else if (e.type == 1) P.noteOff(e.a);
      else if (e.type == 2) P.sustain(e.b);
      else if (e.type == 3) P.softPedal(e.b);
      else if (e.type == 4) P.setParam(e.a, e.b);
    }
    int n = (int)std::min<long>(64, total - pos);
    P.process(&L[pos], &R[pos], n);
    if (getenv("DEBUG") && pos % (sr / 2) < 64) {
      printf("t=%.2f active=%d:", pos / (double)sr, P.activeKeys());
      for (int i = 0; i < piano::NUM_KEYS; ++i) {
        const auto& k = P.key(i);
        if (!k.active) continue;
        float mx = 0;
        for (int s2 = 0; s2 < k.n; ++s2) mx = std::max(mx, fabsf(k.s[s2].x));
        if (mx > 0.05f || k.level > 50) printf(" %d(x%.2g F%.2g)", k.midi, mx, k.level);
      }
      printf("\n");
    }
  }
  for (long i = 0; i < total; ++i) peak = std::max(peak, std::max(fabsf(L[i]), fabsf(R[i])));
  printf("peak %.3f (%.1f dBFS)\n", peak, 20 * log10(peak + 1e-12));
  writeWav(argv[2], L, R, sr);
  return 0;
}
