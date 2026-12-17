// Prova end-to-end: suona un WAV nel plugin, registra, esporta un video e verifica che l'audio non cambi.
#include "../Source/PluginEditor.h"
#if JUCE_MAC
void* hostOpen (int, int); void hostMove (int, int);
#else
static void* hostOpen (int, int) { return nullptr; } static void hostMove (int, int) {}
#endif
// trasporto finto, come quello di una DAW
struct Head : juce::AudioPlayHead { double t = 0; bool run = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setTimeInSeconds (t); i.setIsPlaying (run); return i; } };
struct App : juce::JUCEApplication, juce::Timer
{
    const juce::String getApplicationName() override { return "MorsoTest"; }
    const juce::String getApplicationVersion() override { return "1"; }
    Head head; std::unique_ptr<MorsoProcessor> p; std::unique_ptr<MorsoEditor> e; juce::AudioBuffer<float> a; int pos = 0, phase = 0, tick = 0; double sr = 44100; juce::File out; float maxDiff = 0; bool inside = false, args2 = false, asked = false; double secs = 5, t0ex = 0;
    void initialise (const juce::String&) override
    {
        auto args = getCommandLineParameterArray(); juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (args[0]))); out = juce::File (args[1]); sr = r->sampleRate;
        a.setSize (2, (int) r->lengthInSamples); r->read (&a, 0, a.getNumSamples(), 0, true, true);
        p = std::make_unique<MorsoProcessor>(); p->setPlayConfigDetails (2, 2, sr, 512); p->prepareToPlay (sr, 512); if (! juce::SystemStats::getEnvironmentVariable ("NOHEAD", {}).isNotEmpty()) p->setPlayHead (&head);
        p->applyPreset (args[2].getIntValue()); auto ev = [] (const char* n) { return (float) juce::SystemStats::getEnvironmentVariable (n, "0").getIntValue(); }; p->set ("fps", ev ("FPS")); p->set ("res", ev ("RES")); p->set ("rq", args.size() > 5 ? 1.f : 0.f); if (args.size() > 3) p->set ("fmt", (float) args[3].getIntValue());
        juce::MemoryBlock st; p->getStateInformation (st); p->set ("layout", 0); p->setStateInformation (st.getData(), (int) st.getSize());
        e.reset (static_cast<MorsoEditor*> (p->createEditor())); inside = juce::SystemStats::getEnvironmentVariable ("DENTRO", {}).isNotEmpty(); e->addToDesktop (0, inside ? hostOpen (1280 * 6 / 10, 860 * 6 / 10) : nullptr); e->setTopLeftPosition (0, 0); e->setVisible (true); if (auto z = juce::SystemStats::getEnvironmentVariable ("ZOOM", {}).getIntValue()) e->setSize (1280 * z / 100, 860 * z / 100);
        args2 = args.size() > 4 && args[4] == "long"; if (args.size() > 4 && ! args2) secs = args[4].getDoubleValue(); if (! args2) p->startRec(); startTimer (20);
    }
    void timerCallback() override
    {
        // APRI: apre, ridimensiona e chiude la finestra tante volte, come succede lavorando in una DAW
        static int cycles = juce::SystemStats::getEnvironmentVariable ("APRI", "0").getIntValue(), step = 0;
        if (cycles > 0)
        {
            if (++step % 25 == 12) e->setSize (1280 * (60 + step % 40) / 100, 860 * (60 + step % 40) / 100);
            if (step % 25 == 0)
            {
                const double a0 = juce::Time::getMillisecondCounterHiRes(); auto* box = inside ? e->getPeer()->getNativeHandle() : nullptr; juce::ignoreUnused (box); e.reset(); const double shut = juce::Time::getMillisecondCounterHiRes() - a0;
                e.reset (static_cast<MorsoEditor*> (p->createEditor())); e->addToDesktop (0, inside ? hostOpen (768, 516) : nullptr); e->setVisible (true);
                std::cout << "chiusa in " << shut << " ms, rimangono " << cycles - 1 << " err[" << e->stage.error() << "]" << std::endl; if (--cycles == 0) { std::cout << "APERTURE OK" << std::endl; quit(); return; }
            }
        }
        // MUOVI: sposta la finestra di continuo e misura quanto aspetta il thread dei messaggi, cioe' l'interfaccia della DAW
        static const bool moving = juce::SystemStats::getEnvironmentVariable ("MUOVI", {}).isNotEmpty();
        if (moving)
        {
            static int n = -60, round = 0; static double worst = 0, sum = 0, t0 = 0, gap = 0, lastT = 0; const double a0 = juce::Time::getMillisecondCounterHiRes(); if (n == 0) { worst = sum = gap = 0; t0 = a0; } if (n > 0) gap = std::max (gap, a0 - lastT); lastT = a0; ++n;
            if (n > 0 && round > 0) { { const int mx = 60 + (int) (50 * std::sin (n * .13)), my = 60 + (int) (30 * std::cos (n * .09)); if (inside) hostMove (mx, my); else e->setTopLeftPosition (mx, my); } const double d = juce::Time::getMillisecondCounterHiRes() - a0; worst = std::max (worst, d); sum += d; }
            if (n == 150) { std::cout << (round > 0 ? "IN MOVIMENTO" : "FERMA") << ": attesa media " << sum / n << " ms, peggiore " << worst << " ms, buco piu lungo " << gap << " ms, 150 passi in " << a0 - t0 << " ms (ideale 3000), video " << e->stage.diagnostics().fromFirstOccurrenceOf ("Fluidita: ", false, false).upToFirstOccurrenceOf ("\n", false, false).trim() << std::endl; n = -10; ++round; }
        }
        if (phase == 0)
        {
            for (int b = 0; b < 2; ++b) { juce::AudioBuffer<float> x (2, 512); juce::MidiBuffer m; for (int c = 0; c < 2; ++c) x.copyFrom (c, 0, a, c, pos, 512); head.t = pos / sr; p->processBlock (x, m); for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) maxDiff = std::max (maxDiff, std::abs (x.getSample (c, i) - a.getSample (c, pos + i))); pos += 512; }
            if (pos > 132300 && ! getenv ("NOAUTO")) p->set ("p1_pal", 2);                       // automazione a 3 secondi
            if (args2 && pos > a.getNumSamples() - 2048) pos = 0;   // "tieni": solo finestra, per le schermate
            if (! args2 && pos > sr * secs) { p->stopRec(); phase = 1; std::cout << e->stage.diagnostics() << "\naudio diff " << maxDiff << " rec " << p->recSamples << " snaps " << p->snaps.size() << " err[" << e->stage.error() << "]\n"; }
        }
        else if (phase == 1 && ! asked)
        {
            asked = true;   // STILL: salva fotogramma e copertina; poi un progetto della beta 2 deve ritrovare la palette giusta
            auto keep = [this] (const char* n) { return [this, n] (juce::Image im) { std::cout << n << " " << im.getWidth() << "x" << im.getHeight() << "\n"; auto f = out.getSiblingFile (n); f.deleteFile(); if (im.isValid()) { juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); } }; };
            e->stage.onStill = [this, keep] (juce::Image im) { keep ("fotogramma.png") (im); e->stage.onStill = keep ("copertina.png"); e->stage.askCover(); }; e->stage.askStill (1920, 1080);
            MorsoProcessor q; juce::XmlElement x ("Morso"); auto* c = x.createNewChildElement ("PARAM"); c->setAttribute ("id", "p1_pal"); c->setAttribute ("value", 7); juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (x, m); q.setStateInformation (m.getData(), (int) m.getSize()); std::cout << "beta 2 Bianco -> " << Core::names ("palettes")[q.choice ("p1_pal")] << "\n";
        }
        else if (phase == 1 && ++tick > 260) { auto prev = e->stage.onExportDone; e->stage.onExportDone = [this] (bool ok, juce::File f, juce::String w) { std::cout << "tempo " << (juce::Time::getMillisecondCounterHiRes() - t0ex) / 1000 << " s\n" << "export " << ok << " " << f.getSize() << " " << w << "\n"; phase = 3; tick = 0; }; t0ex = juce::Time::getMillisecondCounterHiRes(); e->exportTo (out); phase = 2; }
        else if (phase == 3 && ++tick > 100) quit();
    }
    void shutdown() override { stopTimer(); e.reset(); p.reset(); }
};
START_JUCE_APPLICATION (App)
