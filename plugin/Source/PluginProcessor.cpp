#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// engine parameters that change the string design (only ever set through a full rebuild)
bool engineIsDesign (int e)
{
    return e == piano::P_DECAY || e == piano::P_DETUNE || e == piano::P_TUNING || e == piano::P_STRETCH || e == piano::P_WIDTH;
}
}

// ------------------------------------------------------------------ design worker
void DesignWorker::run()
{
    std::array<float, 5> last {};
    double since = 0;
    while (! threadShouldExit())
    {
        wait (40);
        delete proc.trash.exchange (nullptr);
        const double sr = proc.sampleRateHz.load();
        if (sr <= 0) continue;

        std::array<float, 5> v;
        proc.designValues (v);
        if (v == proc.builtDesign) { since = 0; continue; }
        // wait until the knob has rested for 150 ms, so a sweep does not start many rebuilds
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (v != last || since <= 0) { last = v; since = now; continue; }
        if (now - since < 150.0) continue;

        proc.rebuilding.store (true);
        float p[piano::P_NUM];
        proc.readParams (p);
        auto np = std::make_unique<piano::Piano>();
        np->init (sr, p, pianoModel);
        if (threadShouldExit() || ! juce::exactlyEqual (sr, proc.sampleRateHz.load())) continue;
        delete proc.ready.exchange (np.release());   // an older one the audio thread never took
        proc.builtDesign = { p[piano::P_DECAY], p[piano::P_DETUNE], p[piano::P_TUNING], p[piano::P_STRETCH], p[piano::P_WIDTH] };
        since = 0;
    }
}

// ------------------------------------------------------------------ processor
PianoProcessor::PianoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "FysiskPianoState", createParameterLayout())
{
    for (const auto& m : engineMap()) raw.push_back (apvts.getRawParameterValue (m.id));
    sustainModeP = apvts.getRawParameterValue (ParamID::sustainMode);
    sustainHoldP = apvts.getRawParameterValue (ParamID::sustainHold);
    softHoldP = apvts.getRawParameterValue (ParamID::softHold);
}

PianoProcessor::~PianoProcessor()
{
    worker.stopThread (4000);
    delete ready.exchange (nullptr);
    delete trash.exchange (nullptr);
    delete fading;
}

bool PianoProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.inputBuses.size() > 0 && ! l.getMainInputChannelSet().isDisabled()) return false;
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void PianoProcessor::readParams (float* p) const
{
    std::fill_n (p, (int) piano::P_NUM, 0.f);   // engine parameters this plugin does not have
    const auto& m = engineMap();
    for (size_t i = 0; i < m.size(); ++i) p[m[i].engine] = toEngine (m[i].engine, raw[i]->load());
}

void PianoProcessor::designValues (std::array<float, 5>& v) const
{
    float p[piano::P_NUM];
    readParams (p);
    v = { p[piano::P_DECAY], p[piano::P_DETUNE], p[piano::P_TUNING], p[piano::P_STRETCH], p[piano::P_WIDTH] };
}

void PianoProcessor::prepareToPlay (double sampleRate, int)
{
    worker.stopThread (4000);
    delete ready.exchange (nullptr);
    delete trash.exchange (nullptr);
    delete fading;
    fading = nullptr;

    float p[piano::P_NUM];
    readParams (p);
    if (! cur || ! juce::exactlyEqual (cur->sampleRate(), sampleRate)
        || [&] { for (int e = 0; e < piano::P_NUM; ++e) if (engineIsDesign (e) && ! juce::exactlyEqual (cur->getParam (e), p[e])) return true; return false; }())
    {
        cur = std::make_unique<piano::Piano>();
        cur->init (sampleRate, p, pianoModel);
    }
    else
        cur->allNotesOff();
    designValues (builtDesign);
    sampleRateHz.store (sampleRate);
    fadeLen = juce::jmax (1, (int) (0.03 * sampleRate));
    sustainSent = softSent = false;
    keyboardState.reset();
    rebuilding.store (false);
    worker.startThread();
}

void PianoProcessor::updatePedals()
{
    const int mode = juce::jlimit (0, 2, (int) sustainModeP->load());
    // until the pedal has sent anything, it counts as not pressed in either polarity
    const bool pressed = cc64 >= 0 && (mode == 0 ? cc64 >= 64 : mode == 1 ? cc64 < 64 : false);
    const bool down = pressed || sustainHoldP->load() > 0.5f;
    if (down != sustainSent)
    {
        cur->sustain (down ? 1.f : 0.f);
        sustainSent = down;
    }
    const bool soft = cc67 >= 64 || softHoldP->load() > 0.5f;
    if (soft != softSent)
    {
        cur->softPedal (soft ? 1.f : 0.f);
        softSent = soft;
    }
    sustainNow.store (down);
    softNow.store (soft);
}

void PianoProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        cur->noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())
        cur->noteOff (m.getNoteNumber());
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 64) { cc64 = v; updatePedals(); }
        else if (cc == 67) { cc67 = v; updatePedals(); }
        else if (cc == 120) { cur->allNotesOff(); sustainSent = softSent = false; updatePedals(); }
        else if (cc == 123) { for (int n = piano::FIRST_MIDI; n < piano::FIRST_MIDI + piano::NUM_KEYS; ++n) cur->noteOff (n); }
    }
}

void PianoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    if (! cur || n <= 0) { midi.clear(); return; }

    // a rebuilt piano is ready: crossfade to it (sounding notes of the old one fade out)
    if (fading == nullptr)
        if (auto* p = ready.exchange (nullptr))
        {
            fading = cur.release();
            cur.reset (p);
            fadePos = 0;
            sustainSent = softSent = false;
        }

    // continuous parameters: cheap, applied directly (the engine ignores unchanged values)
    {
        float p[piano::P_NUM];
        readParams (p);
        for (int e = 0; e < piano::P_NUM; ++e)
            if (! engineIsDesign (e)) cur->setParam (e, p[e]);
    }
    updatePedals();

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    float L[piano::MAX_BLOCK], R[piano::MAX_BLOCK], fL[piano::MAX_BLOCK], fR[piano::MAX_BLOCK];
    float peak = 0.f;

    auto render = [&] (int from, int to)
    {
        while (from < to)
        {
            const int len = juce::jmin (to - from, piano::MAX_BLOCK);
            cur->process (L, R, len);
            if (fading != nullptr && fadePos < fadeLen)
            {
                fading->process (fL, fR, len);
                for (int i = 0; i < len; ++i)
                {
                    const float g = fadePos < fadeLen ? 1.f - (float) fadePos / (float) fadeLen : 0.f;
                    ++fadePos;
                    L[i] += g * fL[i];
                    R[i] += g * fR[i];
                }
            }
            for (int i = 0; i < len; ++i)
            {
                if (outR != nullptr) { outL[from + i] = L[i]; outR[from + i] = R[i]; }
                else outL[from + i] = 0.5f * (L[i] + R[i]);
                peak = juce::jmax (peak, std::abs (L[i]), std::abs (R[i]));
            }
            from += len;
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (pos, n, meta.samplePosition);
        render (pos, t);
        pos = t;
        handleMidi (meta.getMessage());
    }
    render (pos, n);
    midi.clear();

    // the old piano has faded out: hand it to the worker to free (never free 7 MB on the audio thread)
    if (fading != nullptr && fadePos >= fadeLen)
    {
        piano::Piano* expected = nullptr;
        if (trash.compare_exchange_strong (expected, fading)) fading = nullptr;
    }
    if (ready.load() == nullptr && fading == nullptr)
    {
        std::array<float, 5> want;
        designValues (want);
        float have[piano::P_NUM];
        for (int e = 0; e < piano::P_NUM; ++e) have[e] = cur->getParam (e);
        const std::array<float, 5> built { have[piano::P_DECAY], have[piano::P_DETUNE], have[piano::P_TUNING], have[piano::P_STRETCH], have[piano::P_WIDTH] };
        rebuilding.store (want != built);
    }
    activeKeys.store (cur->activeKeys());
    peakDb.store (juce::Decibels::gainToDecibels (peak, -100.f));
}

void PianoProcessor::setParam (const char* id, float plain)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
        p->endChangeGesture();
    }
}

void PianoProcessor::applyStyle (int index)
{
    const auto& all = styles();
    if (index < 0 || index >= (int) all.size()) return;
    for (const auto& [id, v] : all[(size_t) index].values) setParam (id, v);
}

void PianoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("stateVersion", stateVersion, nullptr);
    state.setProperty ("uiScale", (double) uiScale.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void PianoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            uiScale.store ((float) juce::jlimit (0.5, 2.0, (double) tree.getProperty ("uiScale", 1.0)));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* PianoProcessor::createEditor() { return new PianoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PianoProcessor(); }
