#ifndef PIANO_FREESTANDING
#include <cstdlib>
#endif
// piano.cpp - see piano.h for an overview of the model.
#include "piano.h"

namespace piano {

namespace {

constexpr double TWO_PI = 6.28318530717958647692;
constexpr double LN1000 = 6.90775527898213705205;

struct Pt { double midi, v; };

// Piecewise interpolation over a table, linear or in the log domain.
// A table of any length, so an instrument can bring its own set.
struct Tab { const Pt* t; int n; };
template <int N> constexpr Tab tab(const Pt (&t)[N]) { return Tab{t, N}; }

double interp(const Tab& a, double midi, bool logDomain) {
  const Pt* t = a.t;
  if (midi <= t[0].midi) return t[0].v;
  if (midi >= t[a.n - 1].midi) return t[a.n - 1].v;
  for (int i = 1; i < a.n; ++i) {
    if (midi <= t[i].midi) {
      double u = (midi - t[i - 1].midi) / (t[i].midi - t[i - 1].midi);
      if (logDomain)
        return pm::exp(pm::log(t[i - 1].v) * (1 - u) + pm::log(t[i].v) * u);
      return t[i - 1].v * (1 - u) + t[i].v * u;
    }
  }
  return t[a.n - 1].v;
}

// --- Per-key physical tables (concert grand, rough literature values) ----

// Inharmonicity coefficient B.
const Pt kB[] = {{21, 4.0e-4}, {33, 2.0e-4}, {45, 1.6e-4}, {57, 3.0e-4},
                 {69, 6.5e-4}, {81, 1.6e-3}, {93, 4.5e-3}, {108, 1.5e-2}};
// Tuning stretch in cents (Railsback-like).
const Pt kStretch[] = {{21, -22}, {33, -9}, {45, -3}, {57, 0}, {69, 0},
                       {81, 5}, {93, 13}, {108, 28}};
// Prompt decay time (s) of the unison in phase.
// (Prompt decay: the unison moving in phase, strongly coupled to the bridge.
//  The long "aftersound" comes from detuning, the horizontal polarization
//  and the internal losses, see designKey.)
const Pt kT60[] = {{21, 15}, {36, 13}, {48, 6.0}, {60, 5.0}, {72, 5.0},
                   {84, 5.5}, {96, 3.5}, {108, 1.8}};
// Relative hammer strike position along the string.
const Pt kBeta[] = {{21, 0.120}, {60, 0.122}, {84, 0.10}, {96, 0.08},
                    {108, 0.06}};
// Voicing (dB per key, A0..C8): evens out the loudness from key to key, as a
// piano technician does by needling or hardening hammers. Measured on the
// model at velocity 100 (A-weighted, first 0.8 s) against a smooth target
// that is level up to F#6 and falls 6 dB towards C8. Re-measure with
// tools/analysis when the board or string model changes.
const float kVoiceDb[88] = {
    2.1f, 2.3f, 1.3f, 1.3f, 2.3f, 3.1f, 2.6f, 2.3f,
    2.2f, 2.7f, -0.8f, 0.2f, 1.5f, 0.7f, 1.1f, 3.0f,
    0.6f, 0.9f, 1.5f, 3.7f, 3.5f, 3.8f, 2.0f, 3.9f,
    4.3f, 0.9f, 1.5f, 9.5f, 3.4f, 3.0f, 3.9f, 4.2f,
    2.9f, 4.8f, 5.5f, 6.2f, 3.4f, 0.8f, 1.5f, 4.5f,
    4.6f, 6.1f, 4.2f, 2.8f, 1.0f, 5.0f, 6.4f, 3.7f,
    -0.1f, -1.4f, 0.0f, -0.7f, -3.0f, -5.5f, -4.8f, -4.9f,
    -3.4f, 3.7f, 4.4f, 1.8f, -1.3f, 13.9f, 3.6f, 6.8f,
    10.1f, 9.8f, 6.6f, 4.5f, 4.4f, 5.2f, 3.0f, 7.1f,
    7.3f, 9.3f, 5.9f, 4.7f, 3.6f, 1.4f, 4.1f, 5.7f,
    12.6f, 5.5f, 3.6f, 12.6f, 10.8f, 14.4f, 19.5f, 12.8f,
};

// Hammer mass (g), felt exponent, contact time at 2 m/s (ms).
const Pt kHMass[] = {{21, 11.0}, {48, 9.5}, {60, 8.7}, {84, 6.8}, {108, 4.5}};
const Pt kHExp[] = {{21, 2.4}, {60, 3.0}, {84, 3.3}, {108, 3.5}};
const Pt kHContact[] = {{21, 3.0}, {48, 2.4}, {60, 2.0}, {72, 2.4},
                         {84, 3.2}, {96, 1.4}, {108, 0.7}};
// Longitudinal fundamental / transverse fundamental (Conklin-like values).
const Pt kLongRatio[] = {{21, 22}, {36, 18}, {48, 16}, {60, 14}, {76, 12}};
// Felt hysteresis time constant (s), simplified Stulov / Hunt-Crossley.
// Hammer shank bending resonance (Hz) seen by the head.
const Pt kShankF[] = {{21, 450}, {60, 650}, {108, 1100}};
const Pt kHAlpha[] = {{21, 6e-5}, {60, 4e-5}, {108, 2e-5}};
// Strength of the tension-modulation term (phantom partials), per key.
const Pt kNL[] = {{21, 2.0}, {36, 1.2}, {44, 0.45}, {55, 0.15}, {72, 0.05}, {108, 0.02}};
// Unison detuning scale (tuners keep the treble unisons tighter in cents).
const Pt kDetScale[] = {{21, 1.0}, {60, 1.0}, {72, 0.7}, {84, 0.35}, {108, 0.25}};
// Damped decay time (s) when the damper is on the string.
const Pt kDampT60[] = {{21, 0.55}, {48, 0.35}, {60, 0.25}, {88, 0.12}};

// --- Physical string scale (grand of about 2.1 m) ----------------------
// Plain strings: music wire diameter per key; the speaking length follows
// from the inharmonicity B (B = pi^2 E d^2 / (16 sigma L^2)).
// Wound strings (bass): speaking length and tension per key; the steel core
// follows from B and the copper winding from the mass needed for the pitch.
const Pt kPlainD[] = {{48, 1.10}, {60, 1.05}, {72, 0.98}, {84, 0.92},
                      {96, 0.85}, {108, 0.80}};             // mm
const Pt kWoundL[] = {{21, 1.55}, {33, 1.38}, {40, 1.22}, {47, 1.10}};  // m
const Pt kWoundT[] = {{21, 1550}, {33, 1400}, {47, 1100}};             // N
#include "upright_spec.inc"

constexpr double E_STEEL = 2.0e11, RHO_STEEL = 7850.0, RHO_CU = 8960.0;
constexpr double ETA_AIR = 1.8e-5, RHO_AIR = 1.2;

struct PhysString {
  double L, d, D, T, mu, Z;
  bool wound;
};

PhysString physString(const Spec& sp, double midi, double f, double B) {
  PhysString p;
  p.wound = midi <= sp.woundTop;
  if (!p.wound) {
    p.d = interp(sp.plainD, midi, false) * 1e-3;
    p.D = p.d;
    p.L = pm::pow(3.14159265358979 * 3.14159265358979 * E_STEEL * p.d * p.d /
                      (64.0 * RHO_STEEL * f * f * B), 0.25);
    p.mu = RHO_STEEL * 3.14159265358979 * p.d * p.d / 4.0;
    p.T = p.mu * (2.0 * p.L * f) * (2.0 * p.L * f);
  } else {
    p.L = interp(sp.woundL, midi, false);
    p.T = interp(sp.woundT, midi, false);
    p.mu = p.T / ((2.0 * p.L * f) * (2.0 * p.L * f));
    p.d = pm::pow(64.0 * p.T * p.L * p.L * B / (31.00627668 * E_STEEL), 0.25);
    double muCore = RHO_STEEL * 3.14159265358979 * p.d * p.d / 4.0;
    double muWrap = p.mu > muCore ? p.mu - muCore : 0.0;
    p.D = pm::sqrt(p.d * p.d + 4.0 * muWrap / (3.14159265358979 * RHO_CU * 0.8));
  }
  p.Z = pm::sqrt(p.T * p.mu);
  return p;
}

// Internal damping rate (1/s, amplitude) of a transverse partial at f:
// air drag on the cylinder (viscous + boundary layer), internal friction of
// the wire (higher in wound strings, where the winding rubs on the core) and
// a viscoelastic term growing with frequency squared (Chaigne & Askenfelt's
// b3). Fitted to the decay of the 1-8 kHz bands of real grand piano notes,
// where the upper partials keep ringing for seconds.
#if !defined(PIANO_FREESTANDING) && !defined(PIANO_NO_ENV)
static double tune(const char* n, double d) { const char* v = getenv(n); return v ? atof(v) : d; }
#else
static double tune(const char*, double d) { return d; }
#endif
#define STR_QW tune("QW", 1e4)
#define STR_QP tune("QP", 2e4)
#define STR_B3W tune("B3W", 1e-9)
#define STR_B3P tune("B3P", 7e-10)
double sigmaString(const PhysString& p, double f, double, double) {
  const double PI = 3.14159265358979;
  double R = 2.0 * PI * ETA_AIR + PI * p.D * pm::sqrt(PI * ETA_AIR * RHO_AIR * f);
  double sAir = R / (2.0 * p.mu);
  double Qint = p.wound ? STR_QW : STR_QP;
  double sInt = PI * f / Qint;
  double w = 2.0 * PI * f;
  double sVe = (p.wound ? STR_B3W : STR_B3P) * w * w;
  return sAir + sInt + sVe;
}

inline int numStrings(const Spec& sp, int midi) {
  if (midi <= sp.singleTop) return 1;
  if (midi <= sp.doubleTop) return 2;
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

// RBJ shelving filters (q = 0.707: plain shelf; higher q: bump and dip)
void designShelf(Biquad& b, double f, double gainDb, bool high, double fs,
                 double q = 0.70710678) {
  double A = pm::pow(10.0, gainDb / 40.0);
  double w = TWO_PI * f / fs, cw = pm::cos(w), sw = pm::sin(w);
  double alpha = sw / (2.0 * q);
  double sA = 2.0 * pm::sqrt(A) * alpha;
  double b0, b1, b2, a0, a1, a2;
  if (high) {
    b0 = A * ((A + 1) + (A - 1) * cw + sA);
    b1 = -2 * A * ((A - 1) + (A + 1) * cw);
    b2 = A * ((A + 1) + (A - 1) * cw - sA);
    a0 = (A + 1) - (A - 1) * cw + sA;
    a1 = 2 * ((A - 1) - (A + 1) * cw);
    a2 = (A + 1) - (A - 1) * cw - sA;
  } else {
    b0 = A * ((A + 1) - (A - 1) * cw + sA);
    b1 = 2 * A * ((A - 1) - (A + 1) * cw);
    b2 = A * ((A + 1) - (A - 1) * cw - sA);
    a0 = (A + 1) + (A - 1) * cw + sA;
    a1 = -2 * ((A - 1) + (A + 1) * cw);
    a2 = (A + 1) + (A - 1) * cw - sA;
  }
  // keep the state: the shelves are re-designed while playing
  b.b0 = (float)(b0 / a0);
  b.b1 = (float)(b1 / a0);
  b.b2 = (float)(b2 / a0);
  b.a1 = (float)(a1 / a0);
  b.a2 = (float)(a2 / a0);
}

// Peaking filter matched to the analog bell (Vicanek, "Matched second order
// digital filters", 2016): unlike the bilinear (RBJ) design it keeps its
// shape near Nyquist, so a treble bell at 12 kHz is not squeezed.
// Same analog prototype as RBJ: (s^2 + s A/Q + 1) / (s^2 + s/(A Q) + 1).
void designPeak(Biquad& b, double f, double gainDb, double q, double fs) {
  if (f > 0.49 * fs) f = 0.49 * fs;
  double A = pm::pow(10.0, gainDb / 40.0), G = A * A;
  double w0 = TWO_PI * f / fs, qp = 1.0 / (2.0 * q * A);
  double a1, a2 = pm::exp(-2.0 * qp * w0);
  if (qp <= 1.0) {
    a1 = -2.0 * pm::exp(-qp * w0) * pm::cos(pm::sqrt(1.0 - qp * qp) * w0);
  } else {
    double x = pm::sqrt(qp * qp - 1.0) * w0;
    a1 = -2.0 * pm::exp(-qp * w0) * 0.5 * (pm::exp(x) + pm::exp(-x));
  }
  double A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2 = -4 * a2;
  double s2 = pm::sin(w0 / 2);
  double p1 = s2 * s2, p0 = 1 - p1, p2 = 4 * p0 * p1;
  double R1 = (A0 * p0 + A1 * p1 + A2 * p2) * G * G;
  double R2 = (-A0 + A1 + 4 * (p0 - p1) * A2) * G * G;
  double B0 = A0, B2 = (R1 - R2 * p1 - B0) / (4 * p1 * p1), B1 = R2 + B0 + 4 * (p1 - p0) * B2;
  double sB1 = B1 > 0 ? pm::sqrt(B1) : 0.0;
  double W = 0.5 * (pm::sqrt(B0) + sB1);
  double d = W * W + B2;
  double b0 = 0.5 * (W + (d > 0 ? pm::sqrt(d) : 0.0));
  b.b0 = (float)b0;
  b.b1 = (float)(0.5 * (pm::sqrt(B0) - sB1));
  b.b2 = (float)(-B2 / (4 * b0));
  b.a1 = (float)a1;
  b.a2 = (float)a2;
}

inline float noise(unsigned& s) {
  s = s * 1664525u + 1013904223u;
  return (float)((int)(s >> 9) - (1 << 22)) * (1.0f / (1 << 22));
}

}  // namespace

EqSettings eqFromParams(const float* p) {
  EqSettings s;
  const bool on = p[P_EQON] > 0.5f;
  s.gain[0] = on ? p[P_BASS] : 0.f;
  s.gain[1] = on ? p[P_LMGAIN] : 0.f;
  s.gain[2] = on ? p[P_HMGAIN] : 0.f;
  s.gain[3] = on ? p[P_BRIGHT] : 0.f;
  s.freq[0] = p[P_BASSFREQ];
  s.freq[1] = p[P_LMFREQ];
  s.freq[2] = p[P_HMFREQ];
  s.freq[3] = p[P_BRIGHTFREQ];
  s.q[0] = p[P_BASSQ];
  s.q[1] = p[P_LMQ];
  s.q[2] = p[P_HMQ];
  s.q[3] = p[P_BRIGHTQ];
  s.bell[0] = p[P_BASSBELL] > 0.5f;
  s.bell[1] = s.bell[2] = true;
  s.bell[3] = p[P_TREBLEBELL] > 0.5f;
  for (int i = 0; i < 4; ++i) {
    if (s.q[i] < 0.1f) s.q[i] = 0.1f;
    if (s.freq[i] < 10.f) s.freq[i] = 10.f;
  }
  return s;
}

void eqDesign(const EqSettings& s, double fs, Biquad out[4]) {
  for (int i = 0; i < 4; ++i) {
    double f = s.freq[i] > 0.45 * fs ? 0.45 * fs : s.freq[i];
    if (s.bell[i])
      designPeak(out[i], s.freq[i], s.gain[i], s.q[i], fs);
    else
      designShelf(out[i], f, s.gain[i], i == 3, fs, s.q[i]);
  }
}

float biquadDb(const Biquad& b, double f, double fs) {
  double w = TWO_PI * f / fs, c1 = pm::cos(w), s1 = pm::sin(w), c2 = pm::cos(2 * w), s2 = pm::sin(2 * w);
  double nr = b.b0 + b.b1 * c1 + b.b2 * c2, ni = -(b.b1 * s1 + b.b2 * s2);
  double dr = 1.0 + b.a1 * c1 + b.a2 * c2, di = -(b.a1 * s1 + b.a2 * s2);
  double m = (nr * nr + ni * ni) / (dr * dr + di * di + 1e-30);
  return (float)(4.3429448190 * pm::log(m + 1e-30));
}

// ---------------------------------------------------------------------------

void Piano::init(double sampleRate, const float* p, Model mdl) {
  model = mdl;
  const Spec& S = spec(model);
  fs = sampleRate;
  params[P_VOLUME] = 1.0f;
  params[P_SOUNDBOARD] = 1.0f;
  params[P_SYMPATHETIC] = 1.0f;
  params[P_HARDNESS] = 1.0f;
  params[P_VELCURVE] = 1.6f;
  params[P_DECAY] = 1.0f;
  params[P_DETUNE] = 1.0f;
  params[P_WIDTH] = 0.7f;
  params[P_ROOM] = 0.3f;
  params[P_HAMMERNOISE] = 1.0f;
  params[P_STRINGNL] = 1.0f;
  params[P_PEDALNOISE] = 0.5f;
  params[P_ROOMTYPE] = 1.0f;
  params[P_ROOMDECAY] = 1.0f;
  params[P_BRIGHT] = 0.0f;
  params[P_BASS] = 0.0f;
  params[P_LID] = 1.0f;
  params[P_TUNING] = 440.0f;
  params[P_STRETCH] = 1.0f;
  params[P_MICDIST] = 0.7f;
  params[P_BASSFREQ] = 120.0f;
  params[P_LMGAIN] = 0.0f;
  params[P_LMFREQ] = 400.0f;
  params[P_LMQ] = 0.8f;
  params[P_HMGAIN] = 0.0f;
  params[P_HMFREQ] = 2500.0f;
  params[P_HMQ] = 0.8f;
  params[P_BRIGHTFREQ] = 3000.0f;
  params[P_BASSQ] = 0.71f;
  params[P_BRIGHTQ] = 0.71f;
  params[P_EQON] = 1.0f;
  params[P_BASSBELL] = 0.0f;
  params[P_TREBLEBELL] = 0.0f;
  params[P_FELT] = 0.0f;
  params[P_WALL] = 0.3f;
  params[P_CASE] = 1.0f;
  if (model == UPRIGHT) {
    params[P_WIDTH] = 0.5f;
    params[P_ROOM] = 0.2f;
  }
  if (p)
    for (int i = 0; i < P_NUM; ++i) params[i] = p[i];
  pedalDown = false;
  softDown = false;
  for (int i = 0; i < MAX_BLOCK; ++i) globalPrev[i] = globalCur[i] = 0.f;

  designPlate();
  for (int k = 0; k < NUM_KEYS; ++k) {
    keys[k].midi = FIRST_MIDI + k;
    designKey(k);
  }
  allocateBuffers();

  // Body / soundboard
  // Radiation: a soundboard radiates low frequencies poorly (dipole-like
  // below ~150 Hz), which is why the bass fundamentals of a real piano are
  // weaker than their upper partials.
  designHighpass(hpL, tune("HPF", S.boardHp), 0.6, fs);
  designHighpass(hpR, tune("HPF", S.boardHp), 0.6, fs);
  designHighpass(hpSB, tune("HPF", S.boardHp), 0.6, fs);
  for (int z = 0; z < ZONES; ++z) {
    designHighpass(hpZone[z], tune("HPZ", S.zoneHp), 0.6, fs);
    for (int t = 0; t < MAX_BLOCK; ++t) zoneF[z][t] = 0.f;
  }
  designCase();
  // Action wood: keybed, key stick, action rail and hammer shank, excited
  // by the key hitting the keybed and the hammer flying off the jack.
  {
    for (int i = 0; i < 4; ++i) {
      designBandpass(act[i], S.actF[i], S.actQ[i], fs);
      actG[i] = (float)S.actG[i];
    }
  }

  // Case / rim: short diffuse network
  for (int i = 0; i < FDN_N; ++i) {
    int len = (int)(S.caseMs[i] * 0.001 * fs);
    if (len >= FDN_MAX) len = FDN_MAX - 1;
    if (len < 8) len = 8;
    fdnLen[i] = len;
    fdnIdx[i] = 0;
    for (int j = 0; j < FDN_MAX; ++j) fdnBuf[i][j] = 0.f;
    fdnLpS[i] = 0.f;
    double T60 = tune("CT60", S.caseT60);
    fdnG[i] = (float)pm::exp(-LN1000 * len / (fs * T60));
    fdnLpA[i] = (float)pm::exp(-TWO_PI * 2500.0 / fs);
  }

  // Dense soundboard. Above a few hundred modes a real soundboard's modes
  // overlap (modal overlap > 1) and it acts as a dense, irregular filter
  // with a short, frequency dependent ring. A 16-line Hadamard network with
  // per-line absorption models this; it carries everything the plate modes
  // do not, so the strings are heard through wood rather than directly.
  {
    // irregular lengths (no simple ratios between them, so no frequency is
    // favoured by several lines at once)
    const double bMs[BHF_N] = {0.613, 0.857, 1.031, 1.327, 1.493, 1.759, 2.017, 2.287,
                               2.531, 2.843, 3.109, 3.391, 3.677, 3.967, 4.351, 4.799};
    const double fa = 1000.0, fb = 6000.0;
    const double Ta = tune("BT1", S.denseT1k), Tb = tune("BT6", S.denseT6k);
    for (int i = 0; i < BHF_N; ++i) {
      int len = (int)(bMs[i] * 0.001 * fs);
      if (len >= BHF_MAX) len = BHF_MAX - 1;
      if (len < 4) len = 4;
      bhfLen[i] = len;
      bhfIdx[i] = 0;
      for (int j = 0; j < BHF_MAX; ++j) bhfBuf[i][j] = 0.f;
      bhfS[i] = 0.f;
      double ga = pm::exp(-LN1000 * len / (fs * Ta));
      double gb = pm::exp(-LN1000 * len / (fs * Tb));
      double wa = TWO_PI * fa / fs, wb = TWO_PI * fb / fs;
      if (wb > 3.0) wb = 3.0;
      auto mag = [&](double q, double w) {
        return 1.0 / pm::sqrt(1 - 2 * q * pm::cos(w) + q * q);
      };
      double lo = 0.0, hi = 0.99;
      for (int it = 0; it < 50; ++it) {
        double q = 0.5 * (lo + hi);
        if (mag(q, wb) / mag(q, wa) > gb / ga) lo = q; else hi = q;
      }
      double q = 0.5 * (lo + hi);
      bhfP[i] = (float)q;
      bhfB0[i] = (float)(ga / mag(q, wa));
    }
    for (int c = 0; c < 2; ++c) {
      designHighpass(bhfHpA[c], tune("BXO", S.denseHz), 0.7, fs);
      designHighpass(bhfHpB[c], tune("BXO", S.denseHz), 0.7, fs);
    }
    bhfGain = (float)tune("BG", S.denseGain);
    directGain = (float)tune("DG", 0.1);
  }

  // Early reflections: the lid, the floor and the nearest walls send the
  // board's sound to each microphone along a few longer paths.
  {
    for (int j = 0; j < 4; ++j) {
      erTapL[j] = (int)(S.erMsL[j] * 0.001 * fs);
      erTapR[j] = (int)(S.erMsR[j] * 0.001 * fs);
      if (erTapL[j] >= ER_MAX) erTapL[j] = ER_MAX - 1;
      if (erTapR[j] >= ER_MAX) erTapR[j] = ER_MAX - 1;
      erGL[j] = (float)S.erGainL[j];
      erGR[j] = (float)S.erGainR[j];
    }
    for (int j = 0; j < ER_MAX; ++j) erBufL[j] = erBufR[j] = 0.f;
    erIdx = 0;
    erMix = (float)tune("ER", S.erMix);
    wallHpL = wallHpR = wallLpL = wallLpR = 0.f;
  }

  // Room: input diffusion (4 allpasses) into a 16-line FDN with a
  // Hadamard feedback matrix (every line feeds every other equally, so no
  // single delay line can ring as a comb filter) and slowly modulated delays.
  const double diffMs[4] = {4.71, 3.63, 2.53, 1.73};
  for (int i = 0; i < 4; ++i) {
    diffLen[i] = (int)(diffMs[i] * 0.001 * fs);
    if (diffLen[i] >= 4096) diffLen[i] = 4095;
    diffIdx[i] = 0;
    for (int j = 0; j < 4096; ++j) diffBuf[i][j] = 0.f;
  }
  for (int i = 0; i < ROOM_N; ++i) {
    roomIdx[i] = 0;
    for (int j = 0; j < ROOM_MAX; ++j) roomBuf[i][j] = 0.f;
    roomLpS[i] = 0.f;
    double lfo = TWO_PI * (0.05 + 0.017 * i) / fs;
    roomModCw[i] = (float)pm::cos(lfo);
    roomModSw[i] = (float)pm::sin(lfo);
    roomModC[i] = (float)pm::cos(1.7 * i);
    roomModS[i] = (float)pm::sin(1.7 * i);
  }
  for (int j = 0; j < PRE_MAX; ++j) preBuf[j] = 0.f;
  preIdx = 0;
  // very slow and shallow: just enough to keep single room modes from
  // ringing, far too little to be heard as pitch movement (< 0.2 cent)
  roomModDepth = (float)(0.00005 * fs);
  designRoom();
  for (int c = 0; c < 2; ++c) {
    toneLid[c].z1 = toneLid[c].z2 = 0.f;
    voiceBody[c].z1 = voiceBody[c].z2 = voiceAir[c].z1 = voiceAir[c].z2 = 0.f;
    micAir[c].z1 = micAir[c].z2 = 0.f;
  }
  for (int i = 0; i < 4; ++i) eqL[i].z1 = eqL[i].z2 = eqR[i].z1 = eqR[i].z2 = 0.f;
  eqCur = eqFromParams(params);
  eqDesign(eqCur, fs, eqL);
  for (int i = 0; i < 4; ++i) {
    eqR[i] = eqL[i];
  }
  eqMoving = false;
  designTone();
  designHighpass(roomHp, 50.0, 0.7, fs);

  // Action noises: key bed thump, hammer/shank knock, felt click, damper
  designBandpass(knockLow, 95.0, 2.5, fs);
  designBandpass(knockMid, 420.0, 2.0, fs);
  designBandpass(knockClick, 1400.0, 0.8, fs);  // hammer felt leaving the jack
  designLowpass(releaseBp, 380.0, 0.7, fs);      // damper felt settling
  pendingKnock = pendingKnockTreble = pendingRelease = pendingPedal = 0.f;
  // sustain pedal: trapwork thump and the damper rail lifting or landing
  pedalAmp = pedalNoiseEnv = 0.f;
  pedalLen = (int)(0.012 * fs);
  pedalPos = pedalLen;
  designLowpass(pedalFelt, 520.0, 0.6, fs);
  knockAmp = knockTreble = 0.f;
  knockLen = (int)(0.003 * fs);   // key hitting the keybed cloth
  knockPos = knockLen;
  relLen = (int)(0.006 * fs);     // key returning onto the back rail felt
  relPos = relLen;
  relAmp = 0.f;
  knockNoiseEnv = releaseNoiseEnv = 0.f;
  noiseSeed = 12345u;

  sideHp = longHp = longHp2 = 0.f;
  longHpC = (float)(1.0 - pm::exp(-TWO_PI * 150.0 / fs));
  sideHpC = (float)(1.0 - pm::exp(-TWO_PI * 600.0 / fs));
  dcxL = dcyL = dcxR = dcyR = 0.f;
  outGain = (float)tune("OG", S.outGain);
  actMixG = (float)tune("AM", S.actMix);
  caseMixG = (float)tune("CM", S.caseMix);
  knockToBhfG = (float)tune("KB", S.knockToDense);
  symCoef = 1.0f / 40000.0f;
}

// Above about 1.1 kHz half a wavelength fits between two ribs: the waves are
// caught in the channels between the ribs and the modal density falls (Ege,
// Boutillon and Rebillat 2013). Keeps every mode below ribF and gradually
// fewer above, down to about half around 2.5 kHz.
static void thinAboveRibs(double* cf, int* cm, int* cn, int& nc, double scale, double ribF) {
  double acc = 0.0;
  int out = 0;
  for (int i = 0; i < nc; ++i) {
    double f = scale * cf[i];
    acc += f <= ribF ? 1.0 : pm::pow(ribF / f, 0.75);
    if (acc >= 1.0) {
      acc -= 1.0;
      cf[out] = cf[i]; cm[out] = cm[i]; cn[out] = cn[i];
      ++out;
    }
  }
  nc = out;
}

// Soundboard as a simply supported, orthotropic ribbed spruce plate.
// Bending stiffness along the grain (Dx) is higher than across it (Dy), the
// ribs raise Dy; crown and boundary stiffen the lowest modes (fc). Modes are
// sorted by frequency and the lowest SB_MODES kept. Loss factor ~2-3 %.
void Piano::designPlate() {
  const Spec& S = spec(model);
  const double a = S.plateA, b = S.plateB, Dx = 1.0, Dy = S.plateDy;
  const double H = 0.6 * pm::sqrt(Dx * Dy);
  static double cf[PLATE_CAND];
  static int cm[PLATE_CAND], cn[PLATE_CAND];
  int nc = 0;
  for (int m = 1; m <= 40 && nc < PLATE_CAND; ++m)
    for (int n = 1; n <= 40 && nc < PLATE_CAND; ++n) {
      double xm = m / a, yn = n / b;
      double w = pm::sqrt(Dx * xm * xm * xm * xm + 2 * H * xm * xm * yn * yn +
                          Dy * yn * yn * yn * yn);
      cf[nc] = w; cm[nc] = m; cn[nc] = n; ++nc;
    }
  // sort candidates by frequency (simple insertion sort, init time only)
  for (int i = 1; i < nc; ++i) {
    double f = cf[i]; int m = cm[i], n = cn[i], j = i - 1;
    while (j >= 0 && cf[j] > f) { cf[j + 1] = cf[j]; cm[j + 1] = cm[j]; cn[j + 1] = cn[j]; --j; }
    cf[j + 1] = f; cm[j + 1] = m; cn[j + 1] = n;
  }
  const double fc = S.plateFc;            // crown / rim stiffening
  if (S.ribF > 0) thinAboveRibs(cf, cm, cn, nc, S.plateScale, S.ribF);
  const double scale = S.plateScale > 0 ? S.plateScale : 2900.0 / cf[SB_MODES - 1];
  const double PI = 3.14159265358979;
  for (int i = 0; i < SB_MODES; ++i) {
    double fp = scale * cf[i];
    double f = pm::sqrt(fc * fc + fp * fp);
    if (f > 0.45 * fs) f = 0.45 * fs;
    // the large low modes also lose energy to the air and into the case
    double eta = (S.eta0 + S.eta1 * f) * tune("ETA", 1.3) +
                 tune("ETL", S.etaLow) / (1.0 + f * f / (180.0 * 180.0));
    plateF[i] = f;
    plateQ[i] = 1.0 / eta;
    plateM[i] = cm[i];
    plateN[i] = cn[i];
    designBandpass(modes[i], f, plateQ[i], fs);
    double w = TWO_PI * f / fs;
    modeCw[i] = (float)pm::cos(w);
    modeInvSw[i] = (float)(1.0 / pm::sin(w));
    modePrev[i] = 0.f;
    for (int z = 0; z < ZONES; ++z) {
      double mid = 21.0 + 87.0 * (z + 0.5) / ZONES, x, y;
      bridgePoint(mid, x, y);
      modePhi[z][i] = (float)(pm::sin(cm[i] * PI * x) * pm::sin(cn[i] * PI * y));
    }
  }
  modalNorm = (float)tune("PG", S.modalGain);
  solveRadiation();
  designListener();
}

double listenMetres(double v) {
  if (!(v > 0.0)) v = 0.0;
  if (v > 1.0) v = 1.0;
  return 0.35 * pm::pow(4.0 / 0.35, v);
}

// What a listener hears of each soundboard mode. The board is divided into
// small patches; each one sends a spherical wave to both ears, directly and
// by way of the lid and the floor (the listener's mirror image in them). The
// sum (Rayleigh integral) gives each mode's strength and phase at each ear.
// Long waves come out nearly equal at both ears, short ones do not.
void Piano::solveRadiation() {
  const Spec& S = spec(model);
  const double PI = 3.14159265358979, a = S.plateA, b = S.plateB;
  const int NX = 26, NY = 18, PATHS = 3;
  static double c[SB_MODES], P[SB_MODES], phi2[SB_MODES];
  for (int i = 0; i < SB_MODES; ++i) {
    double e = 0;
    for (int z = 0; z < ZONES; ++z) e += modePhi[z][i] * modePhi[z][i];
    phi2[i] = e / ZONES;
  }
  for (int d = 0; d < DIST_N; ++d) {
    const double dist = listenMetres((double)d / (DIST_N - 1));
    // the pair of ears (or microphones), a little wider apart than a head
    const double half = 0.5 * tune("EAR", 0.5);
    struct Ear { double x[PATHS], y[PATHS], z[PATHS]; } ear[2];
    for (int e = 0; e < 2; ++e) {
      double side = e ? half : -half, x, y, z;
      Ear& E = ear[e];
      if (model == UPRIGHT) {
        // In front of a standing board: x to the right, y up from the lower
        // edge (0.2 m above the floor), z out into the room.
        double up = dist < 1.0 ? 0.5 * dist : 0.5;
        // a little off centre: exactly in the middle every other mode would be
        // in perfect antiphase between the ears
        x = 0.5 * a + (dist < 1.4 ? 0.25 * dist : 0.35) + side;
        y = 0.5 * b + up;
        z = pm::sqrt(dist * dist - up * up);
        E.x[1] = x; E.y[1] = -0.4 - y; E.z[1] = z;                // floor
        E.x[2] = x; E.y[2] = y; E.z[2] = -(z + 2.0 * 0.25);       // back, off the wall
      } else {
        // Beside the open lid, towards the keyboard: z up from the board.
        double up = 0.95 * dist < 0.5 ? 0.95 * dist : 0.5;
        double out = pm::sqrt(dist * dist - up * up) * 0.70710678;
        x = 0.5 * a - out - side * 0.70710678;
        y = 0.5 * b + out - side * 0.70710678;
        z = up;
        // lid, hinged at the bass side and open about 37 degrees
        double nx = 0.6018, nz = 0.7986;
        double h = (x - (a + 0.05)) * nx + (z - 0.2) * nz;
        E.x[1] = x - 2 * h * nx; E.y[1] = y; E.z[1] = z - 2 * h * nz;
        E.x[2] = x; E.y[2] = y; E.z[2] = -(1.4 + z);              // underside, off the floor
      }
      E.x[0] = x; E.y[0] = y; E.z[0] = z;
    }
    for (int i = 0; i < SB_MODES; ++i) {
      const double f = plateF[i], k = TWO_PI * f / 343.0;
      double g[PATHS];
      g[0] = 1.0;
      if (model == UPRIGHT) {
        g[1] = 0.7;
        g[2] = -0.35;   // the back moves the other way
      } else {
        g[1] = 0.85 * f / (f + 200.0);   // a lid is too small for the longest waves
        g[2] = -0.35;
      }
      for (int e = 0; e < 2; ++e) {
        double re = 0, im = 0;
        for (int ix = 0; ix < NX; ++ix) {
          double u = (ix + 0.5) / NX, sx = pm::sin(plateM[i] * PI * u);
          for (int iy = 0; iy < NY; ++iy) {
            double v = (iy + 0.5) / NY, s = sx * pm::sin(plateN[i] * PI * v);
            for (int q = 0; q < PATHS; ++q) {
              double dx = ear[e].x[q] - u * a, dy = ear[e].y[q] - v * b, dz = ear[e].z[q];
              double r = pm::sqrt(dx * dx + dy * dy + dz * dz);
              double w = g[q] * s / r, th = k * (r - dist);
              re += w * pm::cos(th);
              im += w * pm::sin(th);
            }
          }
        }
        radTab[d][2 * e][i] = (float)(re / (NX * NY));
        radTab[d][2 * e + 1][i] = (float)(im / (NX * NY));
      }
    }
    // The long waves also reach both ears off every wall, so there the
    // difference between them is smaller still.
    for (int i = 0; i < SB_MODES; ++i) {
      double f2 = plateF[i] * plateF[i], s = f2 / (f2 + 220.0 * 220.0);
      for (int q = 0; q < 2; ++q) {
        double m = 0.5 * (radTab[d][q][i] + radTab[d][q + 2][i]);
        double df = 0.5 * s * (radTab[d][q][i] - radTab[d][q + 2][i]);
        radTab[d][q][i] = (float)(m + df);
        radTab[d][q + 2][i] = (float)(m - df);
      }
    }
    // A point can sit exactly on a node of a mode, but a listener never hears
    // a note in one ear only: the room and the head fill in. Keep the two
    // ears within about 4 dB of each other for every mode.
    for (int i = 0; i < SB_MODES; ++i) {
      double m[2];
      for (int e = 0; e < 2; ++e)
        m[e] = pm::sqrt((double)radTab[d][2 * e][i] * radTab[d][2 * e][i] +
                        (double)radTab[d][2 * e + 1][i] * radTab[d][2 * e + 1][i]) + 1e-9;
      const int lo = m[0] < m[1] ? 0 : 1;
      if (m[lo] < 0.62 * m[1 - lo]) {
        const float g = (float)(0.62 * m[1 - lo] / m[lo]);
        radTab[d][2 * lo][i] *= g;
        radTab[d][2 * lo + 1][i] *= g;
      }
    }
    // Equalize: scale the modes so the average power response (over a third
    // of an octave, the bridge zones and both ears) follows a smooth curve.
    // The board then colours the string sound irregularly, mode by mode, and
    // adds its ring; the overall balance is set by the curve alone, which is
    // fitted to pianos recorded out in the room.
    auto pow4 = [&](int j) {
      double s = 0;
      for (int q = 0; q < 4; ++q) s += (double)radTab[d][q][j] * radTab[d][q][j];
      return 0.5 * s;
    };
    for (int i = 0; i < SB_MODES; ++i) {
      c[i] = 1.0;
      P[i] = pow4(i) * phi2[i];
    }
    static double w2[SB_MODES], acc[SB_MODES];
    for (int i = 0; i < SB_MODES; ++i) w2[i] = P[i];
    for (int it = 0; it < 4; ++it) {
      for (int i = 0; i < SB_MODES; ++i) {
        acc[i] = 0;
        for (int sIdx = -2; sIdx <= 2; ++sIdx) {
          double f = plateF[i] * (1.0 + sIdx * 0.058);
          for (int j = 0; j < SB_MODES; ++j) {
            double r = f / plateF[j] - plateF[j] / f;
            acc[i] += c[j] * c[j] * w2[j] / (1.0 + plateQ[j] * plateQ[j] * r * r);
          }
        }
        acc[i] /= 5.0;
      }
      for (int i = 0; i < SB_MODES; ++i) c[i] /= pm::sqrt(acc[i] + 1e-14);
    }
    // isolated modes must not be blown up into whistles: limit the
    // correction relative to the typical one
    for (int i = 0; i < SB_MODES; ++i) P[i] = c[i];
    for (int i = 1; i < SB_MODES; ++i) {
      double v = P[i]; int j = i - 1;
      while (j >= 0 && P[j] > v) { P[j + 1] = P[j]; --j; }
      P[j + 1] = v;
    }
    const double cap = tune("CCAP", 2.0) * P[SB_MODES / 2];
    for (int i = 0; i < SB_MODES; ++i) {
      double g = c[i] > cap ? cap : c[i], f = plateF[i];
      // body: the board moves most air in its large low modes
      double lo = 1.0 / (1.0 + pm::pow(f / tune("BDF", S.bodyHz), 2.0));
      g *= pm::pow(10.0, tune("BDG", S.bodyLift) * lo / 20.0);
      for (int q = 0; q < 4; ++q) radTab[d][q][i] = (float)(radTab[d][q][i] * g);
    }
  }
}

// Blends the solved distances for the current one. The width control widens
// or narrows the difference between the ears.
void Piano::designListener() {
  double v = params[P_MICDIST];
  if (!(v > 0.0)) v = 0.0;
  if (v > 1.0) v = 1.0;
  double p = v * (DIST_N - 1);
  int d = (int)p;
  if (d > DIST_N - 2) d = DIST_N - 2;
  const float t = (float)(p - d);
  const float w = 0.7f * params[P_WIDTH] / (model == UPRIGHT ? 0.5f : 0.7f);
  for (int i = 0; i < SB_MODES; ++i) {
    float x[4];
    for (int q = 0; q < 4; ++q) x[q] = radTab[d][q][i] + t * (radTab[d + 1][q][i] - radTab[d][q][i]);
    float mA = 0.5f * (x[0] + x[2]), sA = 0.5f * w * (x[0] - x[2]);
    float mB = 0.5f * (x[1] + x[3]), sB = 0.5f * w * (x[1] - x[3]);
    modeAL[i] = mA + sA; modeAR[i] = mA - sA;
    modeBL[i] = mB + sB; modeBR[i] = mB - sB;
  }
}

// The case: every panel is a wooden plate with its own bending modes,
//   f = (pi/2) c h / sqrt(12) ((m/a)^2 + (n/b)^2),
// set in motion by the board pushing on its frame and by the action. Added
// to them is the air inside the case. Together they fill in between the
// board's own low modes, which are few and far apart.
void Piano::designCase() {
  const Spec& S = spec(model);
  const double PI = 3.14159265358979;
  static double f[CASE_MODES], eta[CASE_MODES], g[CASE_MODES], pos[CASE_MODES], kn[CASE_MODES];
  int n = 0;
  for (int i = 0; i < 6; ++i) {
    f[n] = S.rimF[i]; eta[n] = 1.0 / S.rimQ[i]; g[n] = S.rimG[i] * 2.0; pos[n] = 0.0; kn[n] = 0.6;
    ++n;
  }
  for (int p = 0; p < 6; ++p) {
    const Panel& q = S.panel[p];
    int taken = 0;
    for (int s = 2; s < 14 && taken < 5; ++s)       // the five largest motions of each
      for (int nn = 1; nn < s && taken < 5; ++nn) {
        int mm = s - nn;
        double fr = 0.5 * PI * q.c * q.h / pm::sqrt(12.0) *
                    ((double)mm * mm / (q.a * q.a) + (double)nn * nn / (q.b * q.b));
        if (fr < 55.0 || fr > 1100.0) continue;
        f[n] = fr;
        eta[n] = q.eta;
        g[n] = q.gain * ((mm & 1) && (nn & 1) ? 1.0 : 0.6) / pm::sqrt((double)(mm * nn));
        if ((mm + nn) & 1) g[n] = -g[n];
        pos[n] = q.pos;
        kn[n] = q.knock;
        ++taken; ++n;
      }
    while (taken < 5) { f[n] = 100.0; eta[n] = 1.0; g[n] = 0.0; pos[n] = 0.0; kn[n] = 0.0; ++taken; ++n; }
  }
  for (int i = 0; i < CASE_MODES; ++i) {
    designBandpass(caseBq[i], f[i], 1.0 / eta[i], fs);
    // to one side of the listener, but only the short waves show it
    double s = pos[i] * f[i] / (f[i] + 500.0);
    caseL[i] = (float)(g[i] * (1.0 - s));
    caseR[i] = (float)(g[i] * (1.0 + s));
    caseKnock[i] = (float)kn[i];
  }
}

// Position of a key's string on the bridge, in plate coordinates 0..1.
// The long bridge runs from the treble corner near the keyboard towards the
// tail; the bass bridge sits further back towards the bass corner.
void Piano::bridgePoint(double midi, double& x, double& y) const {
  if (model == UPRIGHT) {
    // Seen from the front, 0,0 is the bottom left corner. The long bridge
    // climbs from the bottom left (tenor) to the top right (treble); the
    // overstrung bass strings cross it, so their bridge sits bottom right.
    if (midi > 52) {
      double u = (midi - 53.0) / 55.0;
      x = 0.22 + 0.68 * u;
      y = 0.22 + 0.62 * pm::sin(1.35 * u);
    } else {
      double u = (midi - 21.0) / 31.0;
      x = 0.78 - 0.24 * u;
      y = 0.16 + 0.07 * u;
    }
    return;
  }
  if (midi > 47) {
    double u = (midi - 48.0) / 60.0;  // 0 at the bass end of the long bridge
    x = 0.74 - 0.60 * u;
    y = 0.36 + 0.46 * pm::sin(1.4 * u);
  } else {
    double u = (midi - 21.0) / 26.0;
    x = 0.86 - 0.08 * u;
    y = 0.12 + 0.20 * u;
  }
}

void Piano::designKey(int k) {
  const Spec& S = spec(model);
  Key& key = keys[k];
  const double midi = key.midi;
  unsigned seed = 0x9E3779B9u ^ (unsigned)(key.midi * 7919);

  double fet = params[P_TUNING] * pm::pow(2.0, (midi - 69.0) / 12.0);
  double f1 = fet * pm::pow(2.0, params[P_STRETCH] * interp(S.stretch, midi, false) / 1200.0);
  // keep the highest strings below a safe fraction of Nyquist
  key.f1 = (float)f1;
  key.B = (float)interp(S.B, midi, true);
  key.n = numStrings(S, key.midi);
  key.voice = (float)pm::pow(10.0, S.voiceDb[key.midi - 21] / 20.0);
  key.loopLen = (float)(fs / f1);

  PhysString ps = physString(S, midi, f1, key.B);
  key.strL = (float)ps.L;
  key.strD = (float)ps.D;
  key.wound = ps.wound;
  double Z = ps.Z;
  double T = interp(S.t60, midi, true) * params[P_DECAY];
  // Bridge admittance needed for the prompt decay of the unison in phase.
  double Tb = 1.1 * T;
  double r = LN1000 / (2.0 * key.n * f1 * Tb);  // Z * Y
  if (r > 0.05) r = 0.05;
  double Ytarget = r / Z;
  key.Zb = (float)(1.0 / (0.6 * Ytarget));
  // Internal losses from the string physics, sampled at the partials. The
  // loss filter is fitted to these (see designString).
  double f0s = f1 / pm::sqrt(1.0 + key.B);
  double decayScale = params[P_DECAY];
  double Tint = LN1000 / sigmaString(ps, f1, f0s, key.B) * decayScale;
  LossTarget lt;
  lt.n = 0;
  for (int k = 1; k <= LossTarget::MAXP && lt.n < LossTarget::MAXP; ++k) {
    // spread the points over the partials up to about 5 kHz
    int kk = k;
    if (k > 8) kk = 8 + (k - 8) * (k - 8);
    double fk = kk * f0s * pm::sqrt(1.0 + key.B * kk * kk);
    if (fk > 5000.0 || fk > 0.45 * fs) break;
    lt.f[lt.n] = fk;
    lt.t60[lt.n] = LN1000 / sigmaString(ps, fk, f0s, key.B) * decayScale;
    lt.w[lt.n] = pm::pow((double)kk, -tune("LW", 1.0));
    ++lt.n;
  }

  // unison detuning (cents)
  // Kept small: a well tuned unison is within a fraction of a cent, and the
  // aftersound comes from the uneven strike and the bridge coupling rather
  // than from mistuning (wide detuning sounds like a chorus).
  double spread = (0.2 + 0.4 * rnd(seed)) * tune("DET", 1.0) * params[P_DETUNE] *
                  interp(S.detScale, midi, false);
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
    // All strings of a unison share one dispersion and loss design (the
    // same wire, same length), so their partials keep the same relative
    // tuning all the way up. Designing each detuned string separately gave
    // each its own small partial errors, which beat like a honky-tonk.
    // The detuning is then applied to the fractional delay alone.
    designString(key, s, f1, Tint, lt, dummy);
    {
      double D = s.loopDelay;
      double d = (1.0 - s.thC) / (1.0 + s.thC);
      d += D * (pm::pow(2.0, -det[i] / 1200.0) - 1.0);
      if (d < 0.1) d = 0.1;
      if (d > 2.5) d = 2.5;
      s.thC = (float)((1 - d) / (1 + d));
    }
    // horizontal polarization: a fraction of a cent away from the vertical
    double hdet = (0.08 + 0.25 * rnd(seed)) * (rnd(seed) < 0.5 ? -1 : 1) *
                  params[P_DETUNE];
    double D = s.loopDelay;
    double dh = (1.0 - s.thC) / (1.0 + s.thC);
    dh += D * (pm::pow(2.0, -hdet / 1200.0) - 1.0);  // relative to this string
    if (dh < 0.1) dh = 0.1;
    if (dh > 2.5) dh = 2.5;
    s.thC2 = (float)((1 - dh) / (1 + dh));
  }
  key.sumZ = (float)sumZ;

