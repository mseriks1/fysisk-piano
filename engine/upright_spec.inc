// upright_spec.inc - everything that differs between the modelled pianos, as
// data. Included by piano.cpp, after the grand's tables.

// One wooden panel of the case: size and thickness (m), speed of sound in the
// wood (m/s), loss factor, how strongly it is heard, where it sits (-1 left ..
// 1 right) and how directly the action shakes it.
struct Panel { double a, b, h, c, eta, gain, pos, knock; };

struct Spec {
  // strings
  Tab B, stretch, t60, beta, nl, longRatio, detScale, plainD, woundL, woundT;
  int woundTop, singleTop, doubleTop;   // last wound key, last key with 1 / 2 strings
  bool duplex;
  // hammers, dampers, voicing
  Tab hMass, hExp, hContact, hAlpha, shankF, dampT60;
  double contactScale;
  double velMin, velRange;              // hammer speed (m/s) from softest to hardest
  int damperTop;
  const float* voiceDb;
  double boardModes;                    // how strongly the board's modes load the strings
  double yH, chi, hFracTreble;          // horizontal string motion
  // soundboard plate
  double plateA, plateB, plateDy, plateFc;
  double plateScale;   // Hz per unit of (m/a)^2 + (n/b)^2; 0 = top mode at 2.9 kHz
  double ribF;         // above this the waves are caught between the ribs; 0 = off
  double eta0, eta1, etaLow, modalGain;
  double bodyHz, bodyLift;      // extra radiation of the large low modes (Hz, dB)
  double apronHz, apronGain;    // bass bridge cantilever; gain 1 = none
  double denseT1k, denseT6k, denseGain, denseHz;
  double boardHp, zoneHp;
  // case, action, reflections
  double rimF[6], rimQ[6], rimG[6];   // rim, frame and enclosed air
  Panel panel[6];
  double caseGain;
  double actF[4], actQ[4], actG[4];
  double knock, knockTrebleCut;
  float releaseNoise;
  double actMix, knockToDense;
  double caseMs[FDN_N], caseT60, caseMix;
  double erMsL[4], erMsR[4], erGainL[4], erGainR[4], erMix;
  double bodyF, bodyDb, airF, airDb;
  double outGain;
};

const Spec kGrand = {
    tab(kB), tab(kStretch), tab(kT60), tab(kBeta), tab(kNL), tab(kLongRatio),
    tab(kDetScale), tab(kPlainD), tab(kWoundL), tab(kWoundT),
    47, 30, 48, true,
    tab(kHMass), tab(kHExp), tab(kHContact), tab(kHAlpha), tab(kShankF), tab(kDampT60),
    0.85, 0.25, 5.5, 89, kVoiceDb,
    2.4,
    0.05, 0.12, 0.3,
    1.55, 1.15, 0.4, 52.0, 0.0, 0.0,
    0.022, 8e-6, 0.03, 0.5,
    250.0, 4.0, 400.0, 1.0,
    0.04, 0.02, 1.0, 300.0,
    150.0, 90.0,
    {78, 118, 161, 223, 297, 412}, {12, 14, 16, 15, 18, 20},
    {0.35, 0.3, 0.25, 0.2, 0.15, 0.12},
    // lid, bent rim (two long sides, seen as strips), keybed, fallboard and
    // key slip, floor beams
    {{1.95, 1.40, 0.022, 3300, 0.045, 0.9, 0.2, 0.3}, {2.0, 0.32, 0.055, 3600, 0.035, 0.6, 0.5, 0.6},
     {1.7, 0.32, 0.055, 3600, 0.035, 0.6, -0.5, 0.6}, {1.42, 0.42, 0.042, 3300, 0.05, 0.6, 0.0, 1.0},
     {1.40, 0.24, 0.020, 3300, 0.05, 0.35, 0.0, 0.8}, {1.45, 0.50, 0.060, 3800, 0.04, 0.5, 0.0, 0.5}},
    1.5,
    {92, 230, 530, 1350}, {4, 6, 7, 9}, {0.8, 0.45, 0.3, 0.2},
    70.0, 0.5, 1.0f,
    0.5, 0.15,
    {7.3, 11.1, 13.7, 17.9, 21.3, 26.9, 31.1, 37.7}, 0.3, 0.35,
    {3.1, 7.3, 11.9, 17.3}, {4.3, 8.9, 13.1, 15.7},
    {0.55, 0.4, 0.28, 0.2}, {0.5, 0.42, 0.3, 0.22}, 0.7,
    1500.0, -2.5, 6000.0, 3.0,
    0.0042};

