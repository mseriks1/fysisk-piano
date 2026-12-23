#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "piano.h"

// The same source builds two plugins: the grand (default) and the upright (FYSISK_UPRIGHT=1).
#ifndef FYSISK_UPRIGHT
 #define FYSISK_UPRIGHT 0
#endif
inline constexpr bool isUpright = FYSISK_UPRIGHT != 0;
inline constexpr piano::Model pianoModel = isUpright ? piano::UPRIGHT : piano::GRAND;

// Parameter ids are part of the saved state and of host automation: never rename, remove or reorder them.
// New parameters are always appended last (with a higher ParameterID version).
namespace ParamID
{
    inline constexpr const char* volume      = "volume";       // OUTPUT dB
    inline constexpr const char* hardness    = "hardness";     // hammer felt hardness (x)
    inline constexpr const char* velcurve    = "velcurve";     // velocity curve exponent
    inline constexpr const char* actionNoise = "actionnoise";  // key, hammer and damper noise (x)
    inline constexpr const char* pedalNoise  = "pedalnoise";   // sustain pedal mechanism noise (x)
    inline constexpr const char* decay       = "decay";        // sustain length (x)        - rebuilds the strings
    inline constexpr const char* detune      = "detune";       // unison detune (x)         - rebuilds the strings
    inline constexpr const char* stringNl    = "stringnl";     // string character / phantom partials (x)
    inline constexpr const char* tuning      = "tuning";       // A4 in Hz                  - rebuilds the strings
    inline constexpr const char* stretch     = "stretch";      // stretch tuning (x)        - rebuilds the strings
    inline constexpr const char* soundboard  = "soundboard";   // soundboard and case amount
    inline constexpr const char* sympathetic = "sympathetic";  // sympathetic resonance (x)
    inline constexpr const char* lid         = "lid";          // lid opening 0..1
    inline constexpr const char* width       = "width";        // stereo width 0..1         - rebuilds the strings
    inline constexpr const char* bass        = "bass";         // low shelf dB
    inline constexpr const char* bright      = "bright";       // high shelf dB
    inline constexpr const char* roomType    = "roomtype";     // Studio / Room / Chamber / Hall / Church / Plate
    inline constexpr const char* room        = "room";         // room amount 0..1
    inline constexpr const char* roomDecay   = "roomdecay";    // room decay (x)
    inline constexpr const char* sustainMode = "sustainmode";  // CC64: Normal / Inverted / Off
    inline constexpr const char* sustainHold = "sustainhold";  // sustain latched on
    inline constexpr const char* softHold    = "softhold";     // una corda latched on
    // 0.2.0
    inline constexpr const char* micDist     = "micdist";      // microphone distance 0 (close) .. 1 (far)
    inline constexpr const char* woodCase    = "case";         // how much the wooden case sings along 0..2
    inline constexpr const char* bassFreq    = "bassfreq";     // bass shelf Hz
    inline constexpr const char* lmGain      = "lmgain";       // low-mid peak dB
    inline constexpr const char* lmFreq      = "lmfreq";       // low-mid peak Hz
    inline constexpr const char* lmQ         = "lmq";          // low-mid peak Q
    inline constexpr const char* hmGain      = "hmgain";       // high-mid peak dB
    inline constexpr const char* hmFreq      = "hmfreq";       // high-mid peak Hz
    inline constexpr const char* hmQ         = "hmq";          // high-mid peak Q
    inline constexpr const char* brightFreq  = "brightfreq";   // brightness shelf Hz
    // 0.3.0
    inline constexpr const char* bassQ       = "bassq";        // bass band Q
    inline constexpr const char* brightQ     = "brightq";      // treble band Q
    inline constexpr const char* eqOn        = "eqon";         // EQ on/off
    inline constexpr const char* bassBell    = "bassbell";     // bass band: shelf / bell
    inline constexpr const char* trebleBell  = "treblebell";   // treble band: shelf / bell
#if FYSISK_UPRIGHT
    inline constexpr const char* felt        = "felt";         // practice pedal felt between hammers and strings 0..1
    inline constexpr const char* wall        = "wall";         // distance to the wall behind the piano 0..1
#endif
}

inline juce::StringArray roomTypeNames()    { return { "Studio", "Room", "Chamber", "Hall", "Church", "Plate" }; }
inline juce::StringArray sustainModeNames() { return { "Normal", "Inverted", "Off" }; }

