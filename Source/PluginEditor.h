#pragma once
#include "PluginProcessor.h"
#include "Imprint.h"
#include "MovWriter.h"
#include <deque>
#include "Screen.h"

#ifndef MORSO_VERSION
 #define MORSO_VERSION "sviluppo"
#endif

// Il palco: video, scia che esce dal taglio, striscia del brano. Tutto con OpenGL, in unita' di una tavola larga 1280.
class Stage : public juce::Component, public Screen::Client, private juce::Timer, public juce::SettableTooltipClient
{
public:
    explicit Stage (MorsoProcessor&);
    ~Stage() override;
    static constexpr int W = 1280, band = 540, stripY = 548, stripH = 62, H = 610;

    std::function<void (int)> onPick;                                    // riquadro scelto
    std::function<void()> onLeave;                                       // dal solo visualizer si torna ai comandi
    std::function<void (bool, juce::File, juce::String)> onExportDone;   // sul thread dei messaggi
    std::function<void (juce::Image)> onStill;                           // fotogramma o copertina pronti

    void startExport (const juce::File&, int w, int h, int fps, int subframes);
    void cancelExport() { cancel = true; }
    bool exporting() const { return busy; }
    float progress() const { return prog; }
    void askStill (int w, int h) { stillW = w; stillH = h; wantStill = true; }
    void askCover() { wantCover = true; }
    void rewrite() { wantWipe = true; }
    void markTake (bool start) { wantMark = start ? 1 : 2; }
    void clearTake() { wantMark = 3; }
    bool takeTexture (juce::Image& im) { const juce::ScopedLock l (shareLock); if (! crop.isValid()) return false; im = crop; crop = {}; return true; }
    juce::String diagnostics() const;
    juce::String error() const { const juce::ScopedLock l (shareLock); return err; }

    std::atomic<int> uiPanel { 0 };
    std::atomic<bool> onlyVideo { false };  // comandi chiusi: la finestra e' il visualizer
    bool trailOpen() const { return cut > 0; }
    std::atomic<double> clock { 0 };       // secondi mostrati accanto a "Riscrivi"
    std::atomic<bool> written { false };

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { over = false; moved = 0; }
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    struct Job
    {
        juce::File file; int w, h, fps, sub = 1, frame = 0, frames = 0; double rate = 48000; juce::AudioBuffer<float> audio; std::vector<float> mono;
        double monoRate = 48000; std::vector<MorsoProcessor::Snap> snaps; size_t si = 0;
        std::unique_ptr<MovWriter> mov; std::unique_ptr<Analyzer> an; std::array<PanelDyn, 4> dyn;
        // i JPEG si comprimono in parallelo e si scrivono in ordine
        struct Enc { juce::WaitableEvent done { true }; juce::MemoryBlock jpeg; std::vector<juce::uint8> px; int frame = 0; };
        int read = 0, written = 0; std::deque<std::shared_ptr<Enc>> queue; std::vector<std::vector<juce::uint8>> spare; juce::CriticalSection spareLock;
        std::unique_ptr<juce::ThreadPool> pool;
    };
    struct Look { Scene s; bool valid = false; };
    struct Label { unsigned int tex = 0; int w = 0, h = 0; juce::String text; };
    void screenOpened() override;
    void screenDraw (unsigned int target, int w, int h) override;
    void screenClosing() override;
    bool screenMustRun() const override { return busy; }
    double screenInterval() const override { return interval; }
    void timerCallback() override;
    void stepExport();
    void compose (const Scene&, double ms, bool silent, unsigned int videoTex);
    void makeStill (const Scene&);
    void makeCover();
    void makeLabel (const juce::String&);
    void finishExport (bool ok, const juce::String& why);
    void recall (float x);
    bool whole() const;
    float autoCut (const Scene&) const;                   // colonna da leggere quando il taglio e' chiuso
    juce::Rectangle<float> video (float opened) const;    // in unita' della tavola: al centro, o a destra quando la scia e' aperta
    float units() const { return (float) getWidth() / (float) W; }

    MorsoProcessor& proc;
    unsigned int target = 0; int tw = 16, th = 16; double cost = 0, lowSince = 0; std::atomic<double> interval { 16.6 };
    Renderer ren; bool ready = false;
    Quads quads; Trail trail; Canvas vid, cropC; Mosaic strip { 32, 1, 1600, 120, .7 }, art { 8, 8, 1600, 1600, .85 }; Label label;
    std::unique_ptr<Analyzer> an; double anRate = 0; std::array<PanelDyn, 4> dyn; std::vector<float> win;
    double last = 0, avg = 16, own = 0, mute = 0, cropAt = 0, intro = -1; float quality = .7f, smoothDt = 1.f / 60, shownCut = 0; std::atomic<float> side { 0 }; int frameNo = 0, lastStep = 0, cropKey = -1;
    double takeA = -1, takeB = -1;
    juce::String gpu; std::atomic<float> liveFps { 0 }, liveQ { 0 };
    juce::CriticalSection jobLock, shareLock; std::unique_ptr<Job> job; juce::String err; juce::Image crop; std::array<Look, 32> looks;
    std::atomic<bool> busy { false }, cancel { false }, wantStill { false }, wantCover { false }, wantWipe { false }, held { false }, over { false }, drag { false }; std::atomic<juce::uint32> moved { 0 }; std::atomic<int> wantMark { 0 }, stillW { 0 }, stillH { 0 };
    std::atomic<float> prog { 0 }, cut { 0 }; std::atomic<double> span { 16 };
    bool pressing = false; juce::uint32 pressAt = 0; float dragFrom = 0;
    std::unique_ptr<Screen> screen;      // ultimo: si chiude prima di tutto il resto
};

