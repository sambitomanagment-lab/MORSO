#include "PluginEditor.h"
using namespace juce;

namespace col { const Colour bg (0xff0b0b0b), white (0xffffffff), soft (0xffb4b4b4), idle (0xff9c9c9c), dark (0xff232323), red (0xffff3b2b); }
static Typeface::Ptr loadFace (const char* file) { int n = 0; auto* d = Core::data (file, n); return d != nullptr ? Typeface::createSystemTypefaceFor (d, (size_t) n) : nullptr; }
struct Faces : DeletedAtShutdown
{
    Typeface::Ptr text = loadFace ("text.ttf"), bold = loadFace ("bold.ttf"), logo = loadFace ("logo.ttf");
    ~Faces() override { clearSingletonInstance(); }
    JUCE_DECLARE_SINGLETON_INLINE (Faces, false)
};
// altezza in "px" come nella demo: JUCE misura la riga intera, il carattere ne occupa circa tre quarti
static Font plain (float px) { return Font (FontOptions (Faces::getInstance()->text).withPointHeight (px)); }
static Font bold (float px) { return Font (FontOptions (Faces::getInstance()->bold).withPointHeight (px)); }
static float wide (const Font& f, const String& s) { return GlyphArrangement::getStringWidth (f, s); }
static Image picture (const char* file) { int n = 0; auto* d = Core::data (file, n); return d != nullptr ? ImageFileFormat::loadFrom (d, (size_t) n) : Image(); }
static String mmss (double s) { const int t = jmax (0, (int) s); return String (t / 60) + ":" + String (t % 60).paddedLeft ('0', 2); }
static float aspect (int fmt) { auto f = Core::json()["formats"][fmt]; return (float) f[1] / (float) f[2]; }

//==============================================================================
Stage::Stage (MorsoProcessor& p) : proc (p), win (Analyzer::N)
{
    for (int i = 0; i < 4; ++i) dyn[(size_t) i] = PanelDyn (i);
    setOpaque (true); setTitle ("Video e striscia del brano"); setRepaintsOnMouseActivity (false);
    // si apre sempre con il video intero e la scia chiusa: e' chi usa MORSO a tirarla fuori
    cut = jlimit (0.f, .97f, (float) proc.apvts.state.getProperty ("scia", 0.f)); side = cut > 0 ? 1.f : 0.f;
    screen = std::make_unique<Screen> (*this, *this); startTimerHz (30);
}
Stage::~Stage() { stopTimer(); ren.abort = true; screen.reset(); }

bool Stage::whole() const { using R = MorsoProcessor::Rec; return held || proc.rec == R::armed || proc.rec == R::running || proc.reviewing || busy; }

// Da dove esce la scia: bordo del video per le forme a tutto campo, centro per quelle isolate, dentro i riquadri se sono piu' di uno
float Stage::autoCut (const Scene& s) const
{
    if (s.layout > 0)
    {
        const float a = aspect (proc.choice ("fmt")), w = a, h = 1, m = jmin (w, h); float x = 1;
        for (auto& r : Renderer::layoutRects (s.layout, w, h)) x = jmin (x, (1 + r[0] / (w / m)) / 2);
        return x;
    }
    const int m = s.p[0].mod; return m == 0 || m == 1 || m == 2 || m == 6 || m == 8 ? .5f : 0.f;
}

Rectangle<float> Stage::video (float opened) const
{
    const float a = aspect (proc.choice ("fmt"));
    if (onlyVideo && cut <= 0) { const float h = (float) getHeight() / units(), w = jmin ((float) W, h * a); return Rectangle<float> (w, w / a).withCentre ({ W / 2.f, h / 2 }); }
    return { (W - band * a) * (.5f + .5f * opened), 0, band * a, band };
}

