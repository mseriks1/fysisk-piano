// piano.h - physically modelled piano engine.
//
// Model overview (per key):
//   * 1-3 unison strings, each a digital waveguide split at the hammer
//     contact point: segment A (hammer -> agraffe -> hammer, inverting) and
//     segments B1/B2 (hammer -> bridge, bridge -> hammer).
//   * Stiffness (inharmonicity) via a cascade of first-order allpass filters,
//     frequency dependent losses via a one-pole filter, fine tuning via a
//     first-order Thiran allpass. All lumped at the bridge end.
//   * Nonlinear felt hammer F = K * compression^p, solved implicitly each
//     sample against the string impedance (so it is stable at any velocity).
//   * Unison strings meet at a shared, finite-impedance bridge (scattering
//     junction). This gives energy transfer to the soundboard, coupling
//     between unison strings, beating and the double decay "aftersound".
//   * Weak global coupling through the soundboard gives sympathetic
//     resonance (with the sustain pedal down all strings take part).
//   * Soundboard/body: highpass + feedback delay network.
//
// The engine allocates nothing at run time: everything lives in fixed arrays
// so it is safe for real-time audio threads and works in freestanding wasm.
#pragma once
#include "pmath.h"

namespace piano {

constexpr int NUM_KEYS = 88;
constexpr int FIRST_MIDI = 21;
constexpr int MAX_UNISON = 3;
constexpr int MAX_AP = 16;
constexpr int MAX_BQ = 40;
constexpr int POOL_SIZE = 1 << 20;  // floats for all delay lines (two polarizations, up to 192 kHz)
constexpr int MAX_BLOCK = 256;
constexpr int FDN_N = 8;
constexpr int FDN_MAX = 4096;
constexpr int SB_MODES = 160;     // soundboard plate modes (radiation)
constexpr int ZONES = 8;           // bridge zones driving the plate
constexpr int PLATE_CAND = 400;    // plate modes considered
constexpr int BRIDGE_MODES = 16;   // soundboard modes seen by each key's bridge point
constexpr int LONG_MODES = 3;      // longitudinal string modes
constexpr int DUPLEX = 2;          // duplex (aliquot) string segments
constexpr int ROOM_N = 16;
constexpr int ROOM_MAX = 32768;
constexpr int PRE_MAX = 16384;   // room pre-delay
constexpr int NUM_ROOM_TYPES = 6;
constexpr int CASE_MODES = 36;   // panels, rim and enclosed air of the case
constexpr int DIST_N = 6;        // listening distances the radiation is solved for
constexpr int BHF_N = 16;      // dense high-frequency soundboard network
constexpr int BHF_MAX = 1024;

struct Delay {
  float* buf;
  int len;
  int idx;
  inline float read() const { return buf[idx]; }
  inline void write(float x) {
    buf[idx] = x;
    if (++idx >= len) idx = 0;
  }
  void clear() {
    for (int i = 0; i < len; ++i) buf[i] = 0.f;
    idx = 0;
  }
};

struct Biquad {
  float b0, b1, b2, a1, a2, z1, z2;
  inline float tick(float x) {
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

// Wanted decay of the partials, for fitting a string's loss filter.
struct LossTarget {
  static const int MAXP = 24;
  int n;
  double f[MAXP], t60[MAXP], w[MAXP];
};

struct String {
  Delay A, B1, B2;
  float thC, thS;          // Thiran fractional delay allpass
  int M;                   // number of dispersion allpass sections
  float apA;               // dispersion allpass coefficient
  float apS[MAX_AP];       // dispersion allpass states
  int nb;                  // number of second-order dispersion allpasses
  float bqA1[MAX_BQ], bqA2[MAX_BQ], bqS1[MAX_BQ], bqS2[MAX_BQ];
  float lossB0, lossP, lossS;  // one-pole loss filter
  // horizontal polarization: same filters, own states and slight detuning
  Delay hA, hB1, hB2;
  float thC2, thS2;
  float apS2[MAX_AP];
  float bqS1h[MAX_BQ], bqS2h[MAX_BQ];
  float lossS2;
  float xh;
  float Z;                 // wave impedance (kg/s)
  float ys;                // string displacement at hammer point (m)
  float x;                 // scratch: filtered wave arriving at bridge
  // diagnostics
  float designErrCents;
  float loopDelay;
};

struct Key {
  float voice;  // voicing gain on the radiated sound
  int midi;
  int n;                   // number of unison strings
  String s[MAX_UNISON];
  float Zb;                // resistive part of the bridge impedance (kg/s)
  // bridge admittance Y(z) = 1/Zb + sum of soundboard modes (velocity/force)
  float bmB0[BRIDGE_MODES], bmA1[BRIDGE_MODES], bmA2[BRIDGE_MODES];
  float bmZ1[BRIDGE_MODES], bmZ2[BRIDGE_MODES];
  float y0;                // instantaneous admittance (1/Zb + sum b0)
  float sumZ;              // sum of string impedances
  float yH, chi;           // horizontal-polarization admittance and V->H coupling
  bool struck;             // horizontal polarization only runs for struck keys
  // longitudinal modes and duplex segments
  int nL, nD;
  Biquad lres[LONG_MODES];
  Biquad dres[DUPLEX];
  float lGain, dGain;
  // hammer felt hysteresis
  double hAlpha;
  double cPrev[MAX_UNISON];
  float hOff[MAX_UNISON], hKv[MAX_UNISON];  // uneven hammer contact per string
  float f1;                // target frequency of first partial (Hz)
  float B;                 // inharmonicity coefficient
  float strL, strD;        // speaking length (m), outer diameter (m)
  bool wound;
  float loopLen;           // nominal loop length in samples
  // hammer
  bool hammerOn;
  double yh, vh;           // hammer displacement / velocity
  double hm, hK, hp;       // mass (kg), outer felt stiffness, exponent
  double hK2, hp2;         // underfelt stiffness, exponent
  double mHead, mShank, kShank, cShank;
  double yS, vS;           // shank end state
  int hammerSamples;
  int strikeCount;         // strings hit (una corda)
  float feltScale;
  // dampers
  bool hasDamper;
  bool keyDown;
  float damp, dampTarget, dampDamped;
  // activity
  bool active;
  float level;
  int quietSamples;
  float panL, panR;
  int zone;                // bridge zone (soundboard input)
  float zoneW;
  // string nonlinearity (tension modulation -> phantom partials)
  float nlGain, nlHpX, nlHpY;
  float apronS, apronG;    // bass bridge cantilever (upright)
  float hFrac;   // share of the hammer blow in the horizontal plane
  // this key's own bridge force last block (excluded from its sympathetic input)
  float prevFb[MAX_BLOCK];
};


enum Param {
  P_VOLUME = 0,         // output gain (0..2), default 1
  P_SOUNDBOARD = 1,     // soundboard/body amount (0..1)
  P_SYMPATHETIC = 2,    // sympathetic resonance amount (0..2)
  P_HARDNESS = 3,       // hammer hardness multiplier (0.25..4)
  P_VELCURVE = 4,       // velocity curve exponent (0.5..3)
  P_DECAY = 5,          // sustain length multiplier (0.25..4)
  P_DETUNE = 6,         // unison detune multiplier (0..4)
  P_WIDTH = 7,          // stereo width (0..1)
  P_ROOM = 8,           // room reverb amount (0..1)
  P_HAMMERNOISE = 9,    // hammer / key / damper noise (0..2)
  P_STRINGNL = 10,      // string nonlinearity, phantom partials (0..3)
  P_PEDALNOISE = 11,    // sustain pedal mechanism noise (0..2), 0 = off
  P_ROOMTYPE = 12,      // room type 0..5 (Studio, Room, Chamber, Hall, Church, Plate)
  P_ROOMDECAY = 13,     // room decay time multiplier (0.5..2)
  P_BRIGHT = 14,        // brightness, high shelf at 3 kHz (dB, -12..12)
  P_BASS = 15,          // bass, low shelf at 120 Hz (dB, -12..12)
  P_LID = 16,           // lid opening (0 = closed .. 1 = fully open)
  P_TUNING = 17,        // concert pitch A4 in Hz (415..466)
  P_STRETCH = 18,       // stretch tuning multiplier (0..2)
  P_MICDIST = 19,       // listening distance (0 = 35 cm from the board, 1 = 4 m, see listenMetres)
  P_BASSFREQ = 20,      // bass shelf frequency (Hz, 40..500)
  P_LMGAIN = 21,        // low-mid peak gain (dB, -15..15)
  P_LMFREQ = 22,        // low-mid peak frequency (Hz, 100..1500)
  P_LMQ = 23,           // low-mid peak Q (0.3..4)
  P_HMGAIN = 24,        // high-mid peak gain (dB, -15..15)
  P_HMFREQ = 25,        // high-mid peak frequency (Hz, 800..10000)
  P_HMQ = 26,           // high-mid peak Q (0.3..4)
  P_BRIGHTFREQ = 27,    // brightness shelf frequency (Hz, 1000..20000)
  P_BASSQ = 28,         // bass band Q (0.2..10; 0.707 = plain shelf)
  P_BRIGHTQ = 29,       // treble band Q
  P_EQON = 30,          // EQ on (1) / off (0)
  P_BASSBELL = 31,      // bass band: 0 = shelf, 1 = bell
  P_TREBLEBELL = 32,    // treble band: 0 = shelf, 1 = bell
  // upright only (the grand ignores these)
  P_FELT = 33,          // practice pedal: felt strip between hammers and strings (0..1)
  P_WALL = 34,          // distance to the wall behind the piano (0 = close .. 1 = about 1.2 m)
  P_CASE = 35,          // how much the wooden case sings along (0..2), default 1
  P_NUM = 36
};

// The instrument that is modelled. Everything that differs between them (scale,
// hammers, soundboard, case, action) is data: see Spec in upright_spec.inc.
enum Model { GRAND = 0, UPRIGHT = 1 };

// Distance from the soundboard to the listener for a P_MICDIST value.
double listenMetres(double v);

// 4-band EQ (bass, low mid, high mid, treble). Shared by the engine and the
// plugin's curve display, so the picture is exactly what is heard.
struct EqSettings {
  float gain[4], freq[4], q[4];
  bool bell[4];  // band 0 and 3: bell instead of shelf (1 and 2 are always bells)
};
EqSettings eqFromParams(const float* params);   // params: P_NUM engine values
void eqDesign(const EqSettings& s, double fs, Biquad out[4]);
float biquadDb(const Biquad& b, double f, double fs);

class Piano {
 public:
  // p (optional): P_NUM parameter values to start from instead of the defaults
  void init(double sampleRate, const float* p = nullptr, Model m = GRAND);
  void noteOn(int midi, int velocity);
  void noteOff(int midi);
  void sustain(float v);   // 0..1 (>=0.5 = down for now)
  void softPedal(float v);
  void allNotesOff();
  void setParam(int id, float value);
  float getParam(int id) const { return params[id]; }
  // Renders n (<= MAX_BLOCK) stereo samples.
  void process(float* outL, float* outR, int n);
  int activeKeys() const;
  const Key& key(int i) const { return keys[i]; }
  double sampleRate() const { return fs; }

 private:
  void designPlate();
  void solveRadiation();
  void designListener();
  void designCase();
  void bridgePoint(double midi, double& x, double& y) const;
  void designKey(int k);
  void designString(Key& key, String& s, double f1, double Tint,
                    const LossTarget& lt, float*& poolPtr);
  void allocateBuffers();
  void designRoom();
  void designTone();
  void smoothEq(int n);
  void activate(Key& k);
  void deactivate(Key& k);
  void updateDamper(Key& k);
  void processKey(Key& k, int n, float* bridgeOut);

  Model model;
  double fs;
  float params[P_NUM];
  Key keys[NUM_KEYS];
  float pool[POOL_SIZE];
  bool pedalDown;
  bool softDown;
  // global coupling (sympathetic) - previous block bridge sum
  float globalPrev[MAX_BLOCK];
  float globalCur[MAX_BLOCK];
  float symCoef;
  // body
  Biquad hpL, hpR, hpSB;
  // soundboard: orthotropic ribbed spruce plate (simply supported, crowned)
  int plateM[SB_MODES], plateN[SB_MODES];
  double plateF[SB_MODES], plateQ[SB_MODES];
  Biquad modes[SB_MODES];
  float modePhi[ZONES][SB_MODES];  // mode shape at each bridge zone
  // sound pressure per mode at the two ears (in phase and in quadrature with
  // the mode): solved for DIST_N distances, and blended for the current one
  float radTab[DIST_N][4][SB_MODES];
  float modeAL[SB_MODES], modeBL[SB_MODES], modeAR[SB_MODES], modeBR[SB_MODES];
  float modeCw[SB_MODES], modeInvSw[SB_MODES], modePrev[SB_MODES];
  float modalNorm;
  float zoneF[ZONES][MAX_BLOCK];
  Biquad hpZone[ZONES];
  Biquad caseBq[CASE_MODES];
  float caseL[CASE_MODES], caseR[CASE_MODES], caseKnock[CASE_MODES];
  float longHpC, longHp, longHp2, sideHpC, sideHp;   // see process(): two ears share the long waves
  Biquad act[4];
  float actG[4];
  // action noises
  float pendingKnock, pendingKnockTreble, pendingRelease, pendingPedal;
  float pedalAmp, pedalNoiseEnv;
  int pedalPos, pedalLen;
  Biquad pedalFelt;
  float knockAmp, knockTreble;
  int knockPos, knockLen;
  int relPos, relLen;
  float relAmp;
  float knockNoiseEnv, releaseNoiseEnv;
  unsigned noiseSeed;
  Biquad knockLow, knockMid, knockClick, releaseBp;
  // room
  float roomBuf[ROOM_N][ROOM_MAX];
  // dense part of the soundboard above the plate modes
  float bhfBuf[BHF_N][BHF_MAX];
  int bhfLen[BHF_N], bhfIdx[BHF_N];
  float bhfB0[BHF_N], bhfP[BHF_N], bhfS[BHF_N];
  Biquad bhfHpA[2], bhfHpB[2];
  float bhfGain, directGain;
  // early reflections (lid, floor, nearby walls)
  static constexpr int ER_MAX = 4096;
  float erBufL[ER_MAX], erBufR[ER_MAX];
  float wallHpL, wallHpR, wallLpL, wallLpR, wallG, wallLpC, wallHpC;
  int wallTapL, wallTapR;
  float apronC;
  float actMixG, caseMixG, knockToBhfG;
  int erIdx, erTapL[4], erTapR[4];
  float erGL[4], erGR[4], erMix;
  int roomLen[ROOM_N], roomIdx[ROOM_N];
  float roomLpS[ROOM_N], roomLpA, roomG[ROOM_N];
  float roomModC[ROOM_N], roomModS[ROOM_N], roomModCw[ROOM_N], roomModSw[ROOM_N];
  float roomModDepth, roomLevel;
  float preBuf[PRE_MAX];
  int preIdx, preLen;
  Biquad eqL[4], eqR[4], toneLid[2];
  EqSettings eqCur;
  bool eqMoving;
  Biquad voiceBody[2], voiceAir[2], micAir[2];
  float micDirect, micEr, micCase;
  float diffBuf[4][4096];
  int diffLen[4], diffIdx[4];
  Biquad roomHp;
  float fdnBuf[FDN_N][FDN_MAX];
  int fdnLen[FDN_N], fdnIdx[FDN_N];
  float fdnLpS[FDN_N], fdnLpA[FDN_N], fdnG[FDN_N];
  float dcxL, dcyL, dcxR, dcyR;
  float outGain;
};

}  // namespace piano
