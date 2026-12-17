#pragma once
#include "Analyzer.h"
#include <juce_opengl/juce_opengl.h>
#include <map>

// Disegna una Scene con OpenGL 3.2 in HDR. Va usata solo dal thread OpenGL.
class Renderer
{
public:
    using Rects = std::vector<std::array<float, 4>>;
    using Dyns = std::array<PanelDyn, 4>;
    static Rects layoutRects (int layout, float w, float h);

    juce::String init();        // restituisce l'errore, vuoto se tutto bene
    std::atomic<bool> abort { false };   // chi chiude la finestra non aspetta la preparazione degli shader
    void release();
    // simSlot: ogni gruppo di pannelli ha il suo fluido (0 dal vivo, 4 export, 8+ miniature)
    void render (const Scene&, Dyns&, int simSlot, int w, int h, float quality, double time, unsigned int target);
    // come render(), ma legge il risultato come RGBA 8 bit, dal basso in alto
    const juce::uint8* renderToPixels (const Scene&, Dyns&, int simSlot, int w, int h, double time);
    void resetSim (int simSlot);
    void blitLast (int w, int h, unsigned int target);   // ricopia l'ultimo renderToPixels
    float jitter[2] { 0, 0 };       // usato solo se temporal e' falso
    bool temporal = true;           // ricostruzione temporale: dal vivo e nell'export veloce
    // export: la media dei sottofotogrammi si fa sulla GPU e la lettura non ferma il disegno
    void beginFrame (int w, int h);
    void addSubframe (const Scene&, Dyns&, int simSlot, int w, int h, double time, float weight);
    void endFrame();                                            // chiude a 8 bit, capovolto, e avvia la lettura
    bool takePixels (std::vector<juce::uint8>& dst, bool drain); // BGRA dall'alto in basso, appena pronto
    void dropPending() { pboHead = pboUsed = 0; }
    unsigned int lastTexture() const { return out.id; }   // l'ultimo renderToPixels, per mostrarlo
    int numModules() const { return ids.size(); }

private:
    struct Prog { unsigned int id = 0; std::map<juce::String, int> loc; int operator() (const char* n); };
    struct Tex { unsigned int id = 0; int w = 0, h = 0; };
    struct Hist { unsigned int t[3] { 0, 0, 0 }; int w = 0, h = 0; };
    const Hist& resolve (int slot, int unit, int w, int h);
    struct Sim { unsigned int a[2] { 0, 0 }, b[2] { 0, 0 }; };
    unsigned int compile (unsigned int type, const juce::String& src, juce::String& err);
    juce::String build (const juce::String& id);
    void resize (int unit, int w, int h);
    void aim (unsigned int tex, int w, int h);
    unsigned int makeSim (int size, float r, float g, float b, float a);
    unsigned int fluid (PanelDyn&, int slot);
    void setUniforms (Prog&, const PanelParams&, const PanelDyn&, int w, int h, float zoom, float light);
    void module (const PanelParams&, PanelDyn&, int slot, int unit, int w, int h, float zoom, float light);

    std::map<juce::String, Prog> progs;
    std::array<Tex, 5> tex;   // 4 pannelli + passaggio che ripulisce i bordi
    std::map<int, Sim> sims;
    std::map<int, Hist> hists;
    std::map<int, int> frames; float jit[2] { 0, 0 };
    Tex out;
    unsigned int heightMap = 0; juce::StringArray fieldIds;
    unsigned int vao = 0, vs = 0, fb = 0, outFb = 0;
    juce::StringArray ids, simIds;
    std::vector<juce::uint8> pixels;
    Tex acc, pack; unsigned int accFb = 0, packFb = 0, pbo[3] { 0, 0, 0 }, copyProg = 0; int pboHead = 0, pboUsed = 0, copyT = -1, copyF = -1, copyA = -1;
    void copyPass (unsigned int src, int w, int h, bool flip, float alphaOne);
};