// --- Upright, 121 cm ----------------------------------------------------
// Inharmonicity, tuning, strike point and decay were measured on recordings
// of a real 121 cm upright (Yamaha DU1A, BiVib library, Papetti, Avanzini and
// Fontana, doi:10.5281/zenodo.2573232). Only numbers were taken from them; no
// audio is used in the model. The soundboard follows the upright measured by
// Ege, Boutillon and Rebillat (J. Sound Vib. 2013): 1.39 x 0.91 m, stiffness /
// mass 156 m^4/s^2, 0.05 modes per Hz, loss factor about 2.3 %.

// The jump between E3 and F3 is real: the last wound string on the bass
// bridge next to the first plain string on the long bridge.
const Pt uB[] = {{21, 3.1e-4}, {23, 2.7e-4}, {29, 1.6e-4}, {35, 1.2e-4}, {41, 1.1e-4},
                 {52, 1.25e-4}, {53, 2.0e-4}, {59, 2.7e-4}, {64, 4.2e-4}, {71, 7.7e-4},
                 {77, 1.3e-3}, {83, 2.2e-3}, {90, 4.4e-3}, {97, 8.5e-3}, {108, 2.0e-2}};
const Pt uStretch[] = {{21, -9}, {25, -3}, {30, 0}, {42, -1.5}, {53, 0}, {64, 3},
                       {78, 3}, {88, 6.5}, {95, 12}, {101, 19}, {108, 30}};
const Pt uT60[] = {{21, 12}, {30, 9}, {37, 5.5}, {47, 3.8}, {53, 3.2}, {65, 2.2},
                   {77, 2.2}, {89, 2.2}, {97, 1.9}, {108, 1.2}};
const Pt uBeta[] = {{21, 0.133}, {47, 0.132}, {59, 0.126}, {66, 0.113}, {84, 0.095},
                    {96, 0.08}, {108, 0.062}};
const Pt uNL[] = {{21, 1.6}, {36, 1.0}, {44, 0.45}, {55, 0.15}, {72, 0.05}, {108, 0.02}};
const Pt uLongRatio[] = {{21, 20}, {36, 17}, {52, 15}, {60, 14}, {76, 12}};
const Pt uDetScale[] = {{21, 1.2}, {60, 1.2}, {72, 0.9}, {84, 0.45}, {108, 0.3}};
const Pt uPlainD[] = {{53, 1.05}, {60, 1.00}, {72, 0.95}, {84, 0.875}, {96, 0.825}, {108, 0.775}};
const Pt uWoundL[] = {{21, 1.08}, {33, 1.03}, {42, 0.97}, {52, 0.86}};
const Pt uWoundT[] = {{21, 1000}, {30, 950}, {40, 800}, {52, 700}};
// Smaller hammers than the grand's, thrown horizontally.
const Pt uHMass[] = {{21, 9.2}, {48, 7.8}, {60, 7.2}, {84, 5.6}, {108, 3.9}};
const Pt uHExp[] = {{21, 2.4}, {60, 2.9}, {84, 3.2}, {108, 3.4}};
const Pt uHContact[] = {{21, 2.5}, {48, 2.3}, {60, 2.2}, {72, 1.9}, {84, 1.5}, {96, 1.1}, {108, 0.7}};
const Pt uHAlpha[] = {{21, 6e-5}, {60, 4e-5}, {108, 2e-5}};
const Pt uShankF[] = {{21, 400}, {60, 560}, {108, 950}};
// The dampers sit below the hammers and are pressed on by springs, not by
// weight: they stop the string more slowly than a grand's.
const Pt uDampT60[] = {{21, 0.95}, {40, 0.6}, {60, 0.36}, {87, 0.18}};