  // Bridge modes: the soundboard plate seen from this key's point on the
  // bridge. Of the lowest plate modes, the BRIDGE_MODES that move this point
  // most are used, with strength following the mode shape there. Partials
  // near a strongly coupled mode lose energy fast, as on a real piano.
  {
    double bx, by;
    bridgePoint(midi, bx, by);
    const double PI = 3.14159265358979;
    const int CAND = 48;
    double sc[CAND];
    bool used[CAND];
    for (int c = 0; c < CAND; ++c) {
      double ph = pm::sin(plateM[c] * PI * bx) * pm::sin(plateN[c] * PI * by);
      sc[c] = ph * ph;
      used[c] = false;
    }
    double y0 = 1.0 / key.Zb;
    for (int m = 0; m < BRIDGE_MODES; ++m) {
      int best = 0;
      double bv = -1;
      for (int c = 0; c < CAND; ++c)
        if (!used[c] && sc[c] > bv) { bv = sc[c]; best = c; }
      used[best] = true;
      double f = plateF[best], q = plateQ[best];
      double amp = Ytarget * tune("BMA", S.boardModes) * sc[best];
      double w = TWO_PI * f / fs, cw = pm::cos(w), sw = pm::sin(w);
      double alpha = sw / (2 * q), a0 = 1 + alpha;
      key.bmB0[m] = (float)(amp * alpha / a0);
      key.bmA1[m] = (float)(-2 * cw / a0);
      key.bmA2[m] = (float)((1 - alpha) / a0);
      key.bmZ1[m] = key.bmZ2[m] = 0.f;
      y0 += amp * alpha / a0;
    }
    double zpos = (midi - 21.0) / 87.0 * ZONES - 0.5;
    if (zpos < 0) zpos = 0;
    if (zpos > ZONES - 1.001) zpos = ZONES - 1.001;
    key.zone = (int)zpos;
    key.zoneW = (float)(zpos - key.zone);
    key.y0 = (float)y0;
    key.yH = (float)(tune("YH", S.yH) * Ytarget);
    key.chi = (float)tune("CHI", S.chi);
    // share of the blow that goes into the horizontal plane: it carries the
    // long aftersound of the middle and treble (the bass has enough of it from
    // its own slow decay, and more there is heard as beating)
    {
      double t = (midi - 52.0) / 8.0;
      if (t < 0) t = 0;
      if (t > 1) t = 1;
      key.hFrac = (float)(0.15 + t * (tune("HFR", S.hFracTreble) - 0.15));
    }
  }