// parameters that change the string design: the strings are rebuilt in the background (held notes fade out)
inline bool isDesignParam (const juce::String& id)
{
    return id == ParamID::decay || id == ParamID::detune || id == ParamID::tuning || id == ParamID::stretch || id == ParamID::width;
}

// plugin parameter -> engine parameter (index into piano::Param), for every continuous engine parameter
struct EngineMap { const char* id; int engine; };
inline const std::vector<EngineMap>& engineMap()
{
    static const std::vector<EngineMap> m {
        { ParamID::volume, piano::P_VOLUME },          { ParamID::hardness, piano::P_HARDNESS },
        { ParamID::velcurve, piano::P_VELCURVE },      { ParamID::actionNoise, piano::P_HAMMERNOISE },
        { ParamID::pedalNoise, piano::P_PEDALNOISE },  { ParamID::decay, piano::P_DECAY },
        { ParamID::detune, piano::P_DETUNE },          { ParamID::stringNl, piano::P_STRINGNL },
        { ParamID::tuning, piano::P_TUNING },          { ParamID::stretch, piano::P_STRETCH },
        { ParamID::soundboard, piano::P_SOUNDBOARD },  { ParamID::sympathetic, piano::P_SYMPATHETIC },
        { ParamID::lid, piano::P_LID },                { ParamID::width, piano::P_WIDTH },
        { ParamID::bass, piano::P_BASS },              { ParamID::bright, piano::P_BRIGHT },
        { ParamID::roomType, piano::P_ROOMTYPE },      { ParamID::room, piano::P_ROOM },
        { ParamID::roomDecay, piano::P_ROOMDECAY },
        { ParamID::micDist, piano::P_MICDIST },        { ParamID::bassFreq, piano::P_BASSFREQ },
        { ParamID::lmGain, piano::P_LMGAIN },          { ParamID::lmFreq, piano::P_LMFREQ },
        { ParamID::lmQ, piano::P_LMQ },                { ParamID::hmGain, piano::P_HMGAIN },
        { ParamID::hmFreq, piano::P_HMFREQ },          { ParamID::hmQ, piano::P_HMQ },
        { ParamID::brightFreq, piano::P_BRIGHTFREQ },
        { ParamID::bassQ, piano::P_BASSQ },            { ParamID::brightQ, piano::P_BRIGHTQ },
        { ParamID::eqOn, piano::P_EQON },              { ParamID::bassBell, piano::P_BASSBELL },
        { ParamID::trebleBell, piano::P_TREBLEBELL },  { ParamID::woodCase, piano::P_CASE },
#if FYSISK_UPRIGHT
        { ParamID::felt, piano::P_FELT },              { ParamID::wall, piano::P_WALL },
#endif
    };
    return m;
}