void Stage::timerCallback()
{
    if (pressing && ! held && Time::getMillisecondCounter() - pressAt > 170) held = true;
}
void Stage::mouseMove (const MouseEvent& e)
{
    const auto p = e.position / units(); const auto v = video (side); const bool near = ! onlyVideo && ! whole() && p.y < band && std::abs (p.x - (v.getX() + cut * v.getWidth())) < 22;
    moved = Time::getMillisecondCounter(); over = near; setMouseCursor (near ? MouseCursor::LeftRightResizeCursor : p.y > stripY && ! onlyVideo ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}
void Stage::mouseDown (const MouseEvent& e)
{
    if (onlyVideo) { if (e.position.y > (float) getHeight() - 44 && std::abs (e.position.x - (float) getWidth() / 2) < 70 && onLeave) onLeave(); return; }
    const auto p = e.position / units(); mouseMove (e);
    if (p.y >= stripY) { recall (p.x / W); return; }
    if (over) { drag = true; dragFrom = cut; return; }
    pressing = true; pressAt = Time::getMillisecondCounter();
}
void Stage::mouseDrag (const MouseEvent& e)
{
    if (drag) { const float c = dragFrom + (float) e.getDistanceFromDragStartX() / units() / video (1).getWidth(); cut = c < .012f ? 0.f : jmin (.97f, c); }
    else if (! pressing && e.position.y / units() >= stripY) recall (e.position.x / units() / W);
}
void Stage::mouseUp (const MouseEvent& e)
{
    if (drag) { drag = false; proc.apvts.state.setProperty ("scia", cut.load(), nullptr); }
    if (pressing && ! held)
    {
        const auto v = video (side); const auto p = e.position / units(); const float ms = jmin (v.getWidth(), v.getHeight()), x = 2 * (p.x - v.getCentreX()) / ms, y = -2 * (p.y - v.getCentreY()) / ms;
        auto R = Renderer::layoutRects (proc.scene().layout, v.getWidth(), v.getHeight());
        for (size_t i = 0; i < R.size(); ++i) if (std::abs (x - R[i][0]) < R[i][2] && std::abs (y - R[i][1]) < R[i][3]) { if (onPick) onPick ((int) i); break; }
    }
    pressing = false; held = false;
}
void Stage::mouseDoubleClick (const MouseEvent& e) { if (onlyVideo) { if (onLeave) onLeave(); return; } mouseMove (e); if (over) { cut = 0; proc.apvts.state.setProperty ("scia", 0.f, nullptr); } }

void Stage::recall (float x)
{
    if (proc.rec == MorsoProcessor::Rec::running || proc.rec == MorsoProcessor::Rec::armed || proc.reviewing) return;
    Look l; { const ScopedLock sl (shareLock); l = looks[(size_t) jlimit (0, 31, (int) (x * 32))]; }
    if (l.valid) proc.applyScene (l.s);
}

void Stage::screenOpened()
{
    {
        auto str = [] (unsigned int n) { auto* p = juce::gl::glGetString (n); return p != nullptr ? String::fromUTF8 ((const char*) p) : String(); };
        const ScopedLock l (shareLock); gpu = str (juce::gl::GL_RENDERER) + ", " + str (juce::gl::GL_VERSION);
    }
    auto e = ren.init(); if (e.isEmpty()) e = quads.init();
    ready = e.isEmpty(); last = Time::getMillisecondCounterHiRes();
    if (ready) { trail.init(); strip.init(); art.init(); cropC.size (240, 396); }
    else { const ScopedLock l (shareLock); err = e; DBG (e); }
}

String Stage::diagnostics() const
{
    const ScopedLock l (shareLock);
    String s; s << "MORSO " MORSO_VERSION << newLine << "DAW: " << PluginHostType().getHostDescription() << " (" << AudioProcessor::getWrapperTypeDescription (proc.wrapperType) << ")" << newLine
      << "Sistema: " << SystemStats::getOperatingSystemName() << ", " << SystemStats::getCpuModel() << ", " << SystemStats::getMemorySizeInMegabytes() / 1024 << " GB" << newLine
      << "Grafica: " << gpu << newLine << "Fluidita: " << roundToInt (liveFps.load()) << " fps, qualita " << roundToInt (liveQ.load() * 100) << "%, " << getWidth() << "x" << getHeight() << newLine
      << "Audio: " << proc.getSampleRate() << " Hz, blocco " << proc.getBlockSize() << ", tempo DAW " << (proc.hostTime.load() < 0 ? String ("assente") : String (proc.hostTime.load(), 1)) << newLine << "Scena: ";
    const auto c = proc.scene(); for (int i = 0; i <= c.layout; ++i) { auto& p = c.p[(size_t) i]; s << (i ? " | " : "") << Core::names ("modules", 1)[p.mod] << "/" << Core::names ("materials")[p.mat] << "/" << Core::names ("palettes")[p.pal]; }
    if (err.isNotEmpty()) s << newLine << "Errore: " << err;
    return s;
}

void Stage::screenClosing()
{
    if (busy) finishExport (false, "Esportazione interrotta");
    ren.release(); quads.release(); trail.c.release(); vid.release(); cropC.release(); strip.release(); art.release(); if (label.tex != 0) juce::gl::glDeleteTextures (1, &label.tex); label = {}; ready = false;
}

void Stage::screenDraw (unsigned int fb, int fw, int fh)
{
    target = fb; tw = fw; th = fh;
    if (! ready) { using namespace juce::gl; glClearColor (.043f, .043f, .043f, 1); glClear (GL_COLOR_BUFFER_BIT); return; }
    if (busy) { stepExport(); return; }
    const double now = Time::getMillisecondCounterHiRes(), ms = now - last; last = now;
    const float dt = (float) jlimit (0.0, .05, ms / 1000);
    avg += (ms - avg) * .05; liveFps = (float) (1000 / jmax (1.0, avg)); liveQ = quality; smoothDt += (dt - smoothDt) * .25f; ++frameNo;
    if (an == nullptr || ! approximatelyEqual (anRate, proc.analysisRate())) { anRate = proc.analysisRate(); an = std::make_unique<Analyzer> (anRate); }
    const auto s = proc.shown();
    proc.latest (win.data()); an->process (win.data(), smoothDt, s.gain);
    for (size_t i = 0; i < 4; ++i) dyn[i].step (*an, s.p[i], smoothDt);
    float peak = 0; for (auto v : win) peak = jmax (peak, std::abs (v));
    mute = peak < .0015f ? mute + ms : 0; const bool silent = mute > 700;
    const double px = (double) tw / W; const auto v = video (side);
    vid.size (jmax (16, roundToInt (v.getWidth() * px)), jmax (16, roundToInt (v.getHeight() * px)));
    ren.render (s, dyn, 0, vid.w, vid.h, quality, now / 1000, vid.fb);
    if (wantStill.exchange (false)) makeStill (s);
    if (wantCover.exchange (false)) makeCover();
    compose (s, ms, silent, vid.tex);

    // Quanto lavora davvero la scheda video. Si resta sotto mezzo fotogramma: il resto serve alla DAW e al sistema,
    // altrimenti basta spostare una finestra per vedere tutto andare a scatti.
    { using namespace juce::gl; if (auto f = glFenceSync (GL_SYNC_GPU_COMMANDS_COMPLETE, 0)) { glClientWaitSync (f, GL_SYNC_FLUSH_COMMANDS_BIT, 100000000); glDeleteSync (f); } }
    const double used = Time::getMillisecondCounterHiRes() - now; cost += (used - cost) * (used > cost ? .12 : .05);
    if (frameNo - lastStep > 45)
    {
        const float up = quality + .1f; const double next = cost * (up * up) / (quality * quality);
        if (cost > 8.5 && quality > .45f) { quality = jmax (.45f, quality - (cost > 13 ? .2f : .1f)); lastStep = frameNo; }
        else if (next < 7 && quality < 1.25f && frameNo - lastStep > 90) { quality = jmin (1.25f, up); lastStep = frameNo; }
        // se nemmeno al minimo ci sta, meglio 30 fotogrammi regolari che 60 a singhiozzo
        else if (quality <= .46f && cost > 13) { interval = 33.3; lastStep = frameNo; }
        else if (interval > 20 && cost < 8) { interval = 16.6; lastStep = frameNo; }
    }
}

// Attorno al video: scia, striscia, taglio. Il video arriva gia' finito.
void Stage::compose (const Scene& s, double ms, bool silent, unsigned int videoTex)
{
    const int fw = tw, fh = th; const float px = (float) fw / (float) W;
    auto U = [px] (float x, float y, float w, float h) { return Rectangle<float> (x * px, y * px, w * px, h * px); };
    // la scia si apre solo quando il taglio lascia il bordo: il video scivola a destra e le fa posto
    const float c = cut; const bool open = c > 0; if (! busy) side = jlimit (0.f, 1.f, side + ((open ? 1.f : 0.f) - side) * (float) (1 - std::exp (-jmin (ms, 50.0) * .012))); if (std::abs (side - (open ? 1.f : 0.f)) < .003f) side = open ? 1.f : 0.f;
    const auto v = video (side); const float u = jlimit (0.f, 1.f - 3.f / (float) jmax (4, vid.w), open ? c : autoCut (s));
    using R = MorsoProcessor::Rec; const auto st = proc.rec.load(); const bool running = st == R::running;

    if (! busy)
    {
        if (! silent && vid.w > 4) trail.step (quads, vid, u, ms);
        if (wantWipe.exchange (false)) { strip.wipe(); art.wipe(); own = 0; takeA = takeB = -1; const ScopedLock l (shareLock); for (auto& k : looks) k.valid = false; }
        const double host = proc.hostTime; if (host < 0 && ! silent) own += ms / 1000;
        const double t = host < 0 ? own : host; clock = t;
        if (! silent && ! proc.reviewing && (host < 0 || proc.hostPlaying) && vid.w > 4)
        {
            auto wrote = [&] (int i) { const ScopedLock l (shareLock); looks[(size_t) i] = { s, true }; };
            auto grew = [&] { const ScopedLock l (shareLock); std::array<Look, 32> n; for (size_t i = 0; i < 16; ++i) n[i] = looks[i * 2]; looks = n; };
            strip.step (quads, t, running, wrote, vid, u, grew); art.step (quads, t, running, [] (int) {}, vid, u, [] {});
        }
        span = strip.span; written = std::any_of (strip.done.begin(), strip.done.end(), [] (char d) { return d != 0; });
        if (const int m = wantMark.exchange (0)) { if (m == 1) { takeA = -1; takeB = -1; } if (m == 3) takeA = takeB = -1; }
        if (running) { if (takeA < 0) takeA = t; if (t < takeA) takeA = 0; takeB = jmax (takeB, t); }
        // trama dei valori: un pezzo di scia, aggiornato solo quando cambia la materia
        const int key = s.p[0].mod * 1000 + s.p[0].mat * 100 + s.p[0].pal; const double now = Time::getMillisecondCounterHiRes();
        if (key != cropKey && ! silent) { cropKey = key; cropAt = now + 2500; }
        if (cropAt > 0 && now > cropAt) { cropAt = 0; quads.into (cropC.fb, cropC.w, cropC.h); trail.show (quads, { 0, 0, (float) cropC.w, (float) cropC.h }, 300); auto im = cropC.read(); const ScopedLock l (shareLock); crop = im; }
        // la prima volta il taglio dice cosa fa, restando fermo al suo posto
        if (intro < 0) { auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Morso").getChildFile ("scia"); if (f.existsAsFile() || open) intro = 0; else { f.create(); intro = now + 8000; } }
        if (drag || (intro > 0 && now > intro)) intro = 0;
        if (drag) shownCut = c; else shownCut += ((whole() ? 0.f : c) - shownCut) * (float) (1 - std::exp (-jmin (ms, 50.0) * .011));
    }

    quads.into (target, fw, fh); quads.fill ({ 0, 0, (float) fw, (float) fh }, col::bg);
    const auto vr = U (v.getX(), v.getY(), v.getWidth(), v.getHeight());
    quads.image (videoTex, vr);
    const float x = v.getX() + (busy ? 0.f : shownCut) * v.getWidth();
    if (side > 0 && x > 1) trail.show (quads, U (x * (1 - side), 0, x * side, band), x * side);
    if (onlyVideo)
    {
        // il ritorno ai comandi si vede solo mentre il mouse si muove sulla finestra
        if (const auto m = moved.load(); m != 0 && Time::getMillisecondCounter() - m < 2200)
        {
            makeLabel ("Comandi"); const float d = (float) fw / (float) jmax (1, getWidth()), lw = (float) label.w / 2 * d;
            quads.image (label.tex, { ((float) fw - lw) / 2, (float) fh - 40 * d, lw, 30 * d }, 0, .5f, 1, 0);
        }
        juce::gl::glDisable (juce::gl::GL_BLEND); juce::gl::glUseProgram (0); juce::gl::glBindVertexArray (0); return;
    }
    if (s.layout > 0 && ! whole())
    {
        auto r = Renderer::layoutRects (s.layout, v.getWidth(), v.getHeight())[(size_t) jlimit (0, s.layout, uiPanel.load())]; const float m = jmin (v.getWidth(), v.getHeight()) / 2;
        quads.frame (U (v.getCentreX() + (r[0] - r[2]) * m - 5, v.getCentreY() - (r[1] + r[3]) * m - 5, r[2] * 2 * m + 10, r[3] * 2 * m + 10), 2 * px, col::white);
    }
    if (! whole())
    {
        const bool talk = silent || over || drag || intro > 0; const float lx = jlimit (12.f, W - 12.f, x);
        if (talk) quads.fill (U (lx - 1, 0, 2, band), col::white);
        makeLabel (silent ? "Nessun suono in ingresso" : intro > 0 ? "Trascina: esce la scia" : open ? "Taglio" : "Scia");
        const float lw = (float) label.w / 2, bx = jlimit (6.f, W - lw - 6, lx - lw / 2);
        if (talk) quads.image (label.tex, U (bx, band - 64, lw, 30), 0, .5f, 1, 0);
        quads.image (label.tex, U (lx - 10, band - 26, 20, 26), 0, 1, 40.f / (float) label.w, 68.f / 120.f);
    }
    quads.image (strip.c.tex, U (0, stripY, W, stripH));
    const double sp = strip.span; auto X = [&] (double t) { return (float) jlimit (0.0, 1.0, t / sp) * W; };
    if (takeA >= 0 && (running || st == R::ready)) quads.frame (U (X (takeA), stripY - 4, jmax (6.f, X (takeB) - X (takeA)), stripH + 8 - .5f), 3 * px, running ? col::red : col::white);
    if (! busy) quads.fill (U (X (clock) - 1.5f, stripY - 4, 3, stripH + 8), col::white);
    juce::gl::glDisable (juce::gl::GL_BLEND); juce::gl::glUseProgram (0); juce::gl::glBindVertexArray (0);
}

// Etichetta sopra e freccetta sotto, in un'immagine a doppia definizione
void Stage::makeLabel (const String& t)
{
    if (t == label.text) return; label.text = t;
    const auto f = bold (15); const int w = jmax (40, roundToInt (wide (f, t)) + 20) * 2, h = 120; Image im (Image::ARGB, w, h, true, SoftwareImageType());
    {
        Graphics g (im); g.addTransform (AffineTransform::scale (2)); g.setColour (col::white); g.fillRect (0, 0, w / 2, 30); g.setColour (col::bg); g.setFont (f); g.drawText (t, 0, 0, w / 2, 30, Justification::centred);
        Path p; p.startNewSubPath (10, 34); p.lineTo (20, 45); p.lineTo (20, 60); p.lineTo (0, 60); p.lineTo (0, 45); p.closeSubPath(); g.setColour (col::white); g.fillPath (p);
    }
    std::vector<uint8> px ((size_t) (w * h * 4)); { Image::BitmapData d (im, Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { auto* q = (const PixelARGB*) d.getPixelPointer (x, y); auto* o = &px[(size_t) (y * w + x) * 4]; o[0] = q->getRed(); o[1] = q->getGreen(); o[2] = q->getBlue(); o[3] = q->getAlpha(); } }
    using namespace juce::gl; if (label.tex == 0) glGenTextures (1, &label.tex); label.w = w; label.h = h; glBindTexture (GL_TEXTURE_2D, label.tex); glPixelStorei (GL_UNPACK_ALIGNMENT, 1); glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    for (auto p : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) glTexParameteri (GL_TEXTURE_2D, p, GL_LINEAR); for (auto p : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T }) glTexParameteri (GL_TEXTURE_2D, p, GL_CLAMP_TO_EDGE);
}

// Il fotogramma di adesso in HD o 4K vero: otto campioni per pixel, come il render Cinema
void Stage::makeStill (const Scene& s)
{
    const int w = stillW, h = stillH; std::vector<uint32> sum ((size_t) w * (size_t) h * 4); ren.temporal = false; auto d = dyn; const double t = Time::getMillisecondCounterHiRes() / 1000;
    static constexpr float jit[8][2] { { -.0625f, -.4375f }, { .0625f, .3125f }, { .3125f, -.1875f }, { -.4375f, .0625f }, { -.1875f, -.3125f }, { .4375f, .1875f }, { -.3125f, .4375f }, { .1875f, -.0625f } };
    for (auto& j : jit) { ren.jitter[0] = j[0]; ren.jitter[1] = j[1]; auto* p = ren.renderToPixels (s, d, 0, w, h, t); for (size_t i = 0; i < sum.size(); ++i) sum[i] += p[i]; }
    ren.jitter[0] = ren.jitter[1] = 0; ren.temporal = true;
    std::vector<uint8> px (sum.size()); for (size_t i = 0; i < px.size(); ++i) px[i] = (uint8) ((sum[i] + 4) / 8);
    auto im = Canvas::toImage (px.data(), w, h); last = Time::getMillisecondCounterHiRes();
    MessageManager::callAsync ([p = Component::SafePointer<Stage> (this), im] { if (p != nullptr && p->onStill) p->onStill (im); });
}

// La copertina prende solo le caselle scritte e riempie un quadrato
void Stage::makeCover()
{
    std::vector<int> ok; for (int i = 0; i < art.n(); ++i) if (art.done[(size_t) i]) ok.push_back (i);
    const int r = (int) std::sqrt ((double) ok.size()); Image im;
    if (r > 0)
    {
        auto all = art.c.read(); im = Image (Image::RGB, 1600, 1600, true, SoftwareImageType()); Graphics g (im); g.setImageResamplingQuality (Graphics::highResamplingQuality); const float a = 1600.f / (float) r;
        for (int k = 0; k < r * r; ++k) { auto c = art.cell (ok[(size_t) k * ok.size() / (size_t) (r * r)]).toNearestInt(); g.drawImage (all.getClippedImage (c), Rectangle<float> ((float) (k % r) * a, (float) (k / r) * a, a, a).getSmallestIntegerContainer().toFloat()); }
    }
    MessageManager::callAsync ([p = Component::SafePointer<Stage> (this), im] { if (p != nullptr && p->onStill) p->onStill (im); });
}

void Stage::startExport (const File& f, int w, int h, int fps, int sub)
{
    if (busy) return;
    auto j = std::make_unique<Job>(); j->file = f; j->w = w; j->h = h; j->fps = fps; j->sub = jmax (1, sub);
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (proc.recFile));
    auto fail = [this, f] (const String& m) { if (onExportDone) onExportDone (false, f, m); };
    if (r == nullptr) return fail ("Registrazione non trovata");
    j->rate = r->sampleRate; j->audio.setSize (2, (int) r->lengthInSamples); r->read (&j->audio, 0, (int) r->lengthInSamples, 0, true, true);
    const int d = jmax (1, roundToInt (j->rate / 48000)), n = j->audio.getNumSamples() / d; j->monoRate = j->rate / d; j->mono.resize ((size_t) n);
    for (int i = 0; i < n; ++i) { float a = 0; for (int k = 0; k < d; ++k) a += (j->audio.getSample (0, i * d + k) + j->audio.getSample (1, i * d + k)) * .5f; j->mono[(size_t) i] = a / (float) d; }
    j->frames = jmax (1, (int) std::ceil (j->audio.getNumSamples() / j->rate * fps)); j->snaps = proc.snaps;
    if (j->snaps.empty()) j->snaps.push_back ({ 0, proc.scene() });
    for (int i = 0; i < 4; ++i) j->dyn[(size_t) i] = PanelDyn (i);
    j->an = std::make_unique<Analyzer> (j->monoRate);
    j->mov = std::make_unique<MovWriter> (f, w, h, fps, roundToInt (j->rate));
    if (! j->mov->ok()) return fail ("Non posso scrivere in quella cartella");
    const ScopedLock l (jobLock); job = std::move (j); cancel = false; prog = 0; busy = true;
}

void Stage::stepExport()
{
    const auto until = Time::getMillisecondCounterHiRes() + 120;
    do
    {
        if (cancel) { finishExport (false, "Esportazione annullata"); return; }
        auto& j = *job;
        if (j.pool == nullptr)
        {
            const int n = jlimit (1, 8, SystemStats::getNumCpus() - 1);
            j.pool = std::make_unique<ThreadPool> (ThreadPoolOptions{}.withThreadName ("Morso JPEG").withNumberOfThreads (n));
        }
        if (j.frame < j.frames)
        {
            if (j.frame == 0) { ren.resetSim (4); ren.dropPending(); }
            ren.temporal = j.sub == 1;
            ren.beginFrame (j.w, j.h);
            // ogni fotogramma e' la media di piu' istanti con campionamento spostato: motion blur e bordi puliti
            for (int k = 0; k < j.sub; ++k)
            {
                // otturatore a 180 gradi: gli istanti coprono meta' fotogramma, il resto si recupera al giro dopo
                const double ta = ((double) j.frame + .5 * k / j.sub) / j.fps;
                const float dt = (float) ((k == 0 ? (j.sub > 1 ? .5 + .5 / j.sub : 1.) : .5 / j.sub) / j.fps);
                while (j.si + 1 < j.snaps.size() && (double) j.snaps[j.si + 1].pos <= ta * j.rate) ++j.si;
                const auto& s = j.snaps[j.si].s; const int end = (int) (ta * j.monoRate);
                for (int i = 0; i < Analyzer::N; ++i) { const int q = end - Analyzer::N + i; win[(size_t) i] = q >= 0 && q < (int) j.mono.size() ? j.mono[(size_t) q] : 0.f; }
                j.an->process (win.data(), dt, s.gain);
                for (size_t i = 0; i < 4; ++i) j.dyn[i].step (*j.an, s.p[i], dt);
                static constexpr float jit4[4][2] { { -.125f, -.375f }, { .375f, -.125f }, { -.375f, .125f }, { .125f, .375f } };
                static constexpr float jit2[2][2] { { -.25f, -.25f }, { .25f, .25f } };
                const float* o = j.sub == 2 ? jit2[k] : jit4[k % 4];
                ren.jitter[0] = j.sub > 1 ? o[0] : 0; ren.jitter[1] = j.sub > 1 ? o[1] : 0;
                ren.addSubframe (s, j.dyn, 4, j.w, j.h, (double) j.frame / j.fps, 1.f / (float) j.sub);
            }
            ren.jitter[0] = ren.jitter[1] = 0; ren.temporal = true;
            ren.endFrame(); ++j.frame;
        }
        // i pixel letti vanno ai thread che comprimono, i JPEG pronti si scrivono in ordine
        for (;;)
        {
            std::vector<uint8> buf; { const ScopedLock l (j.spareLock); if (! j.spare.empty()) { buf = std::move (j.spare.back()); j.spare.pop_back(); } }
            if (! ren.takePixels (buf, j.frame >= j.frames)) { const ScopedLock l (j.spareLock); j.spare.push_back (std::move (buf)); break; }
            auto e = std::make_shared<Job::Enc>(); e->px = std::move (buf); e->frame = j.read++;
            j.queue.push_back (e);
            j.pool->addJob ([e, w = j.w, h = j.h]
            {
                Image im (Image::RGB, w, h, false, SoftwareImageType());
                {
                    Image::BitmapData d (im, Image::BitmapData::writeOnly); const uint8* s = e->px.data();
                    for (int y = 0; y < h; ++y) { auto* l = d.getLinePointer (y); for (int x = 0; x < w; ++x, s += 4, l += d.pixelStride) ((PixelRGB*) l)->setARGB (255, s[2], s[1], s[0]); }
                }
                e->jpeg = MovWriter::encode (im); e->done.signal();
            });
        }
        const size_t most = (size_t) j.pool->getNumThreads() + 2;
        while (! j.queue.empty() && (j.queue.front()->done.wait (0) || j.queue.size() > most || j.frame >= j.frames))
        {
            auto e = j.queue.front(); e->done.wait (-1); j.queue.pop_front();
            const int a = (int) ((int64) e->frame * (int64) j.rate / j.fps), b = (int) ((int64) (e->frame + 1) * (int64) j.rate / j.fps);
            j.mov->addEncoded (e->jpeg, j.audio, a, b - a); ++j.written;
            { const ScopedLock l (j.spareLock); j.spare.push_back (std::move (e->px)); }
            if (! j.mov->ok()) { finishExport (false, "Disco pieno o cartella non scrivibile"); return; }
        }
        prog = (float) j.written / (float) j.frames;
        if (j.written >= j.frames) { const bool ok = j.mov->finish(); finishExport (ok, ok ? String() : String ("Errore in scrittura")); return; }
    }
    while (Time::getMillisecondCounterHiRes() < until);
    compose (proc.scene(), 0, true, ren.lastTexture());   // il fotogramma appena esportato, al posto del video dal vivo
}

void Stage::finishExport (bool ok, const String& why)
{
    std::unique_ptr<Job> j; { const ScopedLock l (jobLock); j = std::move (job); }
    const auto f = j->file; if (j->pool != nullptr) j->pool->removeAllJobs (true, 10000); ren.dropPending(); j.reset(); if (! ok) f.deleteFile();
    busy = false; last = Time::getMillisecondCounterHiRes();
    MessageManager::callAsync ([p = Component::SafePointer<Stage> (this), ok, f, why] { if (p != nullptr && p->onExportDone) p->onExportDone (ok, f, why); });
}

//==============================================================================
Slices::Slices (const String& n, StringArray i, const char* image, bool a) : name (n), items (std::move (i)), img (picture (image)), accordion (a) { setTitle (n); }
Rectangle<float> Slices::slice (int i) const
{
    const int n = items.size(); const float w = (float) getWidth(), top = 26, h = (float) getHeight() - top;
    if (! accordion || hover < 0) return { w * (float) i / (float) n, top, w / (float) n, h };
    float sum = 0, x = 0, me = 0; for (int k = 0; k < n; ++k) { const int d = std::abs (k - hover); const float g = d == 0 ? 4.f : d == 1 ? 2.2f : d == 2 ? 1.4f : 1.f; if (k < i) x += g; if (k == i) me = g; sum += g; }
    return { w * x / sum, top, w * me / sum, h };
}
void Slices::paint (Graphics& g)
{
    const int n = items.size(), sh = hover >= 0 ? hover : sel; const auto t = title.isEmpty() ? name : title;
    g.setFont (plain (16)); g.setColour (col::soft); g.drawText (t, 3, 0, getWidth(), 20, Justification::centredLeft); const float x = wide (plain (16), t) + 11;
    g.setFont (bold (16)); g.setColour (col::white); g.drawText (sh >= 0 ? items[sh] : "Tua", Rectangle<float> (x, 0, (float) getWidth() - x, 20), Justification::centredLeft);
    auto one = [&] (int i, Rectangle<float> r) { const int a = img.getWidth() * i / n, b = img.getWidth() * (i + 1) / n; g.drawImage (img.getClippedImage ({ a, 0, b - a, img.getHeight() }), r); };
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    for (int i = 0; i < n; ++i) { auto r = slice (i); const float l = std::round (r.getX()), e = std::round (r.getRight()); one (i, { jmax (3.f, l), r.getY() + 3, jmin ((float) getWidth() - 3, e) - jmax (3.f, l), r.getHeight() - 6 }); }
    if (sel >= 0) { auto r = slice (sel); r = { jmax (3.f, std::round (r.getX())), r.getY() - 3, 0, r.getHeight() - 6 }; r.setRight (jmin ((float) getWidth() - 3, std::round (slice (sel).getRight()))); g.setColour (col::white); g.fillRect (r.expanded (3)); one (sel, r); }
}

Rectangle<float> Words::word (int i) const { float x = 3; const auto f = bold (h); for (int k = 0; k < i; ++k) x += wide (f, items[k]) + h * .78f; return { x, 22, wide (f, items[i]) + h * .5f, 44 }; }
float Words::width() const { return jmax (word (items.size() - 1).getRight(), wide (plain (16), name) + 8); }
void Words::paint (Graphics& g)
{
    g.setFont (plain (16)); g.setColour (col::soft); g.drawText (name, 3, 0, getWidth(), 20, Justification::centredLeft); g.setFont (bold (h));
    for (int i = 0; i < items.size(); ++i) { auto r = word (i); g.setColour (i == sel ? col::white : col::idle); g.drawText (items[i], r.withWidth (r.getWidth() + 10), Justification::centredLeft); if (i == sel) g.fillRect (r.getX(), 58.f, wide (bold (h), items[i]), 3.f); }
}

Image CutValue::texture;
void CutValue::paint (Graphics& g)
{
    const float w = (float) getWidth(), v = (float) valueToProportionOfLength (getValue()), x = jlimit (0.f, w - 3, w * v), y = 26, h = 36;
    g.setFont (plain (16)); g.setColour (col::soft); g.drawText (label, 0, 0, getWidth(), 20, Justification::centredLeft); const float a = wide (plain (16), label) + 8; g.setFont (bold (16)); g.setColour (col::white); g.drawText (String (roundToInt (getValue() * 100)), Rectangle<float> (a, 0, 60, 20), Justification::centredLeft);
    g.setColour (col::dark); g.fillRect (0.f, y, w, h); g.setColour (Colour (isMouseOverOrDragging() ? 0xff3a3a3a : 0xff0b0b0b)); if (isMouseOverOrDragging()) { g.fillRect (0.f, y, w, h); g.setColour (col::bg); } g.fillRect (0.f, y, x, h);
    if (texture.isValid()) { Graphics::ScopedSaveState s (g); g.reduceClipRegion (Rectangle<float> (0, y, x, h).getSmallestIntegerContainer()); const int r = texture.getHeight() / 9; g.drawImage (texture.getClippedImage ({ 0, (index % 9) * r, texture.getWidth(), r }), { 0, y, w, h }); }
    g.setColour (col::white); g.fillRect (0.f, y + h - 5, x, 5.f); g.fillRect (x, y, 3.f, h);
}

void Press::paintButton (Graphics& g, bool overIt, bool)
{
    auto b = getLocalBounds().toFloat();
    if (! link) { g.setColour (overIt ? bg.interpolatedWith (bg.getBrightness() > .6f ? Colours::black : Colours::white, .14f) : bg); g.fillRect (b); }
    g.setColour (fg.withMultipliedAlpha (link && ! overIt ? .9f : 1.f)); g.setFont (bold (size));
    if (small.isNotEmpty()) { auto t = b.withSizeKeepingCentre (b.getWidth(), size * 1.2f + 26); g.drawText (getButtonText(), t.removeFromTop (size * 1.2f), Justification::centred); g.setFont (plain (15)); g.drawFittedText (small, t.toNearestInt(), Justification::centred, 1, .7f); }
    else g.drawFittedText (getButtonText(), b.toNearestInt().reduced (link ? 0 : 6, 0), Justification::centred, 1, .7f);
    if (link) { const float w = wide (bold (size), getButtonText()); g.fillRect (b.getCentreX() - w / 2, b.getCentreY() + size * .62f, w, 1.5f); }
}

//==============================================================================
static StringArray presetNames() { StringArray s; for (auto& p : *Core::json()["presets"].getArray()) s.add (p["name"].toString()); return s; }
static bool same (const Scene& a, const Scene& b) { return std::memcmp (&a, &b, sizeof (Scene)) == 0; }

Controls::Controls (MorsoProcessor& p, Stage& s) : proc (p), stage (s),
    forms ("Forma", Core::names ("modules", 1), "forma.jpg", false), mats ("Materiale", Core::names ("materials"), "mat.jpg", false), lights ("Luce", Core::names ("palettes"), "luce.jpg", true), scenes ("Scena pronta", presetNames(), "scene.jpg", false),
    srcs ("Ascolta", Core::names ("sources")), layouts ("Riquadri", Core::names ("layouts"), 17), drifts ("Si muovono", { "No", String::fromUTF8 ("S\xc3\xac") }, 17), mirs ("Specchio", { "No", "Asse", "Croce" }, 17), bgs ("Dietro ai riquadri", Core::names ("backgrounds"), 17),
    fmts ("Formato", Core::names ("formats")), res ("Risoluzione", { "HD", "4K" }), fps ("Fotogrammi al secondo", { "30", "60", "120" }), rq (String::fromUTF8 ("Qualit\xc3\xa0"), { "Veloce", "Cinema" })
{
    auto add = [this] (int t, Component& c) { if ((int) tabs.size() <= t) tabs.resize ((size_t) t + 1); tabs[(size_t) t].push_back (&c); addChildComponent (c); };
    for (auto* c : std::initializer_list<Component*> { &forms, &mats, &lights, &srcs }) add (0, *c);
    for (auto* c : std::initializer_list<Component*> { &scenes, &layouts, &drifts, &mirs, &bgs }) add (1, *c);
    for (auto* c : std::initializer_list<Component*> { &fmts, &res, &fps, &rq, &still, &cover, &report }) add (2, *c);
    for (auto* c : { &rec, &again, &size, &only }) addAndMakeVisible (c); for (auto* c : { &review, &redo, &save, &close }) addChildComponent (c);
    int n = 0; for (auto& e : *Core::json()["panel"].getArray()) add (0, *pv.add (new CutValue (e[1].toString(), n++, (double) e[2])));
    for (auto& e : *Core::json()["global"].getArray()) { auto* v = gv.add (new CutValue (e[1].toString(), n++, (double) e[2])); add (1, *v); ga.push_back (std::make_unique<Att> (proc.apvts, e[0].toString(), *v)); }
    auto bindP = [this] (auto& c, const char* q) { c.onChange = [this, q] (int i) { proc.set (id (q), (float) i); sync(); }; }; bindP (forms, "mod"); bindP (mats, "mat"); bindP (lights, "pal"); bindP (srcs, "src");
    auto bind = [this] (Words& c, const char* q) { c.onChange = [this, q] (int i) { proc.set (q, (float) i); sync(); }; }; bind (layouts, "layout"); bind (drifts, "drift"); bind (mirs, "mir"); bind (bgs, "bg"); bind (fmts, "fmt"); bind (res, "res"); bind (fps, "fps"); bind (rq, "rq");
    scenes.onChange = [this] (int i) { proc.applyPreset (i); preset = i; presetScene = proc.scene(); setPanel (0); };
    rec.bg = review.bg = col::white; rec.fg = review.fg = col::bg; again.link = size.link = only.link = true; only.setTooltip ("Chiude i comandi e lascia solo il video. Per riaprirli: doppio clic, o passa il mouse in basso");
    again.setTooltip ("Cancella la striscia e la scrive di nuovo"); size.setTooltip ("Grandezza della finestra"); report.setTooltip ("Copia i dati tecnici da incollare nel messaggio"); cover.setTooltip ("Il brano ascoltato finora, impaginato in un quadrato"); still.setTooltip ("Salva l'immagine di adesso, in HD o 4K");
    setPanel (0); showTab (0); setSize (W, H);
}

void Controls::showTab (int t) { tab = t; for (size_t i = 0; i < tabs.size(); ++i) for (auto* c : tabs[i]) c->setVisible ((int) i == t); repaint(); }

void Controls::setPanel (int i)
{
    panel = jlimit (0, proc.choice ("layout"), i); stage.uiPanel = panel; pa.clear();
    for (int k = 0; k < pv.size(); ++k) pa.push_back (std::make_unique<Att> (proc.apvts, id (Core::json()["panel"][k][0].toString().toRawUTF8()), *pv[k]));
    sync();
}

void Controls::sync()
{
    const int n = proc.choice ("layout"); if (panel > n) { setPanel (n); return; }
    if (preset >= 0 && ! same (proc.scene(), presetScene)) preset = -1;
    forms.select (proc.choice (id ("mod")), n > 0 ? "Riquadro " + String (panel + 1) + ": forma" : String()); mats.select (proc.choice (id ("mat"))); lights.select (proc.choice (id ("pal"))); srcs.select (proc.choice (id ("src")));
    scenes.select (preset); layouts.select (n); drifts.select (proc.choice ("drift")); drifts.setAlpha (n > 0 ? 1.f : .4f); mirs.select (proc.choice ("mir")); bgs.select (proc.choice ("bg")); fmts.select (proc.choice ("fmt")); res.select (proc.choice ("res")); fps.select (proc.choice ("fps")); rq.select (proc.choice ("rq"));
    Image t; if (stage.takeTexture (t)) { CutValue::texture = t; for (auto* v : pv) v->repaint(); for (auto* v : gv) v->repaint(); }
}

static const char* tabNames[] { "Materia", "Scena", "Video" };
Rectangle<float> Controls::tabArea (int i) const { float x = 240; for (int k = 0; k < i; ++k) x += wide (bold (18), tabNames[k]) + 24; return { x, 194, wide (bold (18), tabNames[i]), 44 }; }
void Controls::mouseDown (const MouseEvent& e) { for (int i = 0; i < 3; ++i) if (tabArea (i).expanded (12, 0).contains (e.position)) showTab (i); }

void Controls::paint (Graphics& g)
{
    GlyphArrangement ga; ga.addLineOfText (Font (FontOptions (Faces::getInstance()->logo).withHeight (40.f)), "MORSO", 0, 0); Path p; ga.createPath (p); auto b = p.getBounds(); g.setColour (col::white);
    g.fillPath (p, p.getTransformToScaleToFit ({ 24, 204, b.getWidth() * 22 / b.getHeight(), 22 }, true, Justification::left));
    g.setFont (bold (18)); for (int i = 0; i < 3; ++i) { auto r = tabArea (i); g.setColour (i == tab ? col::white : col::idle); g.drawText (tabNames[i], r.withWidth (r.getWidth() + 10), Justification::centredLeft); if (i == tab) g.fillRect (r.getX(), r.getBottom() - 3, r.getWidth(), 3.f); }
    g.setFont (plain (16)); g.setColour (col::white); g.drawFittedText (status, 616, 194, 404, 44, Justification::centredRight, 2, .7f);
    g.setColour (col::soft); g.drawText (time, 1036, 194, 54, 44, Justification::centredRight);
}

void Controls::resized()
{
    auto row = [] (int y, int h, std::initializer_list<std::pair<Component*, int>> l, int gap) { int x = 24; for (auto& [c, w] : l) { c->setBounds (x - 3, y, w + 6, h); x += w + gap; } };
    const int a = 14, b = 121;
    row (a, 100, { { &forms, 370 }, { &mats, 210 }, { &lights, 388 } }, 24);
    srcs.setBounds (21, b, 256, 68); for (int i = 0; i < pv.size(); ++i) pv[i]->setBounds (24 + 268 + i * 191, b, 173, 64);
    { int x = 24 + 280 + 20; scenes.setBounds (21, a, 286, 100); for (auto* w : { &layouts, &drifts, &mirs, &bgs }) { const int n = roundToInt (w->width()) + 10; w->setBounds (x, a, n, 68); x += n + 8; } }
    for (int i = 0; i < gv.size(); ++i) gv[i]->setBounds (24 + i * 207, b, 188, 64);
    row (a, 68, { { &fmts, 250 }, { &res, 150 }, { &fps, 240 }, { &rq, 200 } }, 30);
    { int x = 24; for (auto* c : { &still, &cover, &report }) { const int w = roundToInt (wide (bold (16), c->getButtonText())) + 34; c->setBounds (x, b + 4, w, 44); x += w + 12; } }
    rec.setBounds (1064, 18, 192, 152); { int y = 18; for (auto* c : { &review, &redo, &save, &close }) { c->setBounds (1064, y, 192, 35); y += 39; } }
    only.setBounds (470, 194, 124, 44); again.setBounds (1102, 194, 68, 44); size.setBounds (1186, 194, 50, 44);
}

//==============================================================================
MorsoEditor::MorsoEditor (MorsoProcessor& p) : AudioProcessorEditor (p), stage (p), controls (p, stage), proc (p)
{
    look.setColour (TooltipWindow::backgroundColourId, col::dark); look.setColour (TooltipWindow::textColourId, Colours::white); look.setColour (TooltipWindow::outlineColourId, col::dark); look.setDefaultSansSerifTypeface (Faces::getInstance()->text); setLookAndFeel (&look);
    addAndMakeVisible (stage); addAndMakeVisible (controls);
    stage.onPick = [this] (int i) { controls.setPanel (i); };
    stage.onLeave = [this] { setCompact (false); };
    stage.onStill = [this] (Image im) { if (im.isValid()) savePng (im); else say ("Ascolta un po' di brano, poi la copertina si riempie"); };
    stage.onExportDone = [this] (bool ok, File f, String why) { say (ok ? "Video salvato: " + f.getFileName() : why, 12000); if (ok) f.revealToUser(); };
    auto& c = controls;
    c.rec.onClick = [this] { recClicked(); };
    c.review.onClick = [this] { if (proc.reviewing) proc.stopReview(); else { proc.startReview(); reviewAt = Time::getMillisecondCounter(); } timerCallback(); };
    c.redo.onClick = [this] { stage.markTake (true); proc.startRec(); timerCallback(); };
    c.close.onClick = [this] { proc.clearRec(); stage.clearTake(); timerCallback(); };
    c.save.onClick = [this]
    {
        proc.stopReview(); chooser = std::make_unique<FileChooser> ("Salva il video", File::getSpecialLocation (File::userDesktopDirectory).getNonexistentChildFile ("Morso", ".mov"), "*.mov");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& fc) { if (auto f = fc.getResult(); f != File()) exportTo (f.withFileExtension ("mov")); });
    };
    c.still.onClick = [this] { auto f = Core::json()["formats"][proc.choice ("fmt")]; const int m = proc.choice ("res") == 1 ? 2 : 1; stillName = "Morso fotogramma"; say ("Calcolo il fotogramma"); stage.askStill ((int) f[1] * m, (int) f[2] * m); };
    c.cover.onClick = [this] { stillName = "Morso copertina"; stage.askCover(); };
    c.only.onClick = [this] { setCompact (true); };
    c.report.onClick = [this] { SystemClipboard::copyTextToClipboard (stage.diagnostics()); say ("Dati copiati: incollali nel messaggio"); };
    c.again.onClick = [this] { stage.rewrite(); say ("La striscia riparte da qui", 4000); };
    c.size.onClick = [this] { chooseSize(); };
    const double was = jlimit (.6, 1.5, (double) proc.apvts.state.getProperty ("misura", .75));   // va letto prima: i limiti ridimensionano subito
    setResizable (true, true); setResizeLimits (W * 6 / 10, H * 6 / 10, W * 3 / 2, H * 3 / 2); getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (roundToInt (W * was), roundToInt (H * was));
    if ((bool) proc.apvts.state.getProperty ("solo", false)) setCompact (true);
    startTimerHz (30); timerCallback();
}
MorsoEditor::~MorsoEditor() { stopTimer(); proc.stopReview(); setLookAndFeel (nullptr); }

