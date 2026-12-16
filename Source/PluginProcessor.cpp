#include "PluginEditor.h"
#include <cstring>

static const char* panelIds[] { "mod", "src", "pal", "mat", "int", "flu", "vel", "zoom" };
static juce::String pid (int p, int k) { return "p" + juce::String (p + 1) + "_" + panelIds[k]; }

juce::AudioProcessorValueTreeState::ParameterLayout MorsoProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout L;
    auto choiceP = [&L] (const String& id, const String& name, const StringArray& c, int d) { L.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, d)); };
    auto floatP = [&L] (const String& id, const String& name, float d) { L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), d)); };
    auto& c = Core::json();
    choiceP ("layout", "Pannelli", Core::names ("layouts"), 0);
    choiceP ("bg", "Sfondo", Core::names ("backgrounds"), 0);
    choiceP ("mir", "Specchio", Core::names ("mirrors"), 0);
    choiceP ("fmt", "Formato", Core::names ("formats"), 3);
    choiceP ("res", "Risoluzione", { "HD", "4K" }, 0);
    choiceP ("fps", "Fotogrammi", { "30", "60", "120" }, 1);
    choiceP ("rq", "Render", { "Veloce", "Cinema" }, 1);
    for (int p = 0; p < 4; ++p)
    {
        const auto n = "P" + String (p + 1) + " ";
        choiceP (pid (p, 0), n + "Visual", Core::names ("modules", 1), c["defaults"][p][0]);
        choiceP (pid (p, 1), n + "Ascolta", Core::names ("sources"), c["defaults"][p][1]);
        choiceP (pid (p, 2), n + "Colore", Core::names ("palettes"), c["defaults"][p][2]);
        choiceP (pid (p, 3), n + "Materiale", Core::names ("materials"), c["defaults"][p][3]);
        for (int k = 0; k < 4; ++k) floatP (pid (p, 4 + k), n + c["panel"][k][1].toString(), (float) c["panel"][k][2]);
    }
    for (int k = 0; k < 5; ++k) floatP (c["global"][k][0].toString(), c["global"][k][1].toString(), (float) c["global"][k][2]);
    choiceP ("drift", "Riquadri mossi", { "No", String::fromUTF8 ("S\xc3\xac") }, 0);   // in fondo: gli altri parametri restano dov'erano
    return L;
}

MorsoProcessor::MorsoProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Morso", layout())
{
    for (auto& r : ring) r.store (0);
    for (int p = 0; p < 4; ++p) for (int k = 0; k < 8; ++k) raw[p].v[k] = apvts.getRawParameterValue (pid (p, k));
    rawLayout = apvts.getRawParameterValue ("layout"); rawBg = apvts.getRawParameterValue ("bg"); rawMir = apvts.getRawParameterValue ("mir"); rawDrift = apvts.getRawParameterValue ("drift");
    for (int k = 0; k < 5; ++k) rawG[k] = apvts.getRawParameterValue (Core::json()["global"][k][0].toString());
    ioThread.startThread();
    startTimerHz (10);
}

MorsoProcessor::~MorsoProcessor() { stopTimer(); writer.reset(); clearRec(); }

bool MorsoProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && o == l.getMainInputChannelSet();
}

void MorsoProcessor::prepareToPlay (double sr, int) { decim = std::max (1, juce::roundToInt (sr / 48000.0)); dk = 0; dacc = 0; rate = sr / decim; }

Scene MorsoProcessor::scene() const
{
    auto i = [] (std::atomic<float>* a) { return (int) (a->load (std::memory_order_relaxed) + .5f); };
    auto f = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    Scene s; s.layout = i (rawLayout); s.bg = i (rawBg); s.mir = i (rawMir); s.drift = i (rawDrift);
    for (size_t p = 0; p < 4; ++p) { auto& v = raw[p].v; s.p[p] = { i (v[0]), i (v[1]), i (v[2]), i (v[3]), f (v[4]), f (v[5]), f (v[6]), f (v[7]) }; }
    s.gain = f (rawG[0]); s.move = f (rawG[1]); s.glow = f (rawG[2]); s.light = f (rawG[3]); s.lens = f (rawG[4]);
    return s;
}