  // Longitudinal string modes (harmonic, no stiffness): bass and mid only.
  key.nL = 0;
  if (midi <= 76) {
    double fL = f1 * interp(S.longRatio, midi, false);
    for (int m = 0; m < LONG_MODES; ++m) {
      double f = fL * (m + 1);
      if (f > 0.4 * fs || f > 9000.0) break;
      designBandpass(key.lres[m], f, 90.0 + 60.0 * m, fs);
      key.nL = m + 1;
    }
    key.lGain = (float)interp(S.nl, midi, true);
  }
  // Duplex scale: short, undamped string ends beyond the bridge (treble).
  key.nD = 0;
  if (S.duplex && midi >= 52) {
    const double mult[DUPLEX] = {3.03, 4.06};
    for (int m = 0; m < DUPLEX; ++m) {
      double f = f1 * mult[m] * (1.0 + 0.004 * (rnd(seed) - 0.5));
      if (f > 0.4 * fs) break;
      designBandpass(key.dres[m], f, 350.0, fs);
      key.nD = m + 1;
    }
    key.dGain = (float)tune("DUP", 0.035);
  }
  key.hAlpha = interp(S.hAlpha, midi, true);
  // A real hammer never meets the unison strings perfectly evenly. This is
  // what puts energy into the slowly decaying out-of-phase modes.
  for (int i = 0; i < MAX_UNISON; ++i) {
    key.hOff[i] = (float)((rnd(seed) - 0.5) * 2.4e-4);
    key.hKv[i] = (float)(1.0 + 0.25 * (rnd(seed) - 0.5));
  }

