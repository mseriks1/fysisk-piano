// piano.cpp - see piano.h for an overview of the model.
#include "piano.h"

namespace piano {

namespace {

constexpr double TWO_PI = 6.28318530717958647692;
constexpr double LN1000 = 6.90775527898213705205;

struct Pt { double midi, v; };

// Piecewise interpolation over a table, linear or in the log domain.
template <int N>
double interp(const Pt (&t)[N], double midi, bool logDomain) {
  if (midi <= t[0].midi) return t[0].v;
  if (midi >= t[N - 1].midi) return t[N - 1].v;
  for (int i = 1; i < N; ++i) {
    if (midi <= t[i].midi) {
      double u = (midi - t[i - 1].midi) / (t[i].midi - t[i - 1].midi);
      if (logDomain)
        return pm::exp(pm::log(t[i - 1].v) * (1 - u) + pm::log(t[i].v) * u);
      return t[i - 1].v * (1 - u) + t[i].v * u;
    }
  }
  return t[N - 1].v;
}

// --- Per-key physical tables (concert grand, rough literature values) ----

// Inharmonicity coefficient B.
const Pt kB[] = {{21, 4.0e-4}, {33, 2.0e-4}, {45, 1.6e-4}, {57, 3.0e-4},
                 {69, 6.5e-4}, {81, 1.6e-3}, {93, 4.5e-3}, {108, 1.5e-2}};
// Tuning stretch in cents (Railsback-like).
const Pt kStretch[] = {{21, -22}, {33, -9}, {45, -3}, {57, 0}, {69, 0},
                       {81, 5}, {93, 13}, {108, 28}};
// String wave impedance sqrt(T*mu) in kg/s (wound bass -> plain treble).
const Pt kZ[] = {{21, 22}, {33, 12}, {45, 6.5}, {49, 3.6}, {60, 2.5},
                 {84, 1.8}, {108, 1.2}};
// Prompt decay time (s) of the unison in phase.
// (Prompt decay: the unison moving in phase, strongly coupled to the bridge.
//  The long "aftersound" comes from detuning, the horizontal polarization
//  and the internal losses, see designKey.)
const Pt kT60[] = {{21, 15}, {36, 10.5}, {48, 5.5}, {60, 2.8}, {72, 3.2},
                   {84, 5.0}, {96, 2.8}, {108, 1.2}};
// Decay time (s) of high partials (at fhf, see designKey).
const Pt kT60hf[] = {{21, 1.2}, {48, 1.6}, {60, 1.8}, {84, 1.3}, {108, 0.5}};
// Relative hammer strike position along the string.
const Pt kBeta[] = {{21, 0.120}, {60, 0.122}, {84, 0.10}, {96, 0.08},
                    {108, 0.06}};
// Hammer mass (g), felt exponent, contact time at 2 m/s (ms).
const Pt kHMass[] = {{21, 11.0}, {48, 9.5}, {60, 8.7}, {84, 6.8}, {108, 4.5}};
const Pt kHExp[] = {{21, 2.4}, {60, 3.0}, {84, 3.3}, {108, 3.5}};
const Pt kHContact[] = {{21, 3.0}, {48, 2.4}, {60, 2.0}, {72, 1.6},
                        {84, 1.4}, {96, 0.9}, {108, 0.55}};
// Longitudinal fundamental / transverse fundamental (Conklin-like values).
const Pt kLongRatio[] = {{21, 22}, {36, 18}, {48, 16}, {60, 14}, {76, 12}};
// Felt hysteresis time constant (s), simplified Stulov / Hunt-Crossley.
const Pt kHAlpha[] = {{21, 6e-5}, {60, 4e-5}, {108, 2e-5}};
// Strength of the tension-modulation term (phantom partials), per key.
const Pt kNL[] = {{21, 2.0}, {40, 1.6}, {55, 0.3}, {72, 0.08}, {108, 0.03}};
// Unison detuning scale (tuners keep the treble unisons tighter in cents).
const Pt kDetScale[] = {{21, 1.0}, {60, 1.0}, {72, 0.7}, {84, 0.35}, {108, 0.25}};
// Damped decay time (s) when the damper is on the string.
const Pt kDampT60[] = {{21, 0.55}, {48, 0.35}, {60, 0.25}, {88, 0.12}};

inline int numStrings(int midi) {
  if (midi <= 30) return 1;
  if (midi <= 48) return 2;
  return 3;
}

// Deterministic pseudo random in [0,1).
inline double rnd(unsigned& s) {
  s = s * 1664525u + 1013904223u;
  return (s >> 8) * (1.0 / 16777216.0);
}

// Phase delay (samples) of first-order allpass (a + z^-1)/(1 + a z^-1).
inline double apDelay(double w, double a) {
  double ph = pm::atan2(a * pm::sin(w), 1.0 + a * pm::cos(w)) -
              pm::atan2(pm::sin(w), a + pm::cos(w));
  return -ph / w;
}
// Phase delay (samples) of one-pole b0 / (1 - p z^-1).
inline double lossDelay(double w, double p) {
  return pm::atan2(p * pm::sin(w), 1.0 - p * pm::cos(w)) / w;
}

// integral_0^1 du / sqrt(1 - u^(p+1)), used to relate contact time to the
// maximum felt compression of a power-law spring.
double contactIntegral(double p) {
  const int N = 200;
  double q = p + 1.0, sum = 0.0;
  for (int i = 0; i < N; ++i) {
    double t = (i + 0.5) / N;          // u = 1 - t^2
    double u = 1.0 - t * t;
    double den = pm::sqrt(1.0 - pm::pow(u, q));
    sum += 2.0 * t / den;
  }
  return sum / N;
}

void designHighpass(Biquad& b, double f, double q, double fs) {
  double w = TWO_PI * f / fs, cw = pm::cos(w), sw = pm::sin(w);
  double alpha = sw / (2 * q), a0 = 1 + alpha;
  b.b0 = (float)((1 + cw) / 2 / a0);
  b.b1 = (float)(-(1 + cw) / a0);
  b.b2 = b.b0;
  b.a1 = (float)(-2 * cw / a0);
  b.a2 = (float)((1 - alpha) / a0);
  b.z1 = b.z2 = 0;
}

void designBandpass(Biquad& b, double f, double q, double fs) {
  // constant 0 dB peak gain
  double w = TWO_PI * f / fs, cw = pm::cos(w), sw = pm::sin(w);
  double alpha = sw / (2 * q), a0 = 1 + alpha;
  b.b0 = (float)(alpha / a0);
  b.b1 = 0.f;
  b.b2 = (float)(-alpha / a0);
  b.a1 = (float)(-2 * cw / a0);
  b.a2 = (float)((1 - alpha) / a0);
  b.z1 = b.z2 = 0;
}

void designLowpass(Biquad& b, double f, double q, double fs) {
  double w = TWO_PI * f / fs, cw = pm::cos(w), sw = pm::sin(w);
  double alpha = sw / (2 * q), a0 = 1 + alpha;
  b.b0 = (float)((1 - cw) / 2 / a0);
  b.b1 = (float)((1 - cw) / a0);
  b.b2 = b.b0;
  b.a1 = (float)(-2 * cw / a0);
  b.a2 = (float)((1 - alpha) / a0);
  b.z1 = b.z2 = 0;
}

inline float noise(unsigned& s) {
  s = s * 1664525u + 1013904223u;
  return (float)((int)(s >> 9) - (1 << 22)) * (1.0f / (1 << 22));
}

}  // namespace

// ---------------------------------------------------------------------------

void Piano::init(double sampleRate) {
  fs = sampleRate;
  params[P_VOLUME] = 1.0f;
  params[P_SOUNDBOARD] = 0.5f;
  params[P_SYMPATHETIC] = 1.0f;
  params[P_HARDNESS] = 1.0f;
  params[P_VELCURVE] = 1.6f;
  params[P_DECAY] = 1.0f;
  params[P_DETUNE] = 1.0f;
  params[P_WIDTH] = 0.7f;
  params[P_ROOM] = 0.3f;
  params[P_HAMMERNOISE] = 1.0f;
  params[P_STRINGNL] = 1.0f;
  pedalDown = false;
  softDown = false;
  for (int i = 0; i < MAX_BLOCK; ++i) globalPrev[i] = globalCur[i] = 0.f;

  for (int k = 0; k < NUM_KEYS; ++k) {
    keys[k].midi = FIRST_MIDI + k;
    designKey(k);
  }
  allocateBuffers();

  // Body / soundboard
  // Radiation: a soundboard radiates low frequencies poorly (dipole-like
  // below ~150 Hz), which is why the bass fundamentals of a real piano are
  // weaker than their upper partials.
  designHighpass(hpL, 150.0, 0.6, fs);
  designHighpass(hpR, 150.0, 0.6, fs);
  designHighpass(hpSB, 150.0, 0.6, fs);
  // Soundboard: bank of resonant modes, log spaced 45 Hz - 5 kHz with
  // jitter, Q rising slowly with frequency. Each mode radiates with its own
  // left/right weight, which gives the board its width and colour.
  unsigned seed = 0x51ED270Bu;
  double norm = 0.0;
  for (int i = 0; i < SB_MODES; ++i) {
    double u = (i + 0.5 * rnd(seed)) / SB_MODES;
    double f = 40.0 * pm::pow(6000.0 / 40.0, u);
    double q = 12.0 + 25.0 * rnd(seed) + 10.0 * u;
    designBandpass(modes[i], f, q, fs);
    // admittance: strong 80-600 Hz, gently falling above
    double w = 0.55 + 0.45 * rnd(seed);
    if (f > 600) w *= pm::pow(600.0 / f, 0.35);
    if (f < 90) w *= 0.6;
    double pan = rnd(seed) * 2 - 1;
    modeWL[i] = (float)(w * (0.75 - 0.25 * pan) * (rnd(seed) < 0.5 ? -1 : 1));
    modeWR[i] = (float)(w * (0.75 + 0.25 * pan) * (rnd(seed) < 0.5 ? -1 : 1));
    norm += w * w;
  }
  modalNorm = (float)(2.2 / pm::sqrt(norm));

  // Case / rim: short diffuse network
  const double fdnMs[FDN_N] = {7.3, 11.1, 13.7, 17.9, 21.3, 26.9, 31.1, 37.7};
  for (int i = 0; i < FDN_N; ++i) {
    int len = (int)(fdnMs[i] * 0.001 * fs);
    if (len >= FDN_MAX) len = FDN_MAX - 1;
    if (len < 8) len = 8;
    fdnLen[i] = len;
    fdnIdx[i] = 0;
    for (int j = 0; j < FDN_MAX; ++j) fdnBuf[i][j] = 0.f;
    fdnLpS[i] = 0.f;
    double T60 = 0.55;
    fdnG[i] = (float)pm::exp(-LN1000 * len / (fs * T60));
    fdnLpA[i] = (float)pm::exp(-TWO_PI * 2500.0 / fs);
  }

  // Room: 16-line FDN with Householder feedback
  const double roomMs[ROOM_N] = {29.1, 31.7, 35.3, 38.9, 41.3, 45.7, 49.9, 53.1,
                                 57.7, 61.3, 66.1, 70.9, 75.3, 80.9, 86.3, 93.1};
  for (int i = 0; i < ROOM_N; ++i) {
    int len = (int)(roomMs[i] * 0.001 * fs);
    if (len >= ROOM_MAX) len = ROOM_MAX - 1;
    roomLen[i] = len;
    roomIdx[i] = 0;
    for (int j = 0; j < ROOM_MAX; ++j) roomBuf[i][j] = 0.f;
    roomLpS[i] = 0.f;
    roomG[i] = (float)pm::exp(-LN1000 * len / (fs * 1.7));
  }
  roomLpA = (float)pm::exp(-TWO_PI * 4500.0 / fs);
  designHighpass(roomHp, 80.0, 0.7, fs);

  // Action noises: key bed thump, hammer/shank knock, felt click, damper
  designBandpass(knockLow, 95.0, 2.5, fs);
  designBandpass(knockMid, 420.0, 2.0, fs);
  designBandpass(knockClick, 2600.0, 1.2, fs);
  designBandpass(releaseBp, 900.0, 1.0, fs);
  pendingKnock = pendingKnockTreble = pendingRelease = 0.f;
  knockAmp = knockTreble = 0.f;
  knockLen = (int)(0.0012 * fs);
  knockPos = knockLen;
  knockNoiseEnv = releaseNoiseEnv = 0.f;
  noiseSeed = 12345u;

  dcxL = dcyL = dcxR = dcyR = 0.f;
  outGain = 0.011f;
  symCoef = 1.0f / 40000.0f;
}

void Piano::designKey(int k) {
  Key& key = keys[k];
  const double midi = key.midi;
  unsigned seed = 0x9E3779B9u ^ (unsigned)(key.midi * 7919);

  double fet = 440.0 * pm::pow(2.0, (midi - 69.0) / 12.0);
  double f1 = fet * pm::pow(2.0, interp(kStretch, midi, false) / 1200.0);
  // keep the highest strings below a safe fraction of Nyquist
  key.f1 = (float)f1;
  key.B = (float)interp(kB, midi, true);
  key.n = numStrings(key.midi);
  key.loopLen = (float)(fs / f1);

  double Z = interp(kZ, midi, true);
  double T = interp(kT60, midi, true) * params[P_DECAY];
  // Bridge admittance needed for the prompt decay of the unison in phase.
  double Tb = 1.1 * T;
  double r = LN1000 / (2.0 * key.n * f1 * Tb);  // Z * Y
  if (r > 0.05) r = 0.05;
  double Ytarget = r / Z;
  key.Zb = (float)(1.0 / (0.6 * Ytarget));
  double Tint = 10.0 * T;                       // internal losses -> aftersound
  double Thf = interp(kT60hf, midi, true);
  double fhf = 2.0 * f1;
  if (fhf < 4000.0) fhf = 4000.0;
  if (fhf > 0.45 * fs) fhf = 0.45 * fs;
  double invThfInt = 1.0 / Thf - 1.0 / Tb;
  if (invThfInt < 1.0 / Tint) invThfInt = 1.0 / Tint;

  // unison detuning (cents)
  double spread = (0.8 + 1.4 * rnd(seed)) * params[P_DETUNE] *
                  interp(kDetScale, midi, false);
  double det[MAX_UNISON] = {0, 0, 0};
  if (key.n == 2) {
    det[0] = -0.5 * spread;
    det[1] = 0.5 * spread;
  } else if (key.n == 3) {
    det[0] = -spread * (0.6 + 0.4 * rnd(seed));
    det[1] = spread * 0.15 * (rnd(seed) - 0.5);
    det[2] = spread * (0.6 + 0.4 * rnd(seed));
  }

  double sumZ = 0;
  float* dummy = nullptr;
  for (int i = 0; i < key.n; ++i) {
    String& s = key.s[i];
    s.Z = (float)Z;
    sumZ += Z;
    double fi = f1 * pm::pow(2.0, det[i] / 1200.0);
    designString(key, s, fi, Tint, 1.0 / invThfInt, fhf, dummy);
    // horizontal polarization: a fraction of a cent away from the vertical
    double hdet = (0.08 + 0.25 * rnd(seed)) * (rnd(seed) < 0.5 ? -1 : 1) *
                  params[P_DETUNE];
    double D = s.loopDelay;
    double dh = (1.0 - s.thC) / (1.0 + s.thC);
    dh += D * (pm::pow(2.0, -hdet / 1200.0) - 1.0);
    if (dh < 0.1) dh = 0.1;
    if (dh > 2.5) dh = 2.5;
    s.thC2 = (float)((1 - dh) / (1 + dh));
  }
  key.sumZ = (float)sumZ;

  // Bridge modes: the soundboard seen from this point of the bridge. Mode
  // frequencies are shared by all keys; their strength follows a smooth
  // spatial pattern along the bridge, so neighbouring keys are similar and
  // every key has its own fingerprint of faster and slower partials.
  {
    double xk = (midi - 21.0) / 87.0;
    double y0 = 1.0 / key.Zb;
    for (int m = 0; m < BRIDGE_MODES; ++m) {
      double u = (m + 0.5) / BRIDGE_MODES;
      unsigned ms = 0xB5297A4Du + (unsigned)m * 2654435761u;
      double f = 55.0 * pm::pow(2600.0 / 55.0, u) * (0.93 + 0.14 * rnd(ms));
      double q = 18.0 + 20.0 * rnd(ms);
      double phase = 6.283 * rnd(ms);
      double shape = pm::sin(3.14159 * (1.0 + 2.5 * u * (m % 5 + 1)) * xk + phase);
      double amp = Ytarget * 1.5 * (0.15 + 0.85 * shape * shape);
      double w = TWO_PI * f / fs, cw = pm::cos(w), sw = pm::sin(w);
      double alpha = sw / (2 * q), a0 = 1 + alpha;
      key.bmB0[m] = (float)(amp * alpha / a0);
      key.bmA1[m] = (float)(-2 * cw / a0);
      key.bmA2[m] = (float)((1 - alpha) / a0);
      key.bmZ1[m] = key.bmZ2[m] = 0.f;
      y0 += amp * alpha / a0;
    }
    key.y0 = (float)y0;
    key.yH = (float)(0.05 * Ytarget);
    key.chi = 0.12f;
  }

  // Longitudinal string modes (harmonic, no stiffness): bass and mid only.
  key.nL = 0;
  if (midi <= 76) {
    double fL = f1 * interp(kLongRatio, midi, false);
    for (int m = 0; m < LONG_MODES; ++m) {
      double f = fL * (m + 1);
      if (f > 0.4 * fs || f > 9000.0) break;
      designBandpass(key.lres[m], f, 90.0 + 60.0 * m, fs);
      key.nL = m + 1;
    }
    key.lGain = (float)interp(kNL, midi, true);
  }
  // Duplex scale: short, undamped string ends beyond the bridge (treble).
  key.nD = 0;
  if (midi >= 52) {
    const double mult[DUPLEX] = {3.03, 4.06};
    for (int m = 0; m < DUPLEX; ++m) {
      double f = f1 * mult[m] * (1.0 + 0.004 * (rnd(seed) - 0.5));
      if (f > 0.4 * fs) break;
      designBandpass(key.dres[m], f, 350.0, fs);
      key.nD = m + 1;
    }
    key.dGain = 0.035f;
  }
  key.hAlpha = interp(kHAlpha, midi, true);
  // A real hammer never meets the unison strings perfectly evenly. This is
  // what puts energy into the slowly decaying out-of-phase modes.
  for (int i = 0; i < MAX_UNISON; ++i) {
    key.hOff[i] = (float)((rnd(seed) - 0.5) * 2.4e-4);
    key.hKv[i] = (float)(1.0 + 0.25 * (rnd(seed) - 0.5));
  }

  // hammer
  key.hm = interp(kHMass, midi, false) * 0.001;
  key.hp = interp(kHExp, midi, false);
  double Tc = interp(kHContact, midi, true) * 0.001;
  double v = 2.0;
  double I = contactIntegral(key.hp);
  double xm = Tc * v / (2.0 * I);
  key.hK = (key.hp + 1.0) * key.hm * v * v / (2.0 * pm::pow(xm, key.hp + 1.0));
  key.hammerOn = false;
  key.strikeCount = key.n;
  key.feltScale = 1.0f;

  // dampers: none above F#6 (midi 90), like most grands
  key.hasDamper = key.midi <= 89;
  double Td = interp(kDampT60, midi, true);
  key.dampDamped = (float)pm::exp(-LN1000 * (fs / f1) / (fs * Td));

  // stereo position, pianist's perspective (bass left)
  double pos = (midi - 64.5) / 43.5;  // -1..1
  double pan = pos * params[P_WIDTH];
  double ang = (pan + 1.0) * 0.25 * 3.14159265358979;
  key.panL = (float)pm::cos(ang);
  key.panR = (float)pm::sin(ang);

  // String nonlinearity: strongest in the wound bass strings.
  key.nlGain = (float)(interp(kNL, midi, true));
  key.nlHpX = key.nlHpY = 0.f;
}

void Piano::designString(Key& key, String& s, double f1, double Tint,
                         double ThfInt, double fhf, float*&) {
  const double w1 = TWO_PI * f1 / fs;
  const double P = fs / f1;
  const double B = key.B;
  const double f0 = f1 / pm::sqrt(1.0 + B);

  // --- loss filter ---
  // One-pole lowpass whose gain matches the wanted decay exactly at the
  // fundamental (Tint) and at fhf (ThfInt).
  double g1 = pm::exp(-LN1000 * P / (fs * Tint));
  double ghf = pm::exp(-LN1000 * P / (fs * ThfInt));
  double wh = TWO_PI * fhf / fs;
  if (wh <= w1 * 1.05) wh = w1 * 1.05;
  double rho = ghf / g1;
  auto mag = [&](double p, double w) {
    return 1.0 / pm::sqrt(1 - 2 * p * pm::cos(w) + p * p);
  };
  double lo = 0.0, hi = 0.999;
  for (int it = 0; it < 60; ++it) {
    double p = 0.5 * (lo + hi);
    double ratio = mag(p, wh) / mag(p, w1);
    if (ratio > rho) lo = p; else hi = p;
  }
  double lp = 0.5 * (lo + hi);
  double g0 = g1 / mag(lp, w1);  // b0
  // the gain below the fundamental must never exceed 1 (stability)
  if (g0 / (1.0 - lp) > 0.99995) g0 = 0.99995 * (1.0 - lp);
  s.lossP = (float)lp;
  s.lossB0 = (float)g0;
  s.lossS = 0.f;

  // --- dispersion design ---
  // The loop phase lag must equal 2*pi*k at every partial frequency
  // f_k = k f0 sqrt(1 + B k^2). Two candidate structures are designed:
  //   (a) cascade of identical first-order allpasses (cheap, fine in treble)
  //   (b) cascade of second-order allpasses placed by splitting the required
  //       dispersion phase into 2*pi chunks (Abel/Valimaki/Smith 2010 style),
  //       needed for the strongly dispersive bass strings.
  // The structure with the smaller worst-case partial error (cents) wins.
  const double c = TWO_PI * f0 / fs;
  auto kOf = [&](double w) {
    double q = w / c;
    return pm::sqrt((-1.0 + pm::sqrt(1.0 + 4.0 * B * q * q)) / (2.0 * B));
  };
  auto wOfK = [&](double k) { return c * k * pm::sqrt(1.0 + B * k * k); };
  auto tauReq = [&](double w) {
    double k = kOf(w);
    return TWO_PI * pm::sqrt(1.0 + B * k * k) / (c * (1.0 + 2.0 * B * k * k));
  };
  auto lossLag = [&](double w) {
    return pm::atan2(lp * pm::sin(w), 1.0 - lp * pm::cos(w));
  };
  auto lossGd = [&](double w) {
    double h = 1e-6;
    return (lossLag(w + h) - lossLag(w > h ? w - h : 0.0)) / (w > h ? 2 * h : h);
  };
  double fmax = 5000.0;
  if (fmax > 0.42 * fs) fmax = 0.42 * fs;
  int K = 1;
  for (int k = 2; k <= 120; ++k) {
    if (wOfK(k) * fs / TWO_PI < fmax) K = k; else break;
  }

  // Given a dispersion phase-lag function, fix the bulk delay + Thiran so
  // partial 1 is exact, and return the worst partial error in cents.
  struct Fit { int N; double d; double err; };
  auto finalize = [&](auto dispLag) {
    Fit r{0, 0.0, 1e9};
    double Dneed = (TWO_PI - dispLag(w1) - lossLag(w1)) / w1;
    int N = (int)pm::floor(Dneed - 0.5);
    if (N < 3) return r;
    double d = Dneed - N;
    for (int it = 0; it < 8; ++it) {
      double cth = (1 - d) / (1 + d);
      d += (Dneed - N) - apDelay(w1, cth);
      if (d < 0.1) d = 0.1;
      if (d > 2.5) d = 2.5;
    }
    double cth = (1 - d) / (1 + d);
    auto L = [&](double w) {
      return w * N + w * apDelay(w, cth) + lossLag(w) + dispLag(w);
    };
    double err = 0.0;
    int step = K > 40 ? 2 : 1;
    for (int k = 2; k <= K; k += step) {
      double wk = wOfK(k);
      double e = L(wk) - TWO_PI * k;
      double h = 1e-5;
      double dL = (L(wk + h) - L(wk - h)) / (2 * h);
      double dw = -e / dL;
      double cents = 1200.0 * pm::log((wk + dw) / wk) / 0.69314718055994530942;
      if (pm::fabs(cents) > err) err = pm::fabs(cents);
    }
    r.N = N; r.d = d; r.err = err;
    return r;
  };

  // (a) first-order cascade: match partial 1 and K, choose M by error
  int foM = 0;
  double foA = 0.0;
  Fit foFit = finalize([&](double) { return 0.0; });
  if (K >= 2) {
    double wK = wOfK(K);
    for (int M = 1; M <= MAX_AP; ++M) {
      auto D = [&](double a) {
        return TWO_PI / w1 - M * apDelay(w1, a) - lossDelay(w1, lp);
      };
      auto g = [&](double a) {
        return wK * (D(a) + M * apDelay(wK, a) + lossDelay(wK, lp)) - TWO_PI * K;
      };
      double aLo = -0.95, aHi = 0.0;
      if (g(aLo) > 0) {
        if (D(aLo) < 3.6) break;
        aHi = aLo;  // use the strongest feasible setting
      } else {
        for (int it = 0; it < 50; ++it) {
          double a = 0.5 * (aLo + aHi);
          if (g(a) > 0) aHi = a; else aLo = a;
        }
      }
      double a = 0.5 * (aLo + aHi);
      if (D(a) < 3.6) break;
      Fit f = finalize([&](double w) { return M * w * apDelay(w, a); });
      if (f.err < foFit.err - 0.05) { foFit = f; foM = M; foA = a; }
      if (f.err < 0.5) break;
    }
  }

  // (b) second-order cascade
  int bqN = 0;
  double bqR[MAX_BQ], bqT[MAX_BQ];
  Fit bqFit{0, 0.0, 1e9};
  if (K >= 4) {
    const int G = 512;
    double wmax = wOfK(K + 0.5);
    if (wmax > 0.45 * TWO_PI) wmax = 0.45 * TWO_PI;
    double theta[G + 1];
    const double margins[2] = {1.2, 2.5};
    const double betas[6] = {0.35, 0.5, 0.65, 0.8, 1.0, 1.3};
    for (double m : margins) {
      double Db = tauReq(wmax) - lossGd(wmax) - m;
      if (Db < 3.0) continue;
      theta[0] = 0.0;
      double prev = tauReq(1e-9) - lossGd(0.0) - Db;
      for (int i = 1; i <= G; ++i) {
        double w = wmax * i / G;
        double t = tauReq(w) - lossGd(w) - Db;
        theta[i] = theta[i - 1] + 0.5 * (t + prev) * (wmax / G);
        prev = t;
      }
      int nb = (int)(theta[G] / TWO_PI + 0.5);
      if (nb < 1) continue;
      if (nb > MAX_BQ) nb = MAX_BQ;
      auto wAt = [&](double th) {  // inverse of theta on the grid
        if (th <= 0) return 0.0;
        for (int i = 1; i <= G; ++i)
          if (theta[i] >= th) {
            double u = (th - theta[i - 1]) / (theta[i] - theta[i - 1] + 1e-30);
            return wmax * (i - 1 + u) / G;
          }
        return wmax;
      };
      double total = theta[G];
      double cen[MAX_BQ], bw[MAX_BQ];
      for (int i = 0; i < nb; ++i) {
        double e0 = wAt(total * i / nb), e1 = wAt(total * (i + 1) / nb);
        cen[i] = wAt(total * (i + 0.5) / nb);
        bw[i] = e1 - e0;
      }
      for (double beta : betas) {
        double rr[MAX_BQ];
        for (int i = 0; i < nb; ++i) {
          double r = pm::exp(-beta * bw[i]);
          if (r > 0.99999) r = 0.99999;
          rr[i] = r;
        }
        auto lag = [&](double w) {
          double s = 0.0;
          for (int i = 0; i < nb; ++i) {
            double r = rr[i], th = cen[i];
            s += 2.0 * w +
                 2.0 * pm::atan2(r * pm::sin(w - th), 1.0 - r * pm::cos(w - th)) +
                 2.0 * pm::atan2(r * pm::sin(w + th), 1.0 - r * pm::cos(w + th));
          }
          return s;
        };
        Fit f = finalize(lag);
        if (f.err < bqFit.err) {
          bqFit = f;
          bqN = nb;
          for (int i = 0; i < nb; ++i) { bqR[i] = rr[i]; bqT[i] = cen[i]; }
        }
      }
    }
  }

  Fit fit;
  bool useBq = bqN > 0 && bqFit.err < 0.7 * foFit.err;
  if (useBq) {
    fit = bqFit;
    s.M = 0;
    s.apA = 0.f;
    s.nb = bqN;
    for (int i = 0; i < bqN; ++i) {
      s.bqA1[i] = (float)(-2.0 * bqR[i] * pm::cos(bqT[i]));
      s.bqA2[i] = (float)(bqR[i] * bqR[i]);
    }
  } else {
    fit = foFit;
    s.M = foM;
    s.apA = (float)foA;
    s.nb = 0;
  }
  if (fit.err > 1e8) {  // nothing feasible: plain delay
    fit = finalize([&](double) { return 0.0; });
    s.M = 0; s.nb = 0;
  }
  for (int i = 0; i < MAX_AP; ++i) s.apS[i] = 0.f;
  for (int i = 0; i < MAX_BQ; ++i) s.bqS1[i] = s.bqS2[i] = 0.f;
  s.designErrCents = (float)fit.err;
  int N = fit.N;
  double d = fit.d;
  s.thC = (float)((1 - d) / (1 + d));
  s.thS = 0.f;
  s.loopDelay = (float)(N + d);
  // a real hammer is ~2 cm wide and meets the unison strings at slightly
  // different points: spread the strike position per string
  double beta = interp(kBeta, key.midi, false) *
                (1.0 + 0.05 * ((int)(&s - key.s) - 0.5 * (key.n - 1)));
  // strike point measured along the whole loop (filters included)
  int lenA = (int)(beta * (TWO_PI / w1) + 0.5);
  if (lenA > N - 2) lenA = N - 2;
  if (lenA < 1) lenA = 1;
  int rest = N - lenA;
  if (rest < 2) rest = 2;
  s.A.len = lenA;
  s.B1.len = rest / 2;
  s.B2.len = rest - rest / 2;
  s.A.idx = s.B1.idx = s.B2.idx = 0;
  s.ys = 0.f;
  s.x = 0.f;
}

void Piano::allocateBuffers() {
  float* p = pool;
  for (int k = 0; k < NUM_KEYS; ++k) {
    Key& key = keys[k];
    for (int i = 0; i < key.n; ++i) {
      String& s = key.s[i];
      int need = 2 * (s.A.len + s.B1.len + s.B2.len);
      if (p + need > pool + POOL_SIZE) p = pool;  // cannot happen up to 192 kHz
      s.A.buf = p; p += s.A.len;
      s.B1.buf = p; p += s.B1.len;
      s.B2.buf = p; p += s.B2.len;
      s.hA = s.A; s.hB1 = s.B1; s.hB2 = s.B2;
      s.hA.buf = p; p += s.A.len;
      s.hB1.buf = p; p += s.B1.len;
      s.hB2.buf = p; p += s.B2.len;
    }
    key.active = true;
    deactivate(key);
  }
}

static void clearHorizontal(String& s) {
  s.hA.clear();
  s.hB1.clear();
  s.hB2.clear();
  s.thS2 = 0.f;
  s.lossS2 = 0.f;
  for (int m = 0; m < MAX_AP; ++m) s.apS2[m] = 0.f;
  for (int b = 0; b < MAX_BQ; ++b) s.bqS1h[b] = s.bqS2h[b] = 0.f;
  s.xh = 0.f;
}

void Piano::activate(Key& k) {
  if (k.active) return;
  for (int i = 0; i < k.n; ++i) {
    String& s = k.s[i];
    s.A.clear();
    s.B1.clear();
    s.B2.clear();
    s.thS = 0.f;
    s.lossS = 0.f;
    for (int m = 0; m < MAX_AP; ++m) s.apS[m] = 0.f;
    for (int b = 0; b < MAX_BQ; ++b) s.bqS1[b] = s.bqS2[b] = 0.f;
    s.ys = 0.f;
    s.x = 0.f;
    clearHorizontal(s);
    k.cPrev[i] = 0.0;
  }
  for (int m = 0; m < BRIDGE_MODES; ++m) k.bmZ1[m] = k.bmZ2[m] = 0.f;
  for (int m = 0; m < LONG_MODES; ++m) k.lres[m].z1 = k.lres[m].z2 = 0.f;
  for (int m = 0; m < DUPLEX; ++m) k.dres[m].z1 = k.dres[m].z2 = 0.f;
  k.struck = false;
  k.active = true;
  k.level = 0.f;
  k.quietSamples = 0;
  k.damp = k.dampTarget;
  k.nlHpX = k.nlHpY = 0.f;
  for (int t = 0; t < MAX_BLOCK; ++t) k.prevFb[t] = 0.f;
}

void Piano::deactivate(Key& k) {
  k.active = false;
  k.hammerOn = false;
  k.keyDown = false;
  k.level = 0.f;
  k.quietSamples = 0;
  k.dampTarget = k.hasDamper ? k.dampDamped : 1.0f;
  k.damp = k.dampTarget;
}

void Piano::updateDamper(Key& k) {
  bool lifted = !k.hasDamper || k.keyDown || pedalDown;
  k.dampTarget = lifted ? 1.0f : k.dampDamped;
}

void Piano::noteOn(int midi, int velocity) {
  int i = midi - FIRST_MIDI;
  if (i < 0 || i >= NUM_KEYS) return;
  if (velocity <= 0) { noteOff(midi); return; }
  Key& k = keys[i];
  k.keyDown = true;
  updateDamper(k);
  if (!k.active) activate(k);
  if (!k.struck) {
    for (int i = 0; i < k.n; ++i) clearHorizontal(k.s[i]);
    k.struck = true;
  }
  k.damp = 1.0f;
  double v01 = velocity / 127.0;
  double vh = 0.25 + 5.5 * pm::pow(v01, params[P_VELCURVE]);
  k.vh = vh;
  k.yh = k.s[0].ys - vh / fs * 0.5;
  k.hammerOn = true;
  k.hammerSamples = 0;
  // action noise: grows faster than linearly with key speed
  float kn = (float)(v01 * v01 * (0.6 + 0.4 * v01));
  pendingKnock += kn;
  pendingKnockTreble += kn * (float)((k.midi - 21) / 87.0);
  if (softDown) {
    k.strikeCount = (k.n == 3) ? 2 : 1;
    k.feltScale = 0.6f;
  } else {
    k.strikeCount = k.n;
    k.feltScale = 1.0f;
  }
}

void Piano::noteOff(int midi) {
  int i = midi - FIRST_MIDI;
  if (i < 0 || i >= NUM_KEYS) return;
  Key& k = keys[i];
  k.keyDown = false;
  updateDamper(k);
  if (k.active && k.hasDamper && !pedalDown)
    pendingRelease += 0.15f + 0.85f * (k.level > 0.5f ? 1.f : k.level * 2.f);
}

void Piano::sustain(float v) {
  bool down = v >= 0.5f;
  if (down == pedalDown) return;
  pedalDown = down;
  pendingRelease += down ? 0.5f : 0.9f;  // dampers lifting / landing
  for (int i = 0; i < NUM_KEYS; ++i) {
    Key& k = keys[i];
    updateDamper(k);
    // With the dampers lifted every string can ring sympathetically.
    if (down && params[P_SYMPATHETIC] > 0.f && !k.active) activate(k);
  }
}

void Piano::softPedal(float v) { softDown = v >= 0.5f; }

void Piano::allNotesOff() {
  pedalDown = false;
  for (int i = 0; i < NUM_KEYS; ++i) deactivate(keys[i]);
}

void Piano::setParam(int id, float value) {
  if (id < 0 || id >= P_NUM) return;
  params[id] = value;
  if (id == P_DECAY || id == P_DETUNE || id == P_WIDTH) {
    // these change the string design: re-design every key (silences them)
    for (int k = 0; k < NUM_KEYS; ++k) designKey(k);
    allocateBuffers();
  }
}

int Piano::activeKeys() const {
  int c = 0;
  for (int i = 0; i < NUM_KEYS; ++i) c += keys[i].active ? 1 : 0;
  return c;
}

// Hammer felt with hysteresis (simplified Stulov / Hunt-Crossley):
//   F = K * [ (1+e) c^p - e * cPrev^p ],  e = alpha_h / dt
// where c = c0 - a*F is the felt compression at the end of the step.
// Solved for F >= 0 with Newton's method from below. Returns c^p via cpOut.
static inline double solveContact(double c0, double a, double K, double p,
                                  double e, double cpPrev, double& cpOut) {
  cpOut = 0.0;
  if (c0 <= 0.0) return 0.0;
  if (K * ((1 + e) * pm::pow(c0, p) - e * cpPrev) <= 0.0) {
    cpOut = pm::pow(c0, p);
    return 0.0;  // felt relaxing faster than the hammer retreats
  }
  double F = 0.0, cp = 0.0;
  for (int it = 0; it < 14; ++it) {
    double c = c0 - a * F;
    if (c <= 0.0) { cp = 0.0; break; }
    double cpm1 = pm::pow(c, p - 1.0);
    cp = cpm1 * c;
    double h = F - K * ((1 + e) * cp - e * cpPrev);
    double dh = 1.0 + K * (1 + e) * p * a * cpm1;
    double step = h / dh;
    F -= step;
    if (step > -1e-9 * (F + 1e-9) && step < 1e-9 * (F + 1e-9)) break;
  }
  if (F < 0.0) F = 0.0;
  cpOut = cp;
  return F;
}

// One wave passing the bridge-end filters (fractional delay, dispersion,
// losses) of a polarization.
static inline float bridgeFilters(String& s, float x, float thC, float& thS,
                                  float* apS, float* bq1, float* bq2,
                                  float& lossS) {
  float y = thC * x + thS;
  thS = x - thC * y;
  x = y;
  const float a = s.apA;
  for (int m = 0; m < s.M; ++m) {
    y = a * x + apS[m];
    apS[m] = x - a * y;
    x = y;
  }
  for (int b = 0; b < s.nb; ++b) {
    const float a1 = s.bqA1[b], a2 = s.bqA2[b];
    y = a2 * x + bq1[b];
    bq1[b] = a1 * x - a1 * y + bq2[b];
    bq2[b] = x - a2 * y;
    x = y;
  }
  y = s.lossB0 * x + s.lossP * lossS;
  lossS = y;
  return y;
}

void Piano::processKey(Key& k, int n, float* bridgeOut) {
  const float dt = (float)(1.0 / fs);
  const double ddt = 1.0 / fs;
  const float dampRate = (float)(1.0 - pm::exp(-1.0 / (0.012 * fs)));
  const float symG = symCoef * params[P_SYMPATHETIC];
  const float leak = 0.9995f;
  const double K = k.hK * params[P_HARDNESS] * k.feltScale;
  const double meff = k.hm / (k.strikeCount > 0 ? k.strikeCount : 1);
  const double eps = k.hAlpha / ddt;
  const float nlG = 1.5f * params[P_STRINGNL] * k.nlGain;
  const float lG = 50.0f * params[P_STRINGNL] * k.lGain;
  const float hFrac = 0.15f;  // hammer is never perfectly vertical
  const bool horiz = k.struck;
  const float sumZ = k.sumZ;
  float peak = 0.f;

  for (int t = 0; t < n; ++t) {
    double Fsum = 0.0;
    float sZx = 0.f, sZxh = 0.f, sq = 0.f;
    for (int i = 0; i < k.n; ++i) {
      String& s = k.s[i];
      // --- vertical polarization ---
      float aout = s.A.read();
      float b1out = s.B1.read();
      float b2out = s.B2.read();
      float rin = -aout;   // reflected (inverted) at the agraffe
      float lin = b2out;   // coming back from the bridge
      float f2z = 0.f;
      if (k.hammerOn && i < k.strikeCount) {
        double c0 = k.yh + k.vh * ddt - (s.ys + (rin + lin) * ddt) + k.hOff[i];
        double a = ddt * ddt / meff + ddt / (2.0 * s.Z);
        double cp;
        double F = solveContact(c0, a, K * k.hKv[i], k.hp, eps, k.cPrev[i], cp);
        k.cPrev[i] = cp;
        Fsum += F;
        f2z = (float)(F / (2.0 * s.Z));
      }
      float vs = rin + lin + f2z;
      s.ys = s.ys * leak + vs * dt;
      s.A.write(lin + f2z);
      s.B1.write(rin + f2z);
      float x = bridgeFilters(s, b1out, s.thC, s.thS, s.apS, s.bqS1, s.bqS2,
                              s.lossS) * k.damp;
      s.x = x;
      sZx += s.Z * x;
      sq += x * x;

      // --- horizontal polarization ---
      if (horiz) {
        float ha = s.hA.read();
        float hb1 = s.hB1.read();
        float hb2 = s.hB2.read();
        float hf = hFrac * f2z;
        s.hA.write(hb2 + hf);
        s.hB1.write(-ha + hf);
        float xh = bridgeFilters(s, hb1, s.thC2, s.thS2, s.apS2, s.bqS1h,
                                 s.bqS2h, s.lossS2) * k.damp;
        s.xh = xh;
        sZxh += s.Z * xh;
        sq += xh * xh;
      }
    }

    // --- bridge junction, vertical: strings + modal soundboard admittance ---
    float st = 0.f;
    for (int m = 0; m < BRIDGE_MODES; ++m) st += k.bmZ1[m];
    float vg = symG * (globalPrev[t] - k.prevFb[t]);
    float F = (2.f * sZx - sumZ * (st + vg)) / (1.f + sumZ * k.y0);
    float vb = k.y0 * F + st + vg;
    for (int m = 0; m < BRIDGE_MODES; ++m) {
      // TDF2 bandpass: b1 = 0, b2 = -b0
      float b0 = k.bmB0[m];
      float y = b0 * F + k.bmZ1[m];
      k.bmZ1[m] = -k.bmA1[m] * y + k.bmZ2[m];
      k.bmZ2[m] = -b0 * F - k.bmA2[m] * y;
    }
    for (int i = 0; i < k.n; ++i) k.s[i].B2.write(vb - k.s[i].x);

    // --- bridge junction, horizontal: weak coupling, driven by the vertical ---
    float Fh = 0.f;
    if (horiz) {
      Fh = (2.f * sZxh - sumZ * k.chi * vb) / (1.f + sumZ * k.yH);
      float vbh = k.yH * Fh + k.chi * vb;
      for (int i = 0; i < k.n; ++i) k.s[i].hB2.write(vbh - k.s[i].xh);
    }

    globalCur[t] += F;       // linear vertical force couples to other strings
    k.prevFb[t] = F;
    float Fb = F + 0.3f * Fh;

    // Tension modulation (squared transverse motion): phantom partials
    // directly at the bridge, and the longitudinal modes it drives.
    float hy = 0.995f * (k.nlHpY + sq - k.nlHpX);
    k.nlHpX = sq;
    k.nlHpY = hy;
    Fb += nlG * hy;
    for (int m = 0; m < k.nL; ++m) Fb += lG * k.lres[m].tick(hy);
    // duplex segments ring along with the bridge
    for (int m = 0; m < k.nD; ++m) Fb += k.dGain * k.dres[m].tick(F);

    bridgeOut[t] = Fb;
    float aF = Fb < 0 ? -Fb : Fb;
    if (aF > peak) peak = aF;

    if (k.hammerOn) {
      k.vh -= Fsum * ddt / k.hm;
      k.yh += k.vh * ddt;
      ++k.hammerSamples;
      if (k.hammerSamples > (int)(0.25 * fs) ||
          (k.vh < 0 && k.yh < k.s[0].ys - 0.004))
        k.hammerOn = false;
    }
    k.damp += (k.dampTarget - k.damp) * dampRate;
  }

  // safety: a numerical blow-up silences the key instead of the speakers
  if (!(peak < 1e5f)) {
    for (int t = 0; t < n; ++t) bridgeOut[t] = 0.f;
    k.active = true;
    deactivate(k);
    return;
  }
  // activity tracking
  k.level = peak;
  bool canStop = !k.hammerOn && !k.keyDown;
  const float thresh = (k.dampTarget < 1.0f) ? 2e-3f : 2e-4f;
  if (canStop && peak < thresh && !(pedalDown && params[P_SYMPATHETIC] > 0.f)) {
    k.quietSamples += n;
    if (k.quietSamples > (int)(0.1 * fs)) deactivate(k);
  } else {
    k.quietSamples = 0;
  }
}

void Piano::process(float* outL, float* outR, int n) {
  if (n > MAX_BLOCK) n = MAX_BLOCK;
  float bridge[MAX_BLOCK];
  float sumL[MAX_BLOCK], sumR[MAX_BLOCK], sumM[MAX_BLOCK];
  for (int t = 0; t < n; ++t) {
    sumL[t] = sumR[t] = sumM[t] = 0.f;
    globalCur[t] = 0.f;
  }
  for (int i = 0; i < NUM_KEYS; ++i) {
    Key& k = keys[i];
    if (!k.active) continue;
    processKey(k, n, bridge);
    for (int t = 0; t < n; ++t) {
      float b = bridge[t];
      sumL[t] += b * k.panL;
      sumR[t] += b * k.panR;
      sumM[t] += b;
    }
  }
  for (int t = 0; t < n; ++t) globalPrev[t] = globalCur[t];
  for (int t = n; t < MAX_BLOCK; ++t) globalPrev[t] = 0.f;

  const float sb = params[P_SOUNDBOARD];
  const float roomMix = params[P_ROOM];
  const float hn = params[P_HAMMERNOISE];
  const float g = outGain * params[P_VOLUME];
  const float inv8 = 0.35355339f;  // 1/sqrt(8)
  const float knockDecay = (float)pm::exp(-1.0 / (0.0035 * fs));
  const float relDecay = (float)pm::exp(-1.0 / (0.025 * fs));
  // action noise excitation for this block (scaled to bridge-force units)
  const float knockScale = 120.0f * hn;
  if (pendingKnock > 0.f) {
    // raised-cosine force pulse into the soundboard (hammer + key impact)
    knockAmp = pendingKnock * knockScale;
    knockTreble = pendingKnockTreble * knockScale;
    knockPos = 0;
  }
  float kImp = 0.f, kTre = 0.f;
  float rImp = pendingRelease * 6.0f * hn;
  pendingKnock = pendingKnockTreble = pendingRelease = 0.f;

  for (int t = 0; t < n; ++t) {
    // --- action noises ---
    float ex = kImp, exT = kTre;
    if (knockPos < knockLen) {
      float w = 0.5f - 0.5f * (float)pm::cos(TWO_PI * (knockPos + 0.5) / knockLen);
      ex = knockAmp * w;
      exT = knockTreble * w;
      ++knockPos;
    }
    const float invLen = 1.0f / (float)knockLen;
    knockNoiseEnv = knockNoiseEnv * knockDecay + (exT + 0.3f * ex) * invLen;
    releaseNoiseEnv = releaseNoiseEnv * relDecay + ((t == 0) ? rImp : 0.f);
    // the key/hammer impact force goes straight into the soundboard; the
    // action itself adds a dull thump, a woody knock and a felt click
    float knock = knockLow.tick(ex * 0.6f) + knockMid.tick(ex * 0.3f) +
                  knockClick.tick(noise(noiseSeed) * knockNoiseEnv);
    float rel = releaseBp.tick(noise(noiseSeed) * releaseNoiseEnv);
    float action = knock + rel;

    // --- soundboard ---
    float in = hpSB.tick(sumM[t] + 0.5f * ex) + action;
    float mL = 0.f, mR = 0.f;
    for (int i = 0; i < SB_MODES; ++i) {
      float y = modes[i].tick(in);
      mL += modeWL[i] * y;
      mR += modeWR[i] * y;
    }
    mL *= modalNorm;
    mR *= modalNorm;

    // --- case / rim diffusion ---
    float o[FDN_N];
    for (int i = 0; i < FDN_N; ++i) {
      float r = fdnBuf[i][fdnIdx[i]];
      fdnLpS[i] = (1.f - fdnLpA[i]) * r + fdnLpA[i] * fdnLpS[i];
      o[i] = fdnLpS[i] * fdnG[i];
    }
    float h[FDN_N];
    for (int i = 0; i < FDN_N; ++i) h[i] = o[i];
    for (int len = 1; len < FDN_N; len <<= 1)
      for (int i = 0; i < FDN_N; i += len << 1)
        for (int j = i; j < i + len; ++j) {
          float a = h[j], b = h[j + len];
          h[j] = a + b;
          h[j + len] = a - b;
        }
    float caseIn = 0.5f * (mL + mR);
    for (int i = 0; i < FDN_N; ++i) {
      fdnBuf[i][fdnIdx[i]] = h[i] * inv8 + caseIn * ((i & 1) ? 0.25f : -0.25f);
      if (++fdnIdx[i] >= fdnLen[i]) fdnIdx[i] = 0;
    }
    float cL = o[0] - o[2] + o[4] - o[6];
    float cR = o[1] - o[3] + o[5] - o[7];

    // direct bridge sound + radiated board + case
    float dL = hpL.tick(sumL[t] + 0.5f * action);
    float dR = hpR.tick(sumR[t] + 0.5f * action);
    float L = dL * (1.f - 0.8f * sb) + sb * (mL + 0.35f * cL);
    float R = dR * (1.f - 0.8f * sb) + sb * (mR + 0.35f * cR);

    // --- room ---
    float ro[ROOM_N], sum = 0.f;
    for (int i = 0; i < ROOM_N; ++i) {
      float r = roomBuf[i][roomIdx[i]];
      roomLpS[i] = (1.f - roomLpA) * r + roomLpA * roomLpS[i];
      ro[i] = roomLpS[i] * roomG[i];
      sum += ro[i];
    }
    float hh = sum * (2.f / ROOM_N);
    float rin = roomHp.tick(0.5f * (L + R));
    for (int i = 0; i < ROOM_N; ++i) {
      roomBuf[i][roomIdx[i]] = ro[i] - hh + rin * ((i * 7 & 4) ? 0.3f : -0.3f);
      if (++roomIdx[i] >= roomLen[i]) roomIdx[i] = 0;
    }
    float rL = 0.f, rR = 0.f;
    for (int i = 0; i < ROOM_N; i += 2) {
      rL += (i & 2) ? ro[i] : -ro[i];
      rR += (i & 2) ? ro[i + 1] : -ro[i + 1];
    }
    L += roomMix * 0.5f * rL;
    R += roomMix * 0.5f * rR;

    // DC blockers
    float yl = L - dcxL + 0.9995f * dcyL; dcxL = L; dcyL = yl;
    float yr = R - dcxR + 0.9995f * dcyR; dcxR = R; dcyR = yr;
    // gentle safety saturation above about -3 dBFS
    float ol = yl * g, orr = yr * g;
    ol = ol / (1.f + 0.25f * ol * ol);
    orr = orr / (1.f + 0.25f * orr * orr);
    outL[t] = ol;
    outR[t] = orr;
  }
}

}  // namespace piano