void MorsoProcessor::latest (float* d) const
{
    const auto w = ringPos.load (std::memory_order_acquire);
    for (juce::uint32 i = 0; i < Analyzer::N; ++i) d[i] = ring[(w - Analyzer::N + i) % ringSize].load (std::memory_order_relaxed);
}

void MorsoProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    // L'audio passa intatto: qui si legge soltanto. Unica eccezione, "Rivedi": finche' e' acceso si sente la ripresa.
    const int n = buf.getNumSamples(), ch = getTotalNumInputChannels();
    if (n == 0 || ch == 0) return;
    if (reviewing && ! isNonRealtime())
    {
        const juce::SpinLock::ScopedTryLockType rl (reviewLock);
        if (rl.isLocked())
        {
            const auto at = reviewPos.load(); const int total = reviewBuf.getNumSamples(), m = (int) juce::jlimit ((juce::int64) 0, (juce::int64) n, (juce::int64) total - at);
            for (int c = 0; c < buf.getNumChannels(); ++c) { buf.clear (c, 0, n); if (m > 0) buf.copyFrom (c, 0, reviewBuf, juce::jmin (c, 1), (int) at, m); }
            reviewPos = at + m; if (at + m >= total) reviewing = false;
        }
    }
    const float* l = buf.getReadPointer (0); const float* r = buf.getReadPointer (ch > 1 ? 1 : 0);
    auto w = ringPos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        dacc += (l[i] + r[i]) * .5f;
        if (++dk >= decim) { ring[w++ % ringSize].store (dacc / (float) decim, std::memory_order_relaxed); dacc = 0; dk = 0; }
    }
    ringPos.store (w, std::memory_order_release);

    {
        double t = -1; bool run = false;
        if (wrapperType != wrapperType_Standalone) if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto s = pos->getTimeInSeconds()) { t = std::max (0.0, *s); run = pos->getIsPlaying(); }
        hostTime = t; hostPlaying = run;
    }
    auto st = rec.load();
    if (st != Rec::armed && st != Rec::running) return;
    bool hostKnown = false, playing = true;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { hostKnown = wrapperType != wrapperType_Standalone; playing = pos->getIsPlaying(); }
    if (st == Rec::armed) { if (hostKnown && ! playing) return; armedNeedsPlay = hostKnown; rec = Rec::running; }
    else if (armedNeedsPlay && ! playing) { rec = Rec::stopping; return; }

    const juce::SpinLock::ScopedTryLockType sl (writerLock);
    if (! sl.isLocked() || writer == nullptr) return;
    const auto at = recSamples.load();
    if (snaps.size() < snaps.capacity() && (snaps.empty() || (double) (at - snaps.back().pos) >= recRate / 60.0))
    {
        const auto s = scene();
        if (snaps.empty() || std::memcmp (&s, &snaps.back().s, sizeof (Scene)) != 0) snaps.push_back ({ at, s });
    }
    const float* chans[] { l, r };
    while (! writer->write (chans, n)) { if (! isNonRealtime()) return; juce::Thread::sleep (2); }
    recSamples = at + n;
}

void MorsoProcessor::startRec()
{
    clearRec();
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Morso"); dir.createDirectory();
    recFile = dir.getNonexistentChildFile ("rec", ".wav");
    recRate = getSampleRate() > 0 ? getSampleRate() : 48000;
    auto os = std::make_unique<juce::FileOutputStream> (recFile);
    if (! os->openedOk()) return;
    juce::WavAudioFormat wav;
    auto* fw = wav.createWriterFor (os.get(), recRate, 2, 24, {}, 0);
    if (fw == nullptr) return;
    os.release();
    snaps.clear(); snaps.reserve (40000); recSamples = 0;
    { const juce::SpinLock::ScopedLockType sl (writerLock); writer = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (fw, ioThread, 1 << 17); }
    rec = Rec::armed;
}