  // hammer: head on a flexible wooden shank; two felt layers
  key.hm = interp(S.hMass, midi, false) * 0.001;     // total effective mass
  key.mHead = 0.8 * key.hm;
  key.mShank = 0.35 * key.hm;
  key.hp = interp(S.hExp, midi, false) - 0.3;        // soft outer felt
  key.hp2 = key.hp + 1.5;                           // hard underfelt
  double Tc = interp(S.hContact, midi, true) * 0.001 * tune("TC", S.contactScale);
  double v = 2.0;
  double I = contactIntegral(key.hp);
  double xm = Tc * v / (2.0 * I);
  key.hK = 0.75 * (key.hp + 1.0) * key.mHead * v * v /
           (2.0 * pm::pow(xm, key.hp + 1.0));
  double xc = 0.4 * xm;  // compression where the underfelt takes over
  key.hK2 = key.hK * pm::pow(xc, key.hp - key.hp2);
  {
    double fsh = interp(S.shankF, midi, true);
    double mr = key.mHead * key.mShank / (key.mHead + key.mShank);
    key.kShank = TWO_PI * fsh * TWO_PI * fsh * mr;
    key.cShank = 2.0 * 0.08 * pm::sqrt(key.kShank * mr);
  }
  key.hammerOn = false;
  key.strikeCount = key.n;
  key.feltScale = 1.0f;

