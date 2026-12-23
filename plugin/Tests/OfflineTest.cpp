// Offline plugin test: no audio device, no display. Usage: FysiskPianoOfflineTest [folder for screenshot + demo wav]
// Checks buses, MIDI playing, sustain pedal polarity, una corda, the background string rebuild (tuning), state, editor.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>

static int checks = 0, fails = 0;
#define CHECK(cond, msg) do { ++checks; if (! (cond)) { ++fails; std::printf ("FAIL: %s  [%s:%d]\n", juce::String (msg).toRawUTF8(), __FILE__, __LINE__); } } while (0)

static void setP (PianoProcessor& p, const juce::String& id, float plain)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

struct Ev { double t; juce::MidiMessage m; };

// renders 'secs' seconds in host-sized blocks with the given MIDI events; returns L and R
static std::vector<std::vector<float>> play (PianoProcessor& p, double fs, double secs, std::vector<Ev> evs, int block = 512)
{
    const int total = (int) (secs * fs);
    std::vector<std::vector<float>> out (2, std::vector<float> ((size_t) total));
    juce::AudioBuffer<float> buf (2, block);
    for (int s = 0; s < total; s += block)
    {
        const int len = juce::jmin (block, total - s);
        buf.setSize (2, len, false, false, true);
        juce::MidiBuffer midi;
        for (auto& e : evs)
        {
            const int at = (int) (e.t * fs);
            if (at >= s && at < s + len) midi.addEvent (e.m, at - s);
        }
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) std::memcpy (out[(size_t) c].data() + s, buf.getReadPointer (c), sizeof (float) * (size_t) len);
    }
    return out;
}

static double rmsDb (const std::vector<float>& x, double fs, double t0, double t1)
{
    double acc = 0;
    const int a = (int) (t0 * fs), b = juce::jmin ((int) (t1 * fs), (int) x.size());
    for (int i = a; i < b; ++i) acc += (double) x[(size_t) i] * x[(size_t) i];
    return 10.0 * std::log10 (acc / juce::jmax (1, b - a) + 1e-20);
}

static bool finite (const std::vector<std::vector<float>>& x, float& peak)
{
    peak = 0;
    for (auto& ch : x)
        for (float v : ch)
        {
            if (! std::isfinite (v)) return false;
            peak = juce::jmax (peak, std::abs (v));
        }
    return true;
}

// strongest frequency between lo and hi (Hz), by a plain DFT scan
static double peakFreq (const std::vector<float>& x, double fs, double t0, double t1, double lo, double hi)
{
    const int a = (int) (t0 * fs), b = (int) (t1 * fs);
    double best = 0, bestF = 0;
    for (double f = lo; f <= hi; f += 0.1)
    {
        double re = 0, im = 0;
        const double w = 2 * juce::MathConstants<double>::pi * f / fs;
        for (int i = a; i < b; ++i)
        {
            const double win = 0.5 - 0.5 * std::cos (2 * juce::MathConstants<double>::pi * (i - a) / (b - a));
            re += x[(size_t) i] * win * std::cos (w * i);
            im += x[(size_t) i] * win * std::sin (w * i);
        }
        if (re * re + im * im > best) { best = re * re + im * im; bestF = f; }
    }
    return bestF;
}

