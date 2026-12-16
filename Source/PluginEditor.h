#pragma once
#include "PluginProcessor.h"
#include "Renderer.h"
#include "MovWriter.h"

// Finestra OpenGL: disegna dal vivo oppure esporta il video della registrazione.
#ifndef MORSO_VERSION
 #define MORSO_VERSION "sviluppo"
#endif

class Stage : public juce::Component, private juce::OpenGLRenderer
{
public:
    explicit Stage (MorsoProcessor&);
    ~Stage() override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int)> onPick;
    std::function<void (bool, juce::File, juce::String)> onExportDone;   // sul thread dei messaggi

    void startExport (const juce::File&, int w, int h, int fps, int subframes);
    void cancelExport() { cancel = true; }
    bool exporting() const { return busy; }
    float progress() const { return prog; }
    // per l'interfaccia: colpo, livelli e miniature vive
    std::atomic<float> hit { 0 }, meter[4] {};
    std::atomic<int> uiPanel { 0 };
    bool takeThumb (int& index, juce::Image& img) { const juce::ScopedLock l (thumbLock); if (thumbIdx < 0) return false; index = thumbIdx; img = thumbImg.createCopy(); thumbIdx = -1; return true; }
    static constexpr int thumbSize = 144;
    juce::String diagnostics() const;
    juce::String error() const { const juce::ScopedLock l (errLock); return err; }

private:
    struct Job
    {
        juce::File file; int w, h, fps, sub = 1, frame = 0, frames = 0; double rate = 48000; juce::AudioBuffer<float> audio; std::vector<float> mono;
        double monoRate = 48000; std::vector<MorsoProcessor::Snap> snaps; size_t si = 0;
        std::unique_ptr<MovWriter> mov; std::unique_ptr<Analyzer> an; std::array<PanelDyn, 4> dyn; juce::Image img; std::vector<juce::uint32> sum;
    };
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    void stepExport();
    void drawThumb (const Scene&, float dt);
    void finishExport (bool ok, const juce::String& why);

    MorsoProcessor& proc;
    juce::OpenGLContext gl;
    Renderer ren; bool ready = false;
    std::unique_ptr<Analyzer> an; double anRate = 0; std::array<PanelDyn, 4> dyn; std::vector<float> win;
    juce::CriticalSection thumbLock; juce::Image thumbImg; int thumbIdx = -1, thumbNext = 0; std::vector<PanelDyn> thumbDyn;
    double last = 0, avg = 16; float quality = .8f, ceiling = 1.4f, smoothDt = 1.f / 60; int frameNo = 0, lastStep = 0;
    juce::String gpu; std::atomic<float> liveFps { 0 }, liveQ { 0 };
    juce::CriticalSection jobLock, errLock; std::unique_ptr<Job> job; juce::String err;
    std::atomic<bool> busy { false }, cancel { false }; std::atomic<float> prog { 0 };
};

struct Look : juce::LookAndFeel_V4
{
    Look();
    juce::Typeface::Ptr logo;
};

// Una scelta tra piu' voci, disegnata come segmenti, miniature o tavolozze.
class Picker : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Style { segments, chips, tiles, swatches };
    Picker (Style s, juce::StringArray i, int cols) : style (s), items (std::move (i)), columns (cols) { setTitle ("Scelta"); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void select (int i) { if (sel != i) { sel = i; repaint(); } }
    void setItems (juce::StringArray i, int cols) { items = std::move (i); columns = cols; repaint(); }
    std::function<void (int)> onChange;
    juce::Array<juce::Image> images;
    int sel = -1; std::array<float, 4> meters {}; bool showMeters = false;
private:
    juce::Rectangle<float> cell (int) const;
    Style style; juce::StringArray items; int columns;
};

class Fader : public juce::Slider
{
public:
    explicit Fader (const juce::String& n) : label (n) { setSliderStyle (LinearHorizontal); setTextBoxStyle (NoTextBox, true, 0, 0); setSliderSnapsToMousePosition (false); setTitle (n); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
    void paint (juce::Graphics&) override;
private:
    juce::String label;
};

class Controls : public juce::Component
{
public:
    Controls (MorsoProcessor&, Stage&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setPanel (int);
    void sync();
    void animate();
    static constexpr int W = 430, H = 944;
private:
    using Att = juce::AudioProcessorValueTreeState::SliderAttachment;
    juce::String id (const char* k) const { return "p" + juce::String (panel + 1) + "_" + k; }
    MorsoProcessor& proc; Stage& stage; int panel = 0;
    Picker presets, layouts, tabs, mods, srcs, pals, mats, fmts, bgs, mirs, res, fps, rq;
    juce::OwnedArray<Fader> pf, gf; std::vector<std::unique_ptr<Att>> pa, ga;
    int rule = 0; std::vector<std::pair<juce::String, juce::Rectangle<int>>> heads;
};

class MorsoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MorsoEditor (MorsoProcessor&);
    ~MorsoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void exportTo (const juce::File&);
    Stage stage;
    juce::String status;
private:
    void timerCallback() override;
    void paintLogo (juce::Graphics&);
    void recClicked();
    void chooseSize();
    void repaintHead() { repaint ((head.expanded (20, 9).toFloat() * k).getSmallestIntegerContainer()); }
    static constexpr int W = 1280, H = 860; float k = 1;
    MorsoProcessor& proc; Look look; Controls controls;
    struct Btn : juce::Button { Btn() : Button ({}) {} void paintButton (juce::Graphics&, bool, bool) override; juce::Colour bg, fg; bool dot = false; } rec, full, report, size;
    std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this };
    juce::Rectangle<int> well, head, statusArea; float pulse = 0; bool onlyStage = false; int fmt = -1; juce::uint32 statusUntil = 0;
};