// Solo visualizer: la finestra prende la forma del video (o del video con la scia, se e' aperta)
double MorsoEditor::compactAspect() const { return stage.trailOpen() ? (double) Stage::W / Stage::band : (double) aspect (proc.choice ("fmt")); }
void MorsoEditor::setCompact (bool on) { compact = on; stage.onlyVideo = on; proc.apvts.state.setProperty ("solo", on, nullptr); applyMode(); }
void MorsoEditor::applyMode()
{
    switching = true; const double full = jlimit (.6, 1.5, (double) proc.apvts.state.getProperty ("misura", .75)); int w = roundToInt (W * full), h = roundToInt (H * full);
    if (compact)
    {
        lockedAspect = compactAspect(); double tall = jlimit (120.0, 2160.0, (double) proc.apvts.state.getProperty ("soloAlta", Stage::band * full));
        if (tall * lockedAspect < 200) tall = 200 / lockedAspect;
        w = roundToInt (tall * lockedAspect); h = roundToInt (tall);
        getConstrainer()->setFixedAspectRatio (lockedAspect); setResizeLimits (160, 90, 5120, 2880);
    }
    else { getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W * 6 / 10, H * 6 / 10, W * 3 / 2, H * 3 / 2); }
    setSize (w, h); switching = false; resized();
}