const float uVoiceDb[88] = {
    2.2f, 1.8f, 2.9f, 0.8f, 0.7f, 2.5f, 1.8f, 5.1f,
    2.7f, 5.0f, 4.5f, 3.6f, -0.6f, 3.1f, 4.5f, 4.3f,
    4.9f, 1.8f, 5.4f, 3.9f, 3.4f, 6.0f, 9.5f, 6.2f,
    0.7f, 5.5f, 7.1f, 6.1f, 5.1f, 10.9f, 12.1f, 11.9f,
    -1.9f, -0.0f, -0.3f, 0.1f, -1.3f, 0.0f, -2.4f, -4.8f,
    -4.8f, 1.2f, 1.6f, 6.4f, 0.6f, -3.5f, -0.4f, 3.4f,
    0.5f, -2.6f, 0.8f, -2.1f, -2.0f, -5.4f, -4.1f, -4.8f,
    -0.7f, -1.8f, -3.1f, -2.8f, -0.6f, 0.6f, -2.5f, -8.3f,
    -0.4f, 4.3f, -2.9f, -5.7f, 0.4f, -0.6f, -5.8f, 4.2f,
    -2.2f, -7.0f, -5.1f, -4.3f, -5.6f, 2.2f, 1.4f, -2.8f,
    2.1f, -0.4f, -0.3f, 9.0f, 1.1f, 2.6f, 18.2f, 11.1f,
};

const Spec kUpright = {
    tab(uB), tab(uStretch), tab(uT60), tab(uBeta), tab(uNL), tab(uLongRatio),
    tab(uDetScale), tab(uPlainD), tab(uWoundL), tab(uWoundT),
    52, 30, 52, false,
    tab(uHMass), tab(uHExp), tab(uHContact), tab(uHAlpha), tab(uShankF), tab(uDampT60),
    0.92, 0.7, 5.0, 87, uVoiceDb,
    1.0,
    0.05, 0.12, 0.3,
    1.39, 0.91, 0.85, 80.0, 19.62, 1100.0,
    0.018, 2e-6, 0.03, 0.7,
    250.0, 3.0, 220.0, 0.3,
    0.035, 0.018, 0.8, 400.0,
    110.0, 70.0,
    // air in the case and its panels: width, lower and upper chamber
    {92, 118, 172, 236, 264, 343}, {9, 10, 11, 11, 12, 12},
    {0.35, 0.35, 0.3, 0.28, 0.25, 0.18},
    // lower and upper front panel, the two sides, keybed, top lid
    {{1.36, 0.60, 0.016, 3300, 0.045, 1.0, 0.0, 0.4}, {1.36, 0.42, 0.016, 3300, 0.045, 0.8, 0.0, 0.5},
     {1.15, 0.45, 0.030, 3400, 0.04, 0.5, -0.8, 0.5}, {1.15, 0.45, 0.031, 3400, 0.04, 0.5, 0.8, 0.5},
     {1.40, 0.34, 0.038, 3300, 0.05, 0.6, 0.0, 1.0}, {1.48, 0.33, 0.020, 3300, 0.045, 0.4, 0.0, 0.3}},
    1.0,
    // the keybed is part of the case, so the action is heard through it
    {105, 245, 480, 1050}, {4, 7, 5, 5}, {0.4, 0.75, 0.5, 0.35},
    110.0, 0.2, 1.3f,
    0.5, 0.15,
    {3.1, 4.3, 5.3, 6.7, 7.9, 9.1, 10.3, 11.9}, 0.22, 0.4,
    {1.9, 4.7, 8.3, 12.1}, {2.6, 5.6, 7.4, 13.3},
    {0.45, 0.4, 0.28, 0.2}, {0.42, 0.42, 0.3, 0.2}, 0.6,
    240.0, 3.0, 6000.0, 2.0,
    0.0047};

inline const Spec& spec(int model) { return model == 1 ? kUpright : kGrand; }
