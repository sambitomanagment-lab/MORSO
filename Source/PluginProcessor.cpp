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
    return L;
}

MorsoProcessor::MorsoProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Morso", layout())
{
    for (auto& r : ring) r.store (0);
    for (int p = 0; p < 4; ++p) for (int k = 0; k < 8; ++k) raw[p].v[k] = apvts.getRawParameterValue (pid (p, k));
    rawLayout = apvts.getRawParameterValue ("layout"); rawBg = apvts.getRawParameterValue ("bg"); rawMir = apvts.getRawParameterValue ("mir");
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
    Scene s; s.layout = i (rawLayout); s.bg = i (rawBg); s.mir = i (rawMir);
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
    // L'audio passa intatto: qui si legge soltanto.
    const int n = buf.getNumSamples(), ch = getTotalNumInputChannels();
    if (n == 0 || ch == 0) return;
    const float* l = buf.getReadPointer (0); const float* r = buf.getReadPointer (ch > 1 ? 1 : 0);
    auto w = ringPos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        dacc += (l[i] + r[i]) * .5f;
        if (++dk >= decim) { ring[w++ % ringSize].store (dacc / (float) decim, std::memory_order_relaxed); dacc = 0; dk = 0; }
    }
    ringPos.store (w, std::memory_order_release);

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

void MorsoProcessor::getStateInformation (juce::MemoryBlock& m) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, m); }
void MorsoProcessor::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*x));
}
juce::AudioProcessorEditor* MorsoProcessor::createEditor() { return new MorsoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MorsoProcessor(); }