void MorsoEditor::savePng (const Image& im)
{
    note = {}; chooser = std::make_unique<FileChooser> ("Salva l'immagine", File::getSpecialLocation (File::userDesktopDirectory).getNonexistentChildFile (stillName, ".png"), "*.png");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this, im] (const FileChooser& fc)
    {
        auto f = fc.getResult(); if (f == File()) return; f = f.withFileExtension ("png"); f.deleteFile(); bool ok = false;
        { FileOutputStream o (f); PNGImageFormat png; ok = o.openedOk() && png.writeImageToStream (im, o); }
        say (ok ? "Immagine salvata: " + f.getFileName() : String ("Non posso scrivere in quella cartella")); if (ok) f.revealToUser();
    });
}

void MorsoEditor::recClicked()
{
    using R = MorsoProcessor::Rec;
    if (stage.exporting()) stage.cancelExport();
    else if (proc.rec == R::armed || proc.rec == R::running) proc.stopRec();
    else { stage.markTake (true); proc.startRec(); }
    timerCallback();
}

void MorsoEditor::exportTo (const File& f)
{
    auto a = Core::json()["formats"][proc.choice ("fmt")]; const int m = proc.choice ("res") == 1 ? 2 : 1, fc = proc.choice ("fps");
    // Cinema: a 30 fps otto istanti per fotogramma; sopra, gli istanti per secondo restano tanti e in 4K i pixel piccoli bastano in due
    const int sub = proc.choice ("rq") != 1 ? 1 : fc == 0 ? 8 : m == 2 && fc == 2 ? 2 : 4;
    stage.startExport (f, (int) a[1] * m, (int) a[2] * m, 30 << proc.choice ("fps"), sub);
}