void MorsoProcessor::startReview()
{
    if (rec != Rec::ready) return;
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (recFile)); if (r == nullptr) return;
    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true);
    { const juce::SpinLock::ScopedLockType l (reviewLock); std::swap (b, reviewBuf); reviewPos = 0; }
    reviewing = true;
}

Scene MorsoProcessor::shown() const
{
    if (! reviewing || snaps.empty()) return scene();
    const auto at = reviewPos.load(); size_t i = 0; while (i + 1 < snaps.size() && snaps[i + 1].pos <= at) ++i;
    return snaps[i].s;
}

void MorsoProcessor::applyScene (const Scene& s)
{
    const auto c = scene(); auto put = [this] (const juce::String& id, float a, float b) { if (! juce::approximatelyEqual (a, b)) set (id, a); };
    put ("layout", (float) s.layout, (float) c.layout); put ("bg", (float) s.bg, (float) c.bg); put ("mir", (float) s.mir, (float) c.mir); put ("drift", (float) s.drift, (float) c.drift);
    for (int p = 0; p < 4; ++p)
    {
        auto v = [] (const PanelParams& q, int k) { const float a[] { (float) q.mod, (float) q.src, (float) q.pal, (float) q.mat, q.intensity, q.flu, q.vel, q.zoom }; return a[k]; };
        for (int k = 0; k < 8; ++k) put (pid (p, k), v (s.p[(size_t) p], k), v (c.p[(size_t) p], k));
    }
    const float a[] { s.gain, s.move, s.glow, s.light, s.lens }, b[] { c.gain, c.move, c.glow, c.light, c.lens };
    for (int k = 0; k < 5; ++k) put (Core::json()["global"][k][0].toString(), a[k], b[k]);
}

void MorsoProcessor::stopRec() { if (rec == Rec::armed || rec == Rec::running) rec = Rec::stopping; timerCallback(); }

void MorsoProcessor::timerCallback()
{
    if (rec != Rec::stopping) return;
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> w;
    { const juce::SpinLock::ScopedLockType sl (writerLock); w = std::move (writer); }
    w.reset();   // svuota e chiude il file
    rec = recSamples > (juce::int64) (recRate * .1) ? Rec::ready : Rec::idle;
}

void MorsoProcessor::clearRec()
{
    reviewing = false;
    if (rec == Rec::running || rec == Rec::armed) { rec = Rec::stopping; timerCallback(); }
    if (recFile != juce::File()) recFile.deleteFile();
    recFile = juce::File(); rec = Rec::idle;
}

void MorsoProcessor::set (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
}

void MorsoProcessor::applyPreset (int i)
{
    auto q = Core::json()["presets"][i];
    set ("layout", (float) (int) q["layout"]); set ("mir", (float) (int) q["mir"]);
    for (int p = 0; p < q["p"].size(); ++p) for (int k = 0; k < 8; ++k) set (pid (p, k), (float) q["p"][p][k]);
    for (int k = 0; k < 5; ++k) set (Core::json()["global"][k][0].toString(), (float) q["g"][k]);
}

void MorsoProcessor::getStateInformation (juce::MemoryBlock& m) { apvts.state.setProperty ("palette", 2, nullptr);
    if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, m); }
void MorsoProcessor::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) 
        {
            auto t = juce::ValueTree::fromXml (*x);
            // progetti salvati con la beta 1 o 2: avevano altre nove palette, si passa alla piu' vicina
            if ((int) t.getProperty ("palette", 1) < 2)
            {
                static constexpr int to[] { 1, 2, 3, 1, 9, 5, 8, 11, 0 };
                for (int p = 0; p < 4; ++p) { auto c = t.getChildWithProperty ("id", pid (p, 2)); if (c.isValid()) c.setProperty ("value", to[juce::jlimit (0, 8, (int) c["value"])], nullptr); }
            }
            apvts.replaceState (t);
        }
}
juce::AudioProcessorEditor* MorsoProcessor::createEditor() { return new MorsoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MorsoProcessor(); }