// plugin value (as the host sees it) -> engine value
inline float toEngine (int engine, float v)
{
    if (engine == piano::P_VOLUME) return juce::Decibels::decibelsToGain (v, -60.f);
    return v;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto num = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };
    auto pct = [] (float v, int) { return String (roundToInt (v * 100.f)) + " %"; };
    auto pctIn = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue() / 100.f; };
    auto times = [] (float v, int) { return String (v, 2) + "x"; };
    auto dbSigned = [] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; };
    auto hz = [] (float v, int) { return String (v, 1) + " Hz"; };
    auto addF = [&] (const char* id, const char* name, NormalisableRange<float> r, float def,
                     std::function<String (float, int)> toS, std::function<float (const String&)> fromS)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (toS).withValueFromStringFunction (fromS)));
    };
    auto skewed = [] (float lo, float hi, float step, float centre)
    {
        NormalisableRange<float> r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    };

    addF (ParamID::volume, "Volume", NormalisableRange<float> (-30.f, 12.f, 0.1f), 0.f, dbSigned, num);
    addF (ParamID::hardness, "Hammer Hardness", skewed (0.25f, 4.f, 0.01f, 1.f), 1.f, times, num);
    addF (ParamID::velcurve, "Velocity Curve", NormalisableRange<float> (0.6f, 3.f, 0.01f), 1.6f,
          [] (float v, int) { return String (v, 2); }, num);
    addF (ParamID::actionNoise, "Action Noise", NormalisableRange<float> (0.f, 3.f, 0.01f), 1.f, times, num);
    addF (ParamID::pedalNoise, "Pedal Noise", NormalisableRange<float> (0.f, 2.f, 0.01f), 0.5f,
          [] (float v, int) { return v < 0.005f ? String ("off") : String (v, 2) + "x"; }, num);
    addF (ParamID::decay, "Sustain Length", skewed (0.4f, 2.5f, 0.01f, 1.f), 1.f, times, num);
    addF (ParamID::detune, "Unison Detune", NormalisableRange<float> (0.f, 3.f, 0.01f), 1.f, times, num);
    addF (ParamID::stringNl, "String Character", NormalisableRange<float> (0.f, 3.f, 0.01f), 1.f, times, num);
    addF (ParamID::tuning, "Tuning A4", NormalisableRange<float> (415.f, 466.f, 0.1f), 440.f, hz, num);
    addF (ParamID::stretch, "Stretch Tuning", NormalisableRange<float> (0.f, 2.f, 0.01f), 1.f, times, num);
    addF (ParamID::soundboard, "Soundboard", NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f, pct, pctIn);
    addF (ParamID::sympathetic, "Sympathetic Resonance", NormalisableRange<float> (0.f, 3.f, 0.01f), 1.f, times, num);
    addF (ParamID::lid, "Lid", NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f,
          [] (float v, int) { return v < 0.005f ? String ("closed") : v > 0.995f ? String ("open") : String (roundToInt (v * 100.f)) + " %"; }, pctIn);
    addF (ParamID::width, "Stereo Width", NormalisableRange<float> (0.f, 1.f, 0.01f), isUpright ? 0.5f : 0.7f, pct, pctIn);
    addF (ParamID::bass, "Bass", NormalisableRange<float> (-15.f, 15.f, 0.1f), 0.f, dbSigned, num);
    addF (ParamID::bright, "Brightness", NormalisableRange<float> (-15.f, 15.f, 0.1f), 0.f, dbSigned, num);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::roomType, 1 }, "Room Type", roomTypeNames(), 1));
    addF (ParamID::room, "Room Amount", NormalisableRange<float> (0.f, 1.f, 0.01f), isUpright ? 0.2f : 0.3f, pct, pctIn);
    addF (ParamID::roomDecay, "Room Decay", skewed (0.5f, 2.f, 0.01f, 1.f), 1.f, times, num);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::sustainMode, 1 }, "Sustain Pedal Polarity", sustainModeNames(), 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::sustainHold, 1 }, "Sustain Hold", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::softHold, 1 }, isUpright ? "Soft Pedal Hold" : "Una Corda Hold", false));

    // 0.2.0 (version 2 ids)
    auto addF2 = [&] (const char* id, const char* name, NormalisableRange<float> r, float def,
                      std::function<String (float, int)> toS, std::function<float (const String&)> fromS)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 2 }, name, r, def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (toS).withValueFromStringFunction (fromS)));
    };
    auto freq = [] (float v, int) { return v >= 1000.f ? String (v / 1000.f, v >= 10000.f ? 1 : 2) + " kHz" : String (roundToInt (v)) + " Hz"; };
    auto freqIn = [] (const String& t) { const float v = t.retainCharacters ("0123456789.").getFloatValue();
                                         return t.containsIgnoreCase ("k") ? v * 1000.f : v; };
    auto q = [] (float v, int) { return "Q " + String (v, 2); };
    addF2 (ParamID::micDist, "Listening Distance", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.7f,
           [] (float v, int) { const double m = piano::listenMetres (v);
                               return m < 0.995 ? String (roundToInt (m * 100.0)) + " cm" : String (m, 1) + " m"; },
           [] (const String& t) { float m = t.retainCharacters ("0123456789.").getFloatValue();
                                  if (t.containsIgnoreCase ("cm")) m /= 100.f;
                                  const double lo = piano::listenMetres (0.0), hi = piano::listenMetres (1.0);
                                  return (float) (std::log (jlimit (lo, hi, (double) m) / lo) / std::log (hi / lo)); });
    addF2 (ParamID::bassFreq, "Bass Frequency", skewed (20.f, 1000.f, 1.f, 120.f), 120.f, freq, freqIn);
    addF2 (ParamID::lmGain, "Low Mid Gain", NormalisableRange<float> (-15.f, 15.f, 0.1f), 0.f, dbSigned, num);
    addF2 (ParamID::lmFreq, "Low Mid Frequency", skewed (40.f, 2000.f, 1.f, 300.f), 400.f, freq, freqIn);
    addF2 (ParamID::lmQ, "Low Mid Q", skewed (0.2f, 10.f, 0.01f, 1.f), 0.8f, q, num);
    addF2 (ParamID::hmGain, "High Mid Gain", NormalisableRange<float> (-15.f, 15.f, 0.1f), 0.f, dbSigned, num);
    addF2 (ParamID::hmFreq, "High Mid Frequency", skewed (300.f, 16000.f, 1.f, 2500.f), 2500.f, freq, freqIn);
    addF2 (ParamID::hmQ, "High Mid Q", skewed (0.2f, 10.f, 0.01f, 1.f), 0.8f, q, num);
    addF2 (ParamID::brightFreq, "Brightness Frequency", skewed (1000.f, 20000.f, 1.f, 5000.f), 3000.f, freq, freqIn);

    // 0.3.0 (version 3 ids)
    auto addF3 = [&] (const char* id, const char* name, NormalisableRange<float> r, float def,
                      std::function<String (float, int)> toS, std::function<float (const String&)> fromS)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 3 }, name, r, def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (toS).withValueFromStringFunction (fromS)));
    };
    addF3 (ParamID::bassQ, "Bass Q", skewed (0.2f, 10.f, 0.01f, 1.f), 0.71f, q, num);
    addF3 (ParamID::brightQ, "Treble Q", skewed (0.2f, 10.f, 0.01f, 1.f), 0.71f, q, num);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::eqOn, 3 }, "EQ On", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::bassBell, 3 }, "Bass Bell", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::trebleBell, 3 }, "Treble Bell", false));
    addF3 (ParamID::woodCase, "Case", NormalisableRange<float> (0.f, 2.f, 0.01f), 1.f, times, num);