  key.apronS = 0.f;
  key.apronG = key.wound ? (float)tune("AG", S.apronGain) : 1.0f;
  apronC = (float)(1.0 - pm::exp(-TWO_PI * tune("AF", S.apronHz) / fs));

  // dampers: none above F6 on the grand, D#6 on the upright
  key.hasDamper = key.midi <= S.damperTop;
  double Td = interp(S.dampT60, midi, true);
  key.dampDamped = (float)pm::exp(-LN1000 * (fs / f1) / (fs * Td));

  // stereo position, pianist's perspective (bass left)
  double pos = (midi - 64.5) / 43.5;  // -1..1
  double pan = pos * params[P_WIDTH];
  double ang = (pan + 1.0) * 0.25 * 3.14159265358979;
  key.panL = (float)pm::cos(ang);
  key.panR = (float)pm::sin(ang);

  // String nonlinearity: strongest in the wound bass strings.
  key.nlGain = (float)(interp(S.nl, midi, true));
  key.nlHpX = key.nlHpY = 0.f;
}

void Piano::designString(Key& key, String& s, double f1, double Tint,
                         const LossTarget& lt, float*&) {
  const Spec& S = spec(model);
  const double w1 = TWO_PI * f1 / fs;
  const double P = fs / f1;
  const double B = key.B;
  const double f0 = f1 / pm::sqrt(1.0 + B);

  // --- loss filter ---
  // One-pole lowpass. Its gain matches the wanted decay exactly at the
  // fundamental; the pole is a weighted least-squares fit (in dB per period)
  // to the physical decay of the higher partials.
  double g1 = pm::exp(-LN1000 * P / (fs * Tint));
  auto mag = [&](double p, double w) {
    return 1.0 / pm::sqrt(1 - 2 * p * pm::cos(w) + p * p);
  };
  auto cost = [&](double p) {
    double m1 = mag(p, w1), c = 0;
    for (int i = 0; i < lt.n; ++i) {
      double w = TWO_PI * lt.f[i] / fs;
      double have = pm::log(g1 * mag(p, w) / m1);   // ln gain per period
      double want = -LN1000 * P / (fs * lt.t60[i]);
      double e = have - want;
      c += lt.w[i] * e * e;
    }
    return c;
  };
  double lp = 0.0, best = 1e300;
  for (int i = 0; i <= 400; ++i) {
    double p = 0.995 * i / 400.0;
    double c = cost(p);
    if (c < best) { best = c; lp = p; }
  }
  {  // refine
    double step = 0.995 / 400.0;
    for (int it = 0; it < 30; ++it) {
      step *= 0.5;
      double a1 = lp - step, a2 = lp + step;
      if (a1 >= 0 && cost(a1) < best) { best = cost(a1); lp = a1; }
      else if (a2 < 0.999 && cost(a2) < best) { best = cost(a2); lp = a2; }
    }
  }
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

  // Given a dispersion phase-lag function, set the bulk delay + Thiran and
  // return the tuning error in cents. The delay is chosen by weighted least
  // squares over the partials (weight 1/k), so the low partials, which carry
  // the pitch and the timbre, agree with each other: an error that leaves
  // the octave or twelfth out of tune with the fundamental sounds like a
  // chord rather than one note. The returned error is the weighted rms.
  struct Fit { int N; double d; double err; };
  auto finalize = [&](auto dispLag) {
    Fit r{0, 0.0, 1e9};
    double Dneed0 = (TWO_PI - dispLag(w1) - lossLag(w1)) / w1;
    if (Dneed0 < 3.5) return r;
    // phase error at partial k for bulk delay D (ideal fractional delay)
    auto Lk = [&](double w, double D) { return w * D + lossLag(w) + dispLag(w); };
    auto centsAt = [&](int k, double D) {
      double wk = wOfK(k);
      double e = Lk(wk, D) - TWO_PI * k;
      double h = 1e-5;
      double dL = (Lk(wk + h, D) - Lk(wk - h, D)) / (2 * h);
      return 1200.0 * pm::log((wk - e / dL) / wk) / 0.69314718055994530942;
    };
    int step = K > 40 ? 2 : 1;
    // cents are linear in D: fit by weighted least squares
    double sw = 0, swc = 0, sws = 0;
    double h = 1e-3;
    for (int k = 1; k <= (K > 1 ? K : 1); k += (k == 1 ? 1 : step)) {
      double wgt = 1.0 / k;
      double c0 = centsAt(k, Dneed0);
      double sl = (centsAt(k, Dneed0 + h) - c0) / h;
      sw += wgt * sl * sl;
      swc += wgt * sl * c0;
      sws += wgt;
    }
    double Dneed = Dneed0 - (sw > 0 ? swc / sw : 0.0);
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
    double acc = 0.0, wacc = 0.0;
    for (int k = 1; k <= (K > 1 ? K : 1); k += (k == 1 ? 1 : step)) {
      double wk = wOfK(k);
      double e = L(wk) - TWO_PI * k;
      double hh = 1e-5;
      double dL = (L(wk + hh) - L(wk - hh)) / (2 * hh);
      double cents = 1200.0 * pm::log((wk - e / dL) / wk) / 0.69314718055994530942;
      acc += cents * cents / k;
      wacc += 1.0 / k;
    }
    r.N = N; r.d = d; r.err = pm::sqrt(acc / wacc);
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
  double beta = interp(S.beta, key.midi, false) *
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
  const Spec& S = spec(model);
  double vh = S.velMin + S.velRange * pm::pow(v01, params[P_VELCURVE]);
  // upright soft pedal: the half-blow rail moves the hammers closer to the
  // strings, so every hammer arrives slower but still meets all its strings
  const bool halfBlow = softDown && model == UPRIGHT;
  if (halfBlow) vh *= 0.68;
  k.vh = vh;
  k.yh = k.s[0].ys - vh / fs * 0.5;
  k.yS = k.yh;
  k.vS = vh;
  for (int i = 0; i < k.n; ++i) k.cPrev[i] = 0.0;
  k.hammerOn = true;
  k.hammerSamples = 0;
  // action noise: grows faster than linearly with key speed
  float kn = (float)(v01 * v01 * (0.6 + 0.4 * v01));
  // the treble hammers, shanks and keys are lighter: a softer thump
  {
    float lt = (float)((k.midi - 72) / 36.0);
    if (lt < 0.f) lt = 0.f;
    kn *= 1.f - (float)tune("KT", spec(model).knockTrebleCut) * lt;
  }
  pendingKnock += kn;
  pendingKnockTreble += kn * (float)((k.midi - 21) / 87.0);
  if (softDown && !halfBlow) {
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
    pendingRelease += spec(model).releaseNoise * ( 0.15f + 0.85f * (k.level > 0.5f ? 1.f : k.level * 2.f));
}

void Piano::sustain(float v) {
  bool down = v >= 0.5f;
  if (down == pedalDown) return;
  pedalDown = down;
  // trapwork thump and the damper rail lifting off / landing on the strings
  pendingPedal += down ? 0.6f : 1.0f;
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

// Room types: the same 16-line network with scaled delays, decay time,
// absorption (lowpass) and pre-delay.
void Piano::designRoom() {
  struct RoomType { double size, t60, lpHz, preMs; };
  static const RoomType types[NUM_ROOM_TYPES] = {
      {0.45, 0.7, 7000.0, 2.0},    // Studio: small, damped
      {1.0, 1.6, 5000.0, 8.0},     // Room: medium room
      {0.75, 1.2, 6500.0, 5.0},    // Chamber: small, live
      {1.6, 2.4, 4500.0, 18.0},    // Hall: concert hall
      {2.0, 4.5, 3500.0, 30.0},    // Church: large stone room
      {0.38, 2.0, 9500.0, 0.0},    // Plate: dense, bright
  };
  int ti = (int)(params[P_ROOMTYPE] + 0.5f);
  if (ti < 0) ti = 0;
  if (ti >= NUM_ROOM_TYPES) ti = NUM_ROOM_TYPES - 1;
  const RoomType& rt = types[ti];
  double t60 = rt.t60 * params[P_ROOMDECAY];
  if (t60 < 0.2) t60 = 0.2;
  const double roomMs[ROOM_N] = {23.1, 26.3, 29.9, 33.7, 37.1, 41.9, 45.3, 49.7,
                                 53.9, 59.3, 63.1, 67.9, 73.1, 79.3, 83.9, 89.7};
  for (int i = 0; i < ROOM_N; ++i) {
    int len = (int)(roomMs[i] * rt.size * 0.001 * fs);
    if (len >= ROOM_MAX - 64) len = ROOM_MAX - 65;
    if (len < 16) len = 16;
    roomLen[i] = len;
    roomG[i] = (float)pm::exp(-LN1000 * len / (fs * t60));
  }
  roomLpA = (float)pm::exp(-TWO_PI * rt.lpHz / fs);
  preLen = (int)(rt.preMs * 0.001 * fs);
  if (preLen >= PRE_MAX) preLen = PRE_MAX - 1;
  if (preLen < 1) preLen = 1;
  // the reverb energy grows with the decay time: keep the level comparable
  roomLevel = (float)pm::sqrt(1.6 / t60);
}

// Moves the EQ smoothly towards the parameter values (about 20 ms), so knob
// moves and automation do not click or zipper.
void Piano::smoothEq(int n) {
  if (!eqMoving) return;
  const EqSettings t = eqFromParams(params);
  const float k = 1.f - (float)pm::exp(-(double)n / (0.02 * fs));
  bool done = true;
  for (int i = 0; i < 4; ++i) {
    float dg = t.gain[i] - eqCur.gain[i];
    float rf = (float)pm::log(t.freq[i] / eqCur.freq[i]);
    float rq = (float)pm::log(t.q[i] / eqCur.q[i]);
    if (dg * dg < 1e-4f && rf * rf < 1e-6f && rq * rq < 1e-6f) {
      eqCur.gain[i] = t.gain[i];
      eqCur.freq[i] = t.freq[i];
      eqCur.q[i] = t.q[i];
    } else {
      done = false;
      eqCur.gain[i] += k * dg;
      eqCur.freq[i] *= (float)pm::exp(k * rf);
      eqCur.q[i] *= (float)pm::exp(k * rq);
    }
    eqCur.bell[i] = t.bell[i];
  }
  Biquad nb[4];
  eqDesign(eqCur, fs, nb);
  for (int i = 0; i < 4; ++i) {
    float z1 = eqL[i].z1, z2 = eqL[i].z2;
    eqL[i] = nb[i]; eqL[i].z1 = z1; eqL[i].z2 = z2;
    z1 = eqR[i].z1; z2 = eqR[i].z2;
    eqR[i] = nb[i]; eqR[i].z1 = z1; eqR[i].z2 = z2;
  }
  if (done) eqMoving = false;
}

void Piano::designTone() {
  const Spec& S = spec(model);
  {
    // distance from the back of the piano to the wall, 5 cm .. 1.2 m
    double d = 0.05 + 1.15 * params[P_WALL] * params[P_WALL];
    if (!(d > 0.05)) d = 0.05;
    if (d > 1.2) d = 1.2;
    wallTapL = (int)((2.0 * d + 0.12) / 343.0 * fs);
    wallTapR = (int)((2.0 * d + 0.19) / 343.0 * fs);
    if (wallTapL > ER_MAX - 2) wallTapL = ER_MAX - 2;
    if (wallTapR > ER_MAX - 2) wallTapR = ER_MAX - 2;
    wallG = (float)(tune("WG", 0.42) / (1.0 + 0.7 * d));
    wallLpC = (float)(1.0 - pm::exp(-TWO_PI * 4500.0 / fs));
    wallHpC = (float)(1.0 - pm::exp(-TWO_PI * 250.0 / fs));
  }
  auto clampF = [this](double f) { return f > 0.45 * fs ? 0.45 * fs : f; };
  // microphone distance: close = more of the strings' own direct sound and
  // of the air band, fewer lid/floor reflections and less case diffusion
  double md = params[P_MICDIST];
  if (md < 0.0) md = 0.0;
  if (md > 1.0) md = 1.0;
  // 0.7 (the default, about 2 m) is the reference sound
  const double t = md - 0.7;
  micDirect = (float)(t < 0.0 ? directGain + (-t / 0.7) * (0.35 - directGain) : directGain * (1.0 - 2.0 * t));
  micEr = (float)(1.0 + 1.5 * t);
  micCase = (float)(1.0 + 1.2 * t);
  for (int c = 0; c < 2; ++c) {
    // optional fixed voicing (off: the 0.1.0 balance was preferred by ear)
    designPeak(voiceBody[c], tune("VBF", S.bodyF), tune("VBG", S.bodyDb), 0.7, fs);
    designShelf(voiceAir[c], clampF(S.airF), tune("VAG", S.airDb), true, fs);
    designShelf(micAir[c], clampF(5000.0), -6.0 * t, true, fs);
    // a closed lid shadows the treble and the upper mids
    double lid = params[P_LID];
    if (lid < 0.0) lid = 0.0;
    if (lid > 1.0) lid = 1.0;
    designShelf(toneLid[c], 1200.0, -11.0 * (1.0 - lid), true, fs);
  }
}

void Piano::setParam(int id, float value) {
  if (id < 0 || id >= P_NUM) return;
  if (params[id] == value) return;
  params[id] = value;
  if (id == P_MICDIST) designListener();
  if (id == P_ROOMTYPE || id == P_ROOMDECAY) designRoom();
  if (id == P_LID || id == P_MICDIST || id == P_WALL) designTone();
  if (id == P_BRIGHT || id == P_BASS || (id >= P_BASSFREQ && id <= P_TREBLEBELL && id != P_MICDIST))
    eqMoving = true;   // glides there in smoothEq (no zipper noise)
  if (id == P_DECAY || id == P_DETUNE || id == P_WIDTH || id == P_TUNING ||
      id == P_STRETCH) {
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

// Hammer felt: soft outer felt over a hard underfelt,
//   G(c) = K1 c^p1 + K2 c^p2,
// with hysteresis (simplified Stulov / Hunt-Crossley):
//   F = (1+e) G(c) - e G(cPrev),  e = alpha_h / dt
// where c = c0 - a*F is the compression at the end of the step.
// Solved for F >= 0 with Newton's method from below. Returns G(c) in gOut.
static inline double solveContact(double c0, double a, double K1, double p1,
                                  double K2, double p2, double e,
                                  double gPrev, double& gOut) {
  gOut = 0.0;
  if (c0 <= 0.0) return 0.0;
  auto G = [&](double c) { return K1 * pm::pow(c, p1) + K2 * pm::pow(c, p2); };
  double g0 = G(c0);
  if ((1 + e) * g0 - e * gPrev <= 0.0) {
    gOut = g0;
    return 0.0;  // felt relaxing faster than the hammer retreats
  }
  double F = 0.0, g = 0.0;
  for (int it = 0; it < 16; ++it) {
    double c = c0 - a * F;
    if (c <= 0.0) { g = 0.0; break; }
    double c1 = pm::pow(c, p1 - 1.0), c2 = pm::pow(c, p2 - 1.0);
    g = K1 * c1 * c + K2 * c2 * c;
    double h = F - ((1 + e) * g - e * gPrev);
    double dh = 1.0 + (1 + e) * a * (K1 * p1 * c1 + K2 * p2 * c2);
    double step = h / dh;
    F -= step;
    if (step > -1e-9 * (F + 1e-9) && step < 1e-9 * (F + 1e-9)) break;
  }
  if (F < 0.0) F = 0.0;
  gOut = g;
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
  const double meff = k.mHead / (k.strikeCount > 0 ? k.strikeCount : 1);
  const double K2 = k.hK2 * params[P_HARDNESS] * k.feltScale;
  // Upright practice pedal: a felt strip hangs between hammer and string. In
  // series with the hammer felt it makes a much softer, lossier contact.
  const double felt = model == UPRIGHT ? params[P_FELT] : 0.0;
  const double feltK = felt > 0.0 ? pm::exp(-3.6 * felt) : 1.0;
  const double feltK2 = felt > 0.0 ? pm::exp(-7.0 * felt) : 1.0;
  const double eps = k.hAlpha * (1.0 + 5.0 * felt) / ddt;
  const float nlG = (float)tune("NLG", 0.5) * params[P_STRINGNL] * k.nlGain;
  const float lG = (float)tune("LG", 8.0) * params[P_STRINGNL] * k.lGain;
  const float hFrac = k.hFrac;  // hammer is never perfectly vertical
  const bool horiz = k.struck;
  const float sumZ = k.sumZ;
  float peak = 0.f;

  for (int t = 0; t < n; ++t) {
    double Fsum = 0.0;
    float sZx = 0.f, sZxh = 0.f, sq = 0.f;
    // force of the bending shank on the hammer head
    double Fsh = k.hammerOn ? k.kShank * (k.yh - k.yS) + k.cShank * (k.vh - k.vS) : 0.0;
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
        double c0 = k.yh + (k.vh - Fsh * ddt / k.mHead) * ddt -
                    (s.ys + (rin + lin) * ddt) + k.hOff[i];
        double a = ddt * ddt / meff + ddt / (2.0 * s.Z);
        double cp;
        double F = solveContact(c0, a, K * feltK * k.hKv[i], k.hp, K2 * feltK2 * k.hKv[i], k.hp2,
                                eps, k.cPrev[i], cp);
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
      k.vh -= (Fsum + Fsh) * ddt / k.mHead;
      k.vS += Fsh * ddt / k.mShank;
      k.yh += k.vh * ddt;
      k.yS += k.vS * ddt;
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
  const bool freeString = !k.hasDamper || pedalDown;
  if (canStop && peak < thresh && !(freeString && params[P_SYMPATHETIC] > 0.f)) {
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
  for (int z = 0; z < ZONES; ++z)
    for (int t = 0; t < n; ++t) zoneF[z][t] = 0.f;
  // Strings without dampers (the top of the compass) are always free to
  // ring along sympathetically, as on a real grand.
  if (params[P_SYMPATHETIC] > 0.f)
    for (int i = 0; i < NUM_KEYS; ++i)
      if (!keys[i].hasDamper && !keys[i].active) activate(keys[i]);
  for (int i = 0; i < NUM_KEYS; ++i) {
    Key& k = keys[i];
    if (!k.active) continue;
    processKey(k, n, bridge);
    const float vg = k.voice;
    if (k.apronG < 1.f) {
      // the bass bridge stands on a cantilever (apron), a spring that passes
      // the low partials on to the board better than the high ones
      for (int t = 0; t < n; ++t) {
        k.apronS += apronC * (bridge[t] - k.apronS);
        bridge[t] = k.apronS + k.apronG * (bridge[t] - k.apronS);
      }
    }
    for (int t = 0; t < n; ++t) {
      float b = bridge[t] *= vg;
      sumL[t] += b * k.panL;
      sumR[t] += b * k.panR;
      sumM[t] += b;
    }
    float* z0 = zoneF[k.zone];
    float* z1 = zoneF[k.zone + 1];
    const float w1 = k.zoneW, w0 = 1.f - k.zoneW;
    for (int t = 0; t < n; ++t) {
      z0[t] += w0 * bridge[t];
      z1[t] += w1 * bridge[t];
    }
  }
  for (int t = 0; t < n; ++t) globalPrev[t] = globalCur[t];
  for (int t = n; t < MAX_BLOCK; ++t) globalPrev[t] = 0.f;

  const float sb = params[P_SOUNDBOARD];
  // further away the room takes up more of what is heard
  const float md = params[P_MICDIST];
  const float roomMix = params[P_ROOM] * (0.4f + 0.86f * (md < 0.f ? 0.f : md > 1.f ? 1.f : md));
  const float caseAmt = params[P_CASE] * (float)tune("CG", spec(model).caseGain);
  const float knockCase = (float)tune("CK", 0.5);
  const float hn = params[P_HAMMERNOISE];
  const float g = outGain * params[P_VOLUME];
  const float inv8 = 0.35355339f;  // 1/sqrt(8)
  const float knockDecay = (float)pm::exp(-1.0 / (0.002 * fs));
  const float relDecay = (float)pm::exp(-1.0 / (0.018 * fs));
  // action noise excitation for this block (scaled to bridge-force units)
  const Spec& S = spec(model);
  const float knockScale = S.knock * hn;
  if (pendingKnock > 0.f) {
    // raised-cosine force pulse: the key bottoming on the keybed
    knockAmp = pendingKnock * knockScale;
    knockTreble = pendingKnockTreble * knockScale;
    knockPos = 0;
  }
  if (pendingRelease > 0.f) {
    // a released key falls back onto soft felt: slower, much weaker pulse
    relAmp = pendingRelease * 4.0f * hn;
    relPos = 0;
  }
  float rImp = pendingRelease * 0.6f * hn;
  pendingKnock = pendingKnockTreble = pendingRelease = 0.f;
  const float pn = params[P_PEDALNOISE];
  float pImp = 0.f;
  if (pendingPedal > 0.f) {
    // the trapwork rod and pedal lyre: a soft, slow wooden thump
    pedalAmp = pendingPedal * 16.0f * pn;
    pedalPos = 0;
    // damper felts leaving / touching the strings: a short brush of felt
    pImp = pendingPedal * 0.8f * pn;
    // the lifting damper rail also nudges the free strings a little
    if (pn > 0.f && pedalDown) {
      for (int t = 0; t < MAX_BLOCK; ++t)
        globalPrev[t] += 0.002f * pn * pendingPedal * noise(noiseSeed) *
                         (1.f - (float)t / MAX_BLOCK);
    }
  }
  pendingPedal = 0.f;
  const float pedalDecay = (float)pm::exp(-1.0 / (0.035 * fs));
  static const float pedW[4] = {0.8f, 0.35f, 0.1f, 0.0f};
  smoothEq(n);
  // how strongly each action part answers the key hitting the keybed and
  // the key returning to rest (the return mostly moves the key stick)
  static const float relW[4] = {0.15f, 0.6f, 0.25f, 0.05f};

  for (int t = 0; t < n; ++t) {
    // --- action noises ---
    float ex = 0.f, exT = 0.f, exR = 0.f;
    if (knockPos < knockLen) {
      float w = 0.5f - 0.5f * (float)pm::cos(TWO_PI * (knockPos + 0.5) / knockLen);
      ex = knockAmp * w;
      exT = knockTreble * w;
      ++knockPos;
    }
    if (relPos < relLen) {
      float w = 0.5f - 0.5f * (float)pm::cos(TWO_PI * (relPos + 0.5) / relLen);
      exR = relAmp * w;
      ++relPos;
    }
    float exP = 0.f;
    if (pedalPos < pedalLen) {
      float w = 0.5f - 0.5f * (float)pm::cos(TWO_PI * (pedalPos + 0.5) / pedalLen);
      exP = pedalAmp * w;
      ++pedalPos;
    }
    pedalNoiseEnv = pedalNoiseEnv * pedalDecay + ((t == 0) ? pImp : 0.f);
    const float invLen = 1.0f / (float)knockLen;
    knockNoiseEnv = knockNoiseEnv * knockDecay + 0.15f * (exT + 0.3f * ex) * invLen;
    releaseNoiseEnv = releaseNoiseEnv * relDecay + ((t == 0) ? rImp : 0.f);
    // woody thump of the action, a faint felt click, and the damper felt
    float knock = knockClick.tick(noise(noiseSeed) * knockNoiseEnv);
    for (int i = 0; i < 4; ++i)
      knock += actG[i] * act[i].tick(ex + relW[i] * exR + pedW[i] * exP);
    float rel = releaseBp.tick(noise(noiseSeed) * releaseNoiseEnv);
    float pfelt = pedalFelt.tick(noise(noiseSeed) * pedalNoiseEnv);
    float action = knock + rel + pfelt;

    // --- soundboard ---
    float zin[ZONES];
    for (int z = 0; z < ZONES; ++z) zin[z] = hpZone[z].tick(zoneF[z][t]);
    float common = 0.3f * ex + 0.5f * action;  // through the case into the board
    float mL = 0.f, mR = 0.f;
    for (int i = 0; i < SB_MODES; ++i) {
      // the keybed and case reach the board through the rim, not evenly
      float in = common * modePhi[ZONES / 2][i];
      for (int z = 0; z < ZONES; ++z) in += modePhi[z][i] * zin[z];
      float y = modes[i].tick(in);
      // quadrature of the (narrow band) mode output
      float q = (modePrev[i] - y * modeCw[i]) * modeInvSw[i];
      modePrev[i] = y;
      mL += modeAL[i] * y + modeBL[i] * q;
      mR += modeAR[i] * y + modeBR[i] * q;
    }
    mL *= modalNorm;
    mR *= modalNorm;
    {
      // the case, driven by the board at its edge and by the action
      float board = 0.5f * (mL + mR), wl = 0.f, wr = 0.f;
      for (int i = 0; i < CASE_MODES; ++i) {
        float y = caseBq[i].tick(board + caseKnock[i] * knockCase * action);
        wl += caseL[i] * y;
        wr += caseR[i] * y;
      }
      mL += caseAmt * wl;
      mR += caseAmt * wr;
    }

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

    // --- dense soundboard (high band) ---
    float bL = 0.f, bR = 0.f;
    const float knockToBhf = knockToBhfG;
    {
      float inA = 0.f, inB = 0.f;  // bass and treble side of the bridge
      for (int z = 0; z < ZONES / 2; ++z) inA += zin[z];
      for (int z = ZONES / 2; z < ZONES; ++z) inB += zin[z];
      inA = bhfHpB[0].tick(bhfHpA[0].tick(inA + knockToBhf * common));
      inB = bhfHpB[1].tick(bhfHpA[1].tick(inB + knockToBhf * common));
      float bo[BHF_N], hv[BHF_N];
      for (int i = 0; i < BHF_N; ++i) {
        float r = bhfBuf[i][bhfIdx[i]];
        bhfS[i] = bhfB0[i] * r + bhfP[i] * bhfS[i];
        bo[i] = bhfS[i];
        hv[i] = bo[i];
      }
      for (int len = 1; len < BHF_N; len <<= 1)
        for (int i = 0; i < BHF_N; i += len << 1)
          for (int j = i; j < i + len; ++j) {
            float a = hv[j], b = hv[j + len];
            hv[j] = a + b;
            hv[j + len] = a - b;
          }
      for (int i = 0; i < BHF_N; ++i) {
        float ia = ((0x4B2Du >> i) & 1u) ? inA : -inA;
        float ib = ((0x96C3u >> i) & 1u) ? inB : -inB;
        bhfBuf[i][bhfIdx[i]] = 0.25f * hv[i] + 0.25f * (ia + ib);
        if (++bhfIdx[i] >= bhfLen[i]) bhfIdx[i] = 0;
        bL += ((0x3C96u >> i) & 1u) ? bo[i] : -bo[i];
        bR += ((0x5AA5u >> i) & 1u) ? bo[i] : -bo[i];
      }
      // Two ears half a metre apart hear the same long waves: what differs
      // between them starts at a few hundred Hz.
      float mid = 0.5f * bhfGain * (bL + bR), side = 0.5f * bhfGain * (bL - bR);
      sideHp += sideHpC * (side - sideHp);
      side = 0.7f * (side - sideHp);
      bL = mid + side;
      bR = mid - side;
    }

    // radiated board (plate modes + dense part) + case; the strings
    // themselves radiate very little directly
    float dL = hpL.tick(sumL[t] + 0.5f * action);
    float dR = hpR.tick(sumR[t] + 0.5f * action);
    const float dW = 1.f - sb * (1.f - micDirect);
    // the action and keybed are heard directly from the case
    const float actMix = actMixG;
    const float caseMix = caseMixG;
    float L = dL * dW + sb * (mL + bL + micCase * caseMix * cL) + actMix * action;
    float R = dR * dW + sb * (mR + bR + micCase * caseMix * cR) + actMix * action;
    {
      // each reflection reaches the opposite microphone, seeing the board
      // from the other side
      erBufL[erIdx] = L;
      erBufR[erIdx] = R;
      float eL = 0.f, eR = 0.f;
      for (int j = 0; j < 4; ++j) {
        int a = erIdx - erTapL[j]; if (a < 0) a += ER_MAX;
        int b = erIdx - erTapR[j]; if (b < 0) b += ER_MAX;
        eL += erGL[j] * erBufR[a];
        eR += erGR[j] * erBufL[b];
      }
      if (++erIdx >= ER_MAX) erIdx = 0;
      L += micEr * erMix * eL;
      R += micEr * erMix * eR;
      if (model == UPRIGHT) {
        // The board's back faces the wall: it radiates in antiphase, and the
        // wall sends that sound out again past the case, a little later.
        int a = erIdx - 1 - wallTapL; if (a < 0) a += ER_MAX;
        int b = erIdx - 1 - wallTapR; if (b < 0) b += ER_MAX;
        wallLpL += wallLpC * (erBufL[a] - wallLpL);
        wallLpR += wallLpC * (erBufR[b] - wallLpR);
        wallHpL += wallHpC * (wallLpL - wallHpL);
        wallHpR += wallHpC * (wallLpR - wallHpR);
        L -= wallG * (wallLpL - wallHpL);
        R -= wallG * (wallLpR - wallHpR);
      }
    }

    {
      // the same holds for the reflections: below about 200 Hz both ears are
      // well within one wavelength, so the bass stays in phase
      float mid = 0.5f * (L + R), side = 0.5f * (L - R);
      longHp += longHpC * (side - longHp);
      side -= longHp;
      longHp2 += longHpC * (side - longHp2);
      side -= longHp2;
      L = mid + side;
      R = mid - side;
    }

    // --- room ---
    // EQ on the instrument, before the room (the reverb follows it naturally)
    for (int i = 0; i < 4; ++i) {
      L = eqL[i].tick(L);
      R = eqR[i].tick(R);
    }
    float rin = roomHp.tick(0.5f * (L + R));
    {  // pre-delay
      preBuf[preIdx] = rin;
      int rp = preIdx - preLen;
      if (rp < 0) rp += PRE_MAX;
      rin = preBuf[rp];
      if (++preIdx >= PRE_MAX) preIdx = 0;
    }
    for (int i = 0; i < 4; ++i) {  // input diffusion
      float d = diffBuf[i][diffIdx[i]];
      float v = rin + 0.6f * d;
      diffBuf[i][diffIdx[i]] = v;
      rin = d - 0.6f * v;
      if (++diffIdx[i] >= diffLen[i]) diffIdx[i] = 0;
    }
    float ro[ROOM_N];
    for (int i = 0; i < ROOM_N; ++i) {
      // rotate the LFO and read with a modulated, interpolated delay
      float c = roomModC[i] * roomModCw[i] - roomModS[i] * roomModSw[i];
      float sn = roomModS[i] * roomModCw[i] + roomModC[i] * roomModSw[i];
      roomModC[i] = c;
      roomModS[i] = sn;
      float dly = roomLen[i] - roomModDepth * (1.f + sn);
      float rp = roomIdx[i] - dly;
      while (rp < 0.f) rp += ROOM_MAX;
      int i0 = (int)rp;
      float fr = rp - i0;
      int i1 = i0 + 1;
      if (i1 >= ROOM_MAX) i1 = 0;
      float r = roomBuf[i][i0] + fr * (roomBuf[i][i1] - roomBuf[i][i0]);
      roomLpS[i] = (1.f - roomLpA) * r + roomLpA * roomLpS[i];
      ro[i] = roomLpS[i] * roomG[i];
    }
    // 16x16 Hadamard (fast Walsh-Hadamard), normalized by 1/4
    float hv[ROOM_N];
    for (int i = 0; i < ROOM_N; ++i) hv[i] = ro[i];
    for (int len = 1; len < ROOM_N; len <<= 1)
      for (int i = 0; i < ROOM_N; i += len << 1)
        for (int j = i; j < i + len; ++j) {
          float a = hv[j], b = hv[j + len];
          hv[j] = a + b;
          hv[j + len] = a - b;
        }
    for (int i = 0; i < ROOM_N; ++i) {
      float sign = ((0x6A35u >> i) & 1u) ? 0.35f : -0.35f;
      roomBuf[i][roomIdx[i]] = 0.25f * hv[i] + sign * rin;
      if (++roomIdx[i] >= ROOM_MAX) roomIdx[i] = 0;
    }
    float rL = 0.f, rR = 0.f;
    for (int i = 0; i < ROOM_N; ++i) {
      rL += ((0x3C96u >> i) & 1u) ? ro[i] : -ro[i];
      rR += ((0x5AA5u >> i) & 1u) ? ro[i] : -ro[i];
    }
    rL *= 0.5f * roomLevel;
    rR *= 0.5f * roomLevel;
    L += roomMix * 0.5f * rL;
    R += roomMix * 0.5f * rR;

    // DC blockers
    float yl = L - dcxL + 0.9995f * dcyL; dcxL = L; dcyL = yl;
    float yr = R - dcxR + 0.9995f * dcyR; dcxR = R; dcyR = yr;
    // tone: bass, brightness and lid
    yl = micAir[0].tick(voiceAir[0].tick(voiceBody[0].tick(yl)));
    yr = micAir[1].tick(voiceAir[1].tick(voiceBody[1].tick(yr)));
    yl = toneLid[0].tick(yl);
    yr = toneLid[1].tick(yr);
    // gentle safety saturation above about -3 dBFS
    float ol = yl * g, orr = yr * g;
    // (the curve tops out at 1.0 for an input of 2: hold it there)
    ol = ol > 2.f ? 2.f : ol < -2.f ? -2.f : ol;
    orr = orr > 2.f ? 2.f : orr < -2.f ? -2.f : orr;
    ol = ol / (1.f + 0.25f * ol * ol);
    orr = orr / (1.f + 0.25f * orr * orr);
    outL[t] = ol;
    outR[t] = orr;
  }
}

}  // namespace piano