// Campioni a fette: un'immagine vera tagliata in tante parti quante sono le scelte
class Slices : public juce::Component
{
public:
    Slices (const juce::String& name, juce::StringArray items, const char* image, bool accordion);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.position.x); if (i >= 0 && e.position.y > 20 && onChange) onChange (i); }
    void mouseMove (const juce::MouseEvent& e) override { const int i = e.position.y > 20 ? at (e.position.x) : -1; if (i != hover) { hover = i; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void select (int i, const juce::String& t = {}) { if (i != sel || t != title) { sel = i; title = t; repaint(); } }
    std::function<void (int)> onChange;
private:
    juce::Rectangle<float> slice (int) const;
    int at (float x) const { for (int i = 0; i < items.size(); ++i) { auto r = slice (i); if (x >= r.getX() && x < r.getRight()) return i; } return -1; }
    juce::String name, title; juce::StringArray items; juce::Image img; bool accordion; int sel = -1, hover = -1;
};

// Scelte scritte: la parola attiva e' bianca e sottolineata
class Words : public juce::Component
{
public:
    Words (const juce::String& n, juce::StringArray i, float size = 18) : name (n), items (std::move (i)), h (size) { setTitle (n); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < items.size(); ++i) if (word (i).contains (e.position)) { if (onChange) onChange (i); return; } }
    void select (int i) { if (i != sel) { sel = i; repaint(); } }
    float width() const;
    std::function<void (int)> onChange;
private:
    juce::Rectangle<float> word (int) const;
    juce::String name; juce::StringArray items; float h; int sel = -1;
};

// Un valore e' un pezzo di scia tagliato alla misura
class CutValue : public juce::Slider
{
public:
    CutValue (const juce::String& n, int i, double def) : label (n), index (i) { setSliderStyle (LinearHorizontal); setTextBoxStyle (NoTextBox, true, 0, 0); setSliderSnapsToMousePosition (false); setDoubleClickReturnValue (true, def); setTitle (n); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
    void paint (juce::Graphics&) override;
    static juce::Image texture;
private:
    juce::String label; int index;
};

struct Press : juce::Button
{
    Press (const juce::String& t, float s = 16) : Button (t), size (s) { setButtonText (t); }
    void paintButton (juce::Graphics&, bool, bool) override;
    float size; juce::Colour bg { 0xff2a2a2a }, fg { 0xffffffff }; juce::String small; bool link = false;
};

class Controls : public juce::Component
{
public:
    Controls (MorsoProcessor&, Stage&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setPanel (int);
    void sync();
    static constexpr int W = 1280, H = 250;
    Press rec { "Registra", 28 }, review { "Rivedi", 18 }, redo { "Rifai", 18 }, save { "Esporta", 18 }, close { "Chiudi", 18 }, still { "Salva un fotogramma" }, cover { "Copertina del brano" }, report { "Segnala" }, again { "Riscrivi" }, size { "100%" }, only { "Solo visualizer" };
    juce::String status, time;
    void showTab (int);
private:
    using Att = juce::AudioProcessorValueTreeState::SliderAttachment;
    juce::String id (const char* k) const { return "p" + juce::String (panel + 1) + "_" + k; }
    MorsoProcessor& proc; Stage& stage; int panel = 0, tab = 0;
    Slices forms, mats, lights, scenes; Words srcs, layouts, drifts, mirs, bgs, fmts, res, fps, rq;
    juce::OwnedArray<CutValue> pv, gv; std::vector<std::unique_ptr<Att>> pa, ga;
    std::vector<std::vector<juce::Component*>> tabs; int preset = -1; Scene presetScene;
    juce::Rectangle<float> tabArea (int) const; void mouseDown (const juce::MouseEvent&) override;
};

class MorsoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MorsoEditor (MorsoProcessor&);
    ~MorsoEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0b0b0b)); }
    void resized() override;
    void exportTo (const juce::File&);
    Stage stage; Controls controls;
private:
    void timerCallback() override;
    void recClicked();
    void chooseSize();
    void setCompact (bool);
    void applyMode();
    double compactAspect() const;
    void say (const juce::String& t, int ms = 8000) { note = t; noteUntil = juce::Time::getMillisecondCounter() + (juce::uint32) ms; }
    void savePng (const juce::Image&);
    static constexpr int W = 1280, H = 860; float k = 1;
    MorsoProcessor& proc; juce::LookAndFeel_V4 look;
    std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this };
    juce::String note, stillName; juce::uint32 noteUntil = 0, reviewAt = 0; bool compact = false, switching = false; double lockedAspect = 0;
};