void MorsoEditor::timerCallback()
{
    if (compact && std::abs (compactAspect() - lockedAspect) > .01) applyMode();   // il formato puo' cambiare da un'automazione
    using R = MorsoProcessor::Rec; const auto st = proc.rec.load(); auto& c = controls; const bool ex = stage.exporting(), rv = proc.reviewing, take = st == R::ready && ! ex;
    String t = "Registra", s = Core::names ("formats")[proc.choice ("fmt")] + ", " + (proc.choice ("res") ? "4K, " : "HD, ") + String (30 << proc.choice ("fps")), m; bool hot = false;
    if (ex) { t = "Annulla"; s = String (roundToInt (stage.progress() * 100)) + "%"; m = "Creo il video. Tieni aperta la finestra."; hot = true; }
    else if (st == R::armed) { t = "Pronto"; s = "premi Play nella DAW"; hot = true; }
    else if (st == R::running) { t = "Ferma"; s = mmss (proc.recSamples / proc.recRate); hot = true; }
    if (rv)
    {
        if (proc.reviewPos == 0 && Time::getMillisecondCounter() - reviewAt > 1000) m = "Premi Play nella DAW per rivedere la ripresa";
        else m = "Rivedi: " + mmss ((double) proc.reviewPos / proc.recRate);
    }
    if (m.isEmpty() && Time::getMillisecondCounter() < noteUntil) m = note;
    if (m.isEmpty()) if (auto e = stage.error(); e.isNotEmpty()) m = "Scheda video non compatibile: " + e.upToFirstOccurrenceOf ("\n", false, false);
    for (auto* b : { &c.review, &c.redo, &c.save, &c.close }) b->setVisible (take); c.rec.setVisible (! take);
    const auto rt = rv ? String ("Ferma") : "Rivedi " + mmss (proc.recSamples / proc.recRate); if (c.review.getButtonText() != rt) c.review.setButtonText (rt);
    const auto bg = hot ? col::red : col::white; if (c.rec.getButtonText() != t || c.rec.small != s || c.rec.bg != bg) { c.rec.setButtonText (t); c.rec.small = s; c.rec.bg = bg; c.rec.repaint(); }
    const auto tm = mmss (stage.clock); if (tm != c.time || m != c.status) { c.time = tm; c.status = m; c.repaint (0, 190, Controls::W, 60); }
    c.again.setVisible (stage.written); c.sync();
}

// La tavola e' sempre 1280 x 860: la finestra la ingrandisce tutta insieme. Il palco resta in pixel veri.
void MorsoEditor::resized()
{
    if (switching) return;
    controls.setVisible (! compact);
    if (compact) { stage.setBounds (getLocalBounds()); proc.apvts.state.setProperty ("soloAlta", getHeight(), nullptr); return; }
    k = (float) getWidth() / (float) W; const int h = roundToInt ((float) Stage::H * k); stage.setBounds (0, 0, getWidth(), h);
    controls.setBounds (0, 0, Controls::W, Controls::H); controls.setTransform (AffineTransform::scale (k).translated (0, (float) h));
    controls.size.setButtonText (String (roundToInt (k * 100)) + "%"); proc.apvts.state.setProperty ("misura", k, nullptr);
}

void MorsoEditor::chooseSize()
{
    PopupMenu m; const int now = roundToInt (k * 100);
    for (int p : { 75, 100, 125, 150 }) m.addItem (p, String (p) + "%", true, p == now);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (controls.size), [e = Component::SafePointer<MorsoEditor> (this)] (int p) { if (e != nullptr && p > 0) e->setSize (W * p / 100, H * p / 100); });
}