static juce::MidiMessage on (int n, int v) { return juce::MidiMessage::noteOn (1, n, (juce::uint8) v); }
static juce::MidiMessage off (int n) { return juce::MidiMessage::noteOff (1, n); }
static juce::MidiMessage cc (int c, int v) { return juce::MidiMessage::controllerEvent (1, c, v); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000;
    const juce::File outDir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();

    // buses
    {
        PianoProcessor p;
        juce::AudioProcessor::BusesLayout l;
        l.outputBuses.add (juce::AudioChannelSet::stereo());
        CHECK (p.checkBusesLayoutSupported (l), "stereo out");
        l.outputBuses.getReference (0) = juce::AudioChannelSet::mono();
        CHECK (p.checkBusesLayoutSupported (l), "mono out");
        l.outputBuses.getReference (0) = juce::AudioChannelSet::create5point1();
        CHECK (! p.checkBusesLayoutSupported (l), "5.1 must be refused");
        CHECK (p.acceptsMidi() && ! p.producesMidi(), "MIDI in only");
    }

    PianoProcessor p;
    p.setRateAndBufferSizeDetails (fs, 512);
    auto t0 = juce::Time::getMillisecondCounterHiRes();
    p.prepareToPlay (fs, 512);
    std::printf ("prepare: %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - t0);

    // a chord: sound, no NaN, no clipping
    {
        t0 = juce::Time::getMillisecondCounterHiRes();
        auto y = play (p, fs, 3.0, { { 0.0, on (48, 100) }, { 0.0, on (60, 90) }, { 0.0, on (64, 90) }, { 0.0, on (67, 90) },
                                     { 1.5, off (48) }, { 1.5, off (60) }, { 1.5, off (64) }, { 1.5, off (67) } });
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        float peak;
        CHECK (finite (y, peak), "chord output finite");
        CHECK (peak > 0.02f && peak < 1.0f, "chord peak " + juce::String (peak));
        CHECK (rmsDb (y[0], fs, 0.1, 1.0) > -45, "chord is heard");
        CHECK (rmsDb (y[0], fs, 2.6, 3.0) < rmsDb (y[0], fs, 0.1, 1.0) - 20, "dampers stop the chord");
        std::printf ("chord: peak %.3f, rendered 3 s in %.0f ms\n", peak, ms);
    }

    // sustain pedal polarity: the tail 1 s after the key release, with the pedal "pressed" in each mode
    auto tailAfterRelease = [&] (int mode, int ccValue, bool hold)
    {
        setP (p, ParamID::sustainMode, (float) mode);
        setP (p, ParamID::sustainHold, hold ? 1.f : 0.f);
        auto y = play (p, fs, 2.6, { { 0.0, cc (64, ccValue) }, { 0.05, on (55, 90) }, { 0.5, off (55) }, { 2.5, cc (64, mode == 1 ? 127 : 0) } });
        play (p, fs, 3.0, { { 0.0, cc (120, 0) } });   // silence between the runs
        return rmsDb (y[0], fs, 1.4, 1.9);
    };
    {
        const double normalUp = tailAfterRelease (0, 0, false);
        const double normalDown = tailAfterRelease (0, 127, false);
        const double invPressed = tailAfterRelease (1, 0, false);
        const double invUp = tailAfterRelease (1, 127, false);
        const double offDown = tailAfterRelease (2, 127, false);
        const double holdOn = tailAfterRelease (0, 0, true);
        std::printf ("tail dB: normal up %.1f, normal down %.1f, inverted 0 %.1f, inverted 127 %.1f, off 127 %.1f, hold %.1f\n",
                     normalUp, normalDown, invPressed, invUp, offDown, holdOn);
        CHECK (normalDown > normalUp + 15, "normal: CC64 127 sustains");
        CHECK (invPressed > invUp + 15, "inverted: CC64 0 sustains");
        CHECK (offDown < normalDown - 15, "off: CC64 ignored");
        CHECK (holdOn > normalUp + 15, "sustain hold");
        setP (p, ParamID::sustainMode, 0.f);
        setP (p, ParamID::sustainHold, 0.f);
    }

    // una corda (CC67) is quieter and darker
    {
        auto a = play (p, fs, 1.0, { { 0.0, on (60, 90) }, { 0.9, off (60) } });
        auto b = play (p, fs, 1.0, { { 0.0, cc (67, 127) }, { 0.01, on (60, 90) }, { 0.9, off (60) }, { 0.95, cc (67, 0) } });
        const double da = rmsDb (a[0], fs, 0.05, 0.5), db = rmsDb (b[0], fs, 0.06, 0.5);
        std::printf ("una corda: %.1f dB vs %.1f dB\n", db, da);
        CHECK (db < da - 0.5, "una corda is softer");
    }

#if FYSISK_UPRIGHT
    // the practice felt is quieter and much darker; the wall distance keeps everything finite
    {
        auto run = [&] { return play (p, fs, 1.5, { { 0.0, on (60, 90) }, { 0.9, off (60) } }); };
        // brightness from the second difference (+12 dB per octave), so that a strong fundamental does not hide the overtones
        auto bright = [&] (const std::vector<float>& x)
        {
            std::vector<float> d (x.size());
            for (size_t i = 2; i < x.size(); ++i) d[i] = x[i] - 2.f * x[i - 1] + x[i - 2];
            return rmsDb (d, fs, 0.05, 0.5) - rmsDb (x, fs, 0.05, 0.5);
        };
        auto a = run();
        setP (p, ParamID::felt, 0.7f);
        auto b = run();
        std::printf ("felt: %.1f dB vs %.1f dB, brightness %.1f vs %.1f\n", rmsDb (b[0], fs, 0.05, 0.5), rmsDb (a[0], fs, 0.05, 0.5), bright (b[0]), bright (a[0]));
        CHECK (rmsDb (b[0], fs, 0.05, 0.5) < rmsDb (a[0], fs, 0.05, 0.5) - 1.0, "felt is softer");
        CHECK (bright (b[0]) < bright (a[0]) - 3.0, "felt is darker");
        setP (p, ParamID::felt, 0.f);
        for (float w : { 0.f, 1.f })
        {
            setP (p, ParamID::wall, w);
            auto y = run();
            float peak;
            CHECK (finite (y, peak) && peak > 0.02f && peak < 1.f, "wall distance " + juce::String (w));
        }
        setP (p, ParamID::wall, 0.3f);
    }
#endif

    // tuning: rebuilt in the background; the audio thread keeps running meanwhile
    {
        setP (p, ParamID::tuning, 432.f);
        setP (p, ParamID::stretch, 0.f);
        bool done = false;
        for (int i = 0; i < 300 && ! done; ++i)   // up to 15 s
        {
            play (p, fs, 0.05, {});
            juce::Thread::sleep (40);
            done = ! p.isRebuilding();
        }
        play (p, fs, 0.1, {});   // let the crossfade finish
        CHECK (done, "rebuild finished");
        auto y = play (p, fs, 2.0, { { 0.0, on (69, 80) }, { 1.9, off (69) } });
        const double f = peakFreq (y[0], fs, 0.3, 1.8, 420, 445);
        std::printf ("A4 after retuning to 432 Hz: %.1f Hz\n", f);
        CHECK (std::abs (f - 432.0) < 1.0, "tuning 432 Hz");
        setP (p, ParamID::tuning, 440.f);
        setP (p, ParamID::stretch, 1.f);
    }

    // room types, tone, pedal noise: every combination stays finite
    {
        for (int rt = 0; rt < 6; ++rt)
        {
            setP (p, ParamID::roomType, (float) rt);
            setP (p, ParamID::bright, rt % 2 ? 12.f : -12.f);
            setP (p, ParamID::bass, rt % 2 ? -12.f : 12.f);
            setP (p, ParamID::lid, rt / 5.f);
            setP (p, ParamID::pedalNoise, 2.f);
            setP (p, ParamID::micDist, rt / 5.f);
            setP (p, ParamID::lmGain, rt % 2 ? 15.f : -15.f);
            setP (p, ParamID::lmQ, rt % 2 ? 4.f : 0.3f);
            setP (p, ParamID::hmGain, rt % 2 ? -15.f : 15.f);
            setP (p, ParamID::hmFreq, rt % 2 ? 10000.f : 800.f);
            setP (p, ParamID::brightFreq, rt % 2 ? 16000.f : 1500.f);
            setP (p, ParamID::bassFreq, rt % 2 ? 20.f : 1000.f);
            setP (p, ParamID::bassQ, rt % 2 ? 10.f : 0.2f);
            setP (p, ParamID::brightQ, rt % 2 ? 0.2f : 10.f);
            setP (p, ParamID::bassBell, (float) (rt % 2));
            setP (p, ParamID::trebleBell, (float) ((rt / 2) % 2));
            auto y = play (p, fs, 1.0, { { 0.0, on (36, 127) }, { 0.0, on (84, 127) }, { 0.2, cc (64, 127) }, { 0.6, cc (64, 0) },
                                         { 0.7, off (36) }, { 0.7, off (84) } });
            float peak;
            CHECK (finite (y, peak) && peak < 1.2f, "room type " + juce::String (rt) + " peak " + juce::String (peak));
        }
        for (const auto& id : { ParamID::roomType, ParamID::bright, ParamID::bass, ParamID::lid, ParamID::pedalNoise, ParamID::micDist, ParamID::woodCase, ParamID::lmGain,
                                 ParamID::lmQ, ParamID::hmGain, ParamID::hmFreq, ParamID::brightFreq, ParamID::bassFreq,
                                 ParamID::bassQ, ParamID::brightQ, ParamID::bassBell, ParamID::trebleBell })
            if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->getDefaultValue());
    }

    // body: the case is really heard, and the long waves reach both ears in phase (no hole in the bass)
    {
        setP (p, ParamID::room, 0.f);
        auto low = [&] (float amount, float dist, float& corr)
        {
            setP (p, ParamID::woodCase, amount);
            setP (p, ParamID::micDist, dist);
            play (p, fs, 3.0, { { 0.0, cc (120, 0) } });
            double ll = 0, rr = 0, lr = 0;
            for (int note : { 41, 45, 48, 52, 55 })
            {
                auto y = play (p, fs, 1.0, { { 0.0, on (note, 90) }, { 0.8, off (note) } });
                juce::IIRFilter f[2][2];   // below 200 Hz
                for (int c = 0; c < 2; ++c)
                    for (auto& k : f[c]) k.setCoefficients (juce::IIRCoefficients::makeLowPass (fs, 200.0));
                for (int i = 0; i < (int) y[0].size(); ++i)
                {
                    float s[2];
                    for (int c = 0; c < 2; ++c) s[c] = f[c][1].processSingleSampleRaw (f[c][0].processSingleSampleRaw (y[(size_t) c][(size_t) i]));
                    ll += s[0] * s[0]; rr += s[1] * s[1]; lr += s[0] * s[1];
                }
            }
            corr = (float) (lr / std::sqrt (ll * rr + 1e-20));
            return 10.0 * std::log10 (ll + rr + 1e-20);
        };
        float corr = 0, c2 = 0;
        const double none = low (0.f, 0.7f, c2), normal = low (1.f, 0.7f, corr);
        std::cout << "case: +" << normal - none << " dB below 200 Hz, left/right correlation " << corr << std::endl;
        CHECK (normal > none + 1.0, "the case adds body");
        CHECK (corr > 0.7f, "the bass is in phase at both ears");
        for (float d : { 0.f, 0.35f, 1.f })
        {
            const double l = low (1.f, d, c2);
            // far out in the room the reflections make the ears differ more
            CHECK (std::isfinite (l) && std::abs (l - normal) < 6.0 && c2 > (d > 0.9f ? 0.5f : 0.7f), "listening distance " + juce::String (d) + ": " + juce::String (l - normal, 1) + " dB, correlation " + juce::String (c2, 2));
        }
        for (auto* id : { ParamID::woodCase, ParamID::micDist, ParamID::room })
            if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->getDefaultValue());
    }

    // EQ: a +12 dB high-mid bell is heard, EQ OFF removes it, and turning a knob while playing glides without clicks
    {
        // each run starts from silence: notes still ringing from the last one would change the level
        auto run = [&] { play (p, fs, 3.0, { { 0.0, cc (120, 0) } });
                         return play (p, fs, 1.0, { { 0.0, on (72, 90) }, { 0.9, off (72) } }); };
        auto flat = run();
        setP (p, ParamID::hmGain, 12.f);
        setP (p, ParamID::hmFreq, 1000.f);
        play (p, fs, 0.2, {});
        auto boosted = run();
        setP (p, ParamID::eqOn, 0.f);
        play (p, fs, 0.2, {});
        auto off = run();
        setP (p, ParamID::eqOn, 1.f);
        const double a = rmsDb (flat[0], fs, 0.05, 0.8), b = rmsDb (boosted[0], fs, 0.05, 0.8), c = rmsDb (off[0], fs, 0.05, 0.8);
        std::printf ("EQ: flat %.1f dB, high-mid +12 dB at 1 kHz %.1f dB, EQ off %.1f dB\n", a, b, c);
        CHECK (b > a + 1.0, "high-mid boost is heard");
        CHECK (std::abs (c - a) < 0.3, "EQ OFF is flat");
        // sweep the bell during a held chord: the largest sample-to-sample jump stays like a plain chord's
        std::vector<Ev> evs { { 0.0, on (48, 100) }, { 0.0, on (64, 100) } };
        auto y0 = play (p, fs, 1.0, evs);
        play (p, fs, 3.0, { { 0.0, cc (120, 0) } });
        juce::AudioBuffer<float> buf (2, 256);
        float maxStep = 0, prev = 0;
        juce::MidiBuffer m0;
        m0.addEvent (on (48, 100), 0); m0.addEvent (on (64, 100), 0);
        for (int blk = 0; blk < 190; ++blk)
        {
            setP (p, ParamID::hmFreq, blk % 20 < 10 ? 500.f : 8000.f);
            juce::MidiBuffer empty;
            p.processBlock (buf, blk == 0 ? m0 : empty);
            for (int i = 0; i < 256; ++i) { if (blk > 4) maxStep = juce::jmax (maxStep, std::abs (buf.getSample (0, i) - prev)); prev = buf.getSample (0, i); }
        }
        float ref = 0;
        for (size_t i = 5 * 256; i < y0[0].size(); ++i) ref = juce::jmax (ref, std::abs (y0[0][i] - y0[0][i - 1]));
        std::printf ("EQ sweep: largest step %.4f (chord alone with the boost %.4f)\n", maxStep, ref);
        CHECK (maxStep < 3.f * ref + 1e-4f, "EQ glides without clicks");
        setP (p, ParamID::hmGain, 0.f);
        setP (p, ParamID::hmFreq, 2500.f);
        play (p, fs, 3.0, { { 0.0, cc (120, 0) } });
    }

    // presets and state
    {
        p.applyStyle (3);   // WARM (grand) / LIVING ROOM (upright)
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        PianoProcessor q;
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (std::abs (q.apvts.getRawParameterValue (ParamID::lid)->load() - 0.4f) < 0.01f, "state restores the lid");
        CHECK ((int) q.apvts.getRawParameterValue (ParamID::roomType)->load() == 2, "state restores the room type");
        p.applyStyle (0);
    }

    // demo and editor
    if (outDir != juce::File())
    {
        outDir.createDirectory();
        std::vector<Ev> evs;
        const int prog[4][4] = { { 48, 55, 64, 67 }, { 45, 52, 60, 64 }, { 41, 53, 57, 65 }, { 43, 50, 59, 67 } };
        for (int c = 0; c < 4; ++c)
        {
            const double t = c * 1.6;
            evs.push_back ({ t + 0.02, cc (64, 0) });
            evs.push_back ({ t + 0.12, cc (64, 127) });
            for (int k = 0; k < 4; ++k) evs.push_back ({ t + 0.05 * k, on (prog[c][k], 70 + 8 * k) });
            for (int k = 0; k < 4; ++k) evs.push_back ({ t + 1.5, off (prog[c][k]) });
        }
        evs.push_back ({ 7.0, cc (64, 0) });
        auto y = play (p, fs, 9.0, evs);
        juce::WavAudioFormat wav;
        auto file = outDir.getChildFile ("plugin-demo.wav");
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> os (file.createOutputStream().release());
        if (os != nullptr)
        {
            auto writer = wav.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (fs).withNumChannels (2).withBitsPerSample (24));
            if (writer)
            {
                const float* ch[2] = { y[0].data(), y[1].data() };
                writer->writeFromFloatArrays (ch, 2, (int) y[0].size());
            }
        }
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        CHECK (ed != nullptr && ed->getWidth() == PianoEditor::baseW, "editor size");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        if (outDir != juce::File())
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            auto f = outDir.getChildFile ("editor.png");
            f.deleteFile();
            juce::FileOutputStream os (f);
            if (os.openedOk()) juce::PNGImageFormat().writeImageToStream (img, os);
        }
    }

    std::printf ("%d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