#if FYSISK_UPRIGHT
    addF3 (ParamID::felt, "Practice Felt", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.f,
           [] (float v, int) { return v < 0.005f ? String ("off") : String (roundToInt (v * 100.f)) + " %"; }, pctIn);
    addF3 (ParamID::wall, "Wall Distance", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.3f,
           [] (float v, int) { return String (roundToInt (5.f + 115.f * v * v)) + " cm"; },
           [] (const String& t) { const float cm = t.retainCharacters ("0123456789.").getFloatValue();
                                  return std::sqrt (jlimit (0.f, 1.f, (cm - 5.f) / 115.f)); });
#endif
    return l;
}

// quick starting points: they only move the knobs, every value stays adjustable
struct Style { const char* name; const char* tip; std::vector<std::pair<const char*, float>> values; };
inline const std::vector<Style>& styles()
{
#if FYSISK_UPRIGHT
    using V = std::vector<std::pair<const char*, float>>;
    auto v = [] (float hard, float chr, float act, float res, float lid, float felt, float wall, float bass, float bright,
                 float type, float room, float mic, float uni, float wood = 1.f) -> V
    {
        return { { ParamID::hardness, hard }, { ParamID::stringNl, chr }, { ParamID::actionNoise, act }, { ParamID::soundboard, 1.f },
                 { ParamID::sympathetic, res }, { ParamID::lid, lid }, { ParamID::felt, felt }, { ParamID::wall, wall },
                 { ParamID::bass, bass }, { ParamID::bright, bright }, { ParamID::roomType, type }, { ParamID::room, room },
                 { ParamID::roomDecay, 1.f }, { ParamID::micDist, mic }, { ParamID::woodCase, wood }, { ParamID::detune, uni } };
    };
    static const std::vector<Style> s {
        { "UPRIGHT", "The default upright: top lid open, a small distance from the wall.",
          v (1.f, 1.f, 1.f, 1.f, 1.f, 0.f, 0.3f, 0.f, 0.f, 1.f, 0.2f, 0.7f, 1.f) },
        { "STUDIO", "Close and dry, a little brighter: for a mix.",
          v (1.2f, 1.f, 0.8f, 1.f, 1.f, 0.f, 0.6f, 0.f, 2.f, 0.f, 0.15f, 0.35f, 1.f) },
        { "FELT", "The practice pedal: felt between hammers and strings, microphones close, the action clearly heard.",
          v (1.f, 0.6f, 1.3f, 1.2f, 1.f, 0.5f, 0.3f, 0.f, 1.f, 2.f, 0.25f, 0.2f, 1.f, 1.3f) },
        { "LIVING ROOM", "Lid closed and pushed up against the wall.",
          v (0.85f, 1.f, 1.f, 1.f, 0.4f, 0.f, 0.f, 1.f, 0.f, 2.f, 0.25f, 0.65f, 1.2f, 1.3f) },
        { "PUB", "Worn hard hammers and unisons that have drifted.",
          v (2.f, 1.3f, 1.5f, 1.f, 1.f, 0.f, 0.1f, -1.f, 2.f, 1.f, 0.2f, 0.7f, 3.f, 1.2f) },
        { "HALL", "On a small stage, heard a few rows back.",
          v (1.f, 1.f, 0.8f, 1.f, 1.f, 0.f, 1.f, 0.f, -1.f, 3.f, 0.4f, 0.95f, 1.f) },
    };
    return s;
#else
    static const std::vector<Style> s {
        { "CONCERT", "The default concert grand: lid open, medium room.",
          { { ParamID::hardness, 1.f }, { ParamID::stringNl, 1.f }, { ParamID::soundboard, 1.f }, { ParamID::sympathetic, 1.f },
            { ParamID::lid, 1.f }, { ParamID::bass, 0.f }, { ParamID::bright, 0.f }, { ParamID::roomType, 1.f },
            { ParamID::room, 0.3f }, { ParamID::roomDecay, 1.f }, { ParamID::micDist, 0.7f }, { ParamID::woodCase, 1.f } } },
        { "STUDIO", "Close and dry, a little brighter: for a mix.",
          { { ParamID::hardness, 1.15f }, { ParamID::stringNl, 1.f }, { ParamID::soundboard, 1.f }, { ParamID::sympathetic, 1.f },
            { ParamID::lid, 1.f }, { ParamID::bass, 0.f }, { ParamID::bright, 2.f }, { ParamID::roomType, 0.f },
            { ParamID::room, 0.2f }, { ParamID::roomDecay, 1.f }, { ParamID::micDist, 0.4f }, { ParamID::woodCase, 1.f } } },
        { "POP", "Hard hammers and extra brilliance that cut through a band.",
          { { ParamID::hardness, 1.7f }, { ParamID::stringNl, 1.3f }, { ParamID::soundboard, 1.f }, { ParamID::sympathetic, 0.8f },
            { ParamID::lid, 1.f }, { ParamID::bass, 1.5f }, { ParamID::bright, 4.f }, { ParamID::roomType, 0.f },
            { ParamID::room, 0.15f }, { ParamID::roomDecay, 1.f }, { ParamID::micDist, 0.4f }, { ParamID::woodCase, 1.f } } },
        { "WARM", "Soft hammers, lid half closed, a warm chamber.",
          { { ParamID::hardness, 0.6f }, { ParamID::stringNl, 0.8f }, { ParamID::soundboard, 1.f }, { ParamID::sympathetic, 1.2f },
            { ParamID::lid, 0.4f }, { ParamID::bass, 1.f }, { ParamID::bright, -2.f }, { ParamID::roomType, 2.f },
            { ParamID::room, 0.3f }, { ParamID::roomDecay, 1.f }, { ParamID::micDist, 0.65f }, { ParamID::woodCase, 1.f } } },
        { "HALL", "A concert hall seat a few rows back.",
          { { ParamID::hardness, 1.f }, { ParamID::stringNl, 1.f }, { ParamID::soundboard, 1.f }, { ParamID::sympathetic, 1.f },
            { ParamID::lid, 1.f }, { ParamID::bass, 0.f }, { ParamID::bright, -1.f }, { ParamID::roomType, 3.f },
            { ParamID::room, 0.45f }, { ParamID::roomDecay, 1.f }, { ParamID::micDist, 0.95f }, { ParamID::woodCase, 1.f } } },
        { "CHURCH", "A long stone room.",
          { { ParamID::hardness, 0.9f }, { ParamID::stringNl, 1.f }, { ParamID::soundboard, 1.f }, { ParamID::sympathetic, 1.f },
            { ParamID::lid, 1.f }, { ParamID::bass, 0.f }, { ParamID::bright, -1.f }, { ParamID::roomType, 4.f },
            { ParamID::room, 0.5f }, { ParamID::roomDecay, 1.f }, { ParamID::micDist, 1.f }, { ParamID::woodCase, 1.f } } },
    };
    return s;
#endif
}
