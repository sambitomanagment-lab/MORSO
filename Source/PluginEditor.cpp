#include "PluginEditor.h"
using namespace juce;

// Tutto nero; l'accento segue la tavolozza del pannello scelto.
namespace col { const Colour bg (0xff000000), face (0xff0d0d0f), line (0xff232327), ink (0xfff3f3f5), soft (0xff94949e), red (0xffff1230); }
static Colour accent (Colours::white);
static Colour onAccent() { return accent.getPerceivedBrightness() > .62f ? Colours::black : Colours::white; }
static Typeface::Ptr loadFace (const char* file) { int n = 0; auto* d = Core::data (file, n); return d != nullptr ? Typeface::createSystemTypefaceFor (d, (size_t) n) : nullptr; }
struct UiFace : DeletedAtShutdown
{
    Typeface::Ptr face = loadFace ("ui.ttf");
    ~UiFace() override { clearSingletonInstance(); }
    JUCE_DECLARE_SINGLETON_INLINE (UiFace, false)
};
static Font font (float h) { return Font (FontOptions (UiFace::getInstance()->face).withHeight (h)); }

//==============================================================================
Stage::Stage (MorsoProcessor& p) : proc (p), win (Analyzer::N)
{
    for (int i = 0; i < 4; ++i) dyn[(size_t) i] = PanelDyn (i);
    setOpaque (true); setTitle ("Anteprima video");
    gl.setOpenGLVersionRequired (OpenGLContext::openGL3_2);
    gl.setRenderer (this); gl.setComponentPaintingEnabled (false); gl.setContinuousRepainting (true); gl.setSwapInterval (1);
    gl.attachTo (*this);
}
Stage::~Stage() { gl.detach(); }

void Stage::mouseDown (const MouseEvent& e)
{
    const float w = (float) getWidth(), h = (float) getHeight(), ms = jmin (w, h), x = (2 * e.position.x - w) / ms, y = -(2 * e.position.y - h) / ms;
    auto R = Renderer::layoutRects (proc.scene().layout, w, h);
    for (size_t i = 0; i < R.size(); ++i) if (std::abs (x - R[i][0]) < R[i][2] && std::abs (y - R[i][1]) < R[i][3]) { if (onPick) onPick ((int) i); return; }
}

void Stage::newOpenGLContextCreated()
{
    {
        auto str = [] (unsigned int n) { auto* p = juce::gl::glGetString (n); return p != nullptr ? String::fromUTF8 ((const char*) p) : String(); };
        const ScopedLock l (errLock); gpu = str (juce::gl::GL_RENDERER) + ", " + str (juce::gl::GL_VERSION);
    }
    auto e = ren.init(); ready = e.isEmpty(); last = Time::getMillisecondCounterHiRes();
    if (! ready) { const ScopedLock l (errLock); err = e; DBG (e); }
}
String Stage::diagnostics() const
{
    const ScopedLock l (errLock);
    String s; s << "MORSO " MORSO_VERSION << newLine << "DAW: " << PluginHostType().getHostDescription() << " (" << AudioProcessor::getWrapperTypeDescription (proc.wrapperType) << ")" << newLine
      << "Sistema: " << SystemStats::getOperatingSystemName() << ", " << SystemStats::getCpuModel() << ", " << SystemStats::getMemorySizeInMegabytes() / 1024 << " GB" << newLine
      << "Grafica: " << gpu << newLine << "Fluidita: " << roundToInt (liveFps.load()) << " fps, qualita " << roundToInt (liveQ.load() * 100) << "%, " << getWidth() << "x" << getHeight() << newLine
      << "Audio: " << proc.getSampleRate() << " Hz, blocco " << proc.getBlockSize() << newLine << "Scena: ";
    const auto c = proc.scene(); for (int i = 0; i <= c.layout; ++i) { auto& p = c.p[(size_t) i]; s << (i ? " | " : "") << Core::names ("modules", 1)[p.mod] << "/" << Core::names ("materials")[p.mat] << "/" << Core::names ("palettes")[p.pal]; }
    if (err.isNotEmpty()) s << newLine << "Errore: " << err;
    return s;
}

void Stage::openGLContextClosing() { if (busy) finishExport (false, "Esportazione interrotta"); ren.release(); ready = false; }

void Stage::renderOpenGL()
{
    if (! ready) { OpenGLHelpers::clear (Colours::black); return; }
    if (busy) { stepExport(); return; }
    const double now = Time::getMillisecondCounterHiRes(), ms = now - last; last = now;
    const float dt = (float) jlimit (0.0, .05, ms / 1000);
    // qualita' automatica a gradini: si cambia di rado, cosi' non si vede
    avg += (ms - avg) * .05; liveFps = (float) (1000 / jmax (1.0, avg)); liveQ = quality; smoothDt += (dt - smoothDt) * .25f; ++frameNo;
    if (frameNo - lastStep > 60)
    {
        if (avg > 21 && quality > .45f) { ceiling = quality - .1f; quality = jmax (.45f, quality - .1f); lastStep = frameNo; }
        else if (avg < 17.5 && quality < ceiling && frameNo - lastStep > 600) { quality = jmin (ceiling, quality + .1f); lastStep = frameNo; }
    }
    if (an == nullptr || ! approximatelyEqual (anRate, proc.analysisRate())) { anRate = proc.analysisRate(); an = std::make_unique<Analyzer> (anRate); }
    const auto s = proc.scene();
    proc.latest (win.data()); an->process (win.data(), smoothDt, s.gain);
    hit = an->hit; meter[0] = an->b[3]; for (size_t i = 0; i < 3; ++i) meter[i + 1] = an->b[i];
    for (size_t i = 0; i < 4; ++i) dyn[i].step (*an, s.p[i], smoothDt);
    if (frameNo % 6 == 0) drawThumb (s, smoothDt * 6);      // le miniature non rubano tempo al video
    const double sc = gl.getRenderingScale();
    ren.render (s, dyn, 0, jmax (16, roundToInt (getWidth() * sc)), jmax (16, roundToInt (getHeight() * sc)), quality, now / 1000, gl.getFrameBufferID());
}

void Stage::drawThumb (const Scene& s, float dt)
{
    // una miniatura per fotogramma: tutte le forme ballano mentre si sceglie
    const int n = Core::names ("modules").size();
    if (thumbDyn.empty()) for (int i = 0; i < n; ++i) thumbDyn.emplace_back (i);
    const auto& cur = s.p[(size_t) uiPanel.load()]; PanelParams p = cur; p.intensity = .75f; p.flu = .2f; p.vel = .5f; p.zoom = .53f;
    for (int i = 0; i < n; ++i) { p.mod = i; thumbDyn[(size_t) i].step (*an, p, dt); }
    { const ScopedLock l (thumbLock); if (thumbIdx >= 0) return; }
    p.mod = thumbNext; Scene t; t.p[0] = p; t.move = .3f; t.glow = .35f; t.lens = 0;
    Renderer::Dyns d; d[0] = thumbDyn[(size_t) thumbNext];
    ren.temporal = false;
    auto* px = ren.renderToPixels (t, d, 8 + thumbNext * 4, thumbSize, thumbSize, 1); thumbDyn[(size_t) thumbNext].steps.clear(); ren.temporal = true;
    Image im (Image::RGB, thumbSize, thumbSize, false, SoftwareImageType());
    {
        Image::BitmapData b (im, Image::BitmapData::writeOnly);
        for (int y = 0; y < thumbSize; ++y) for (int x = 0; x < thumbSize; ++x) { auto* q = px + ((thumbSize - 1 - y) * thumbSize + x) * 4; b.setPixelColour (x, y, Colour (q[0], q[1], q[2])); }
    }
    const ScopedLock l (thumbLock); thumbImg = im; thumbIdx = thumbNext; thumbNext = (thumbNext + 1) % n;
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
    const auto until = Time::getMillisecondCounterHiRes() + 60;
    do
    {
        if (cancel) { finishExport (false, "Esportazione annullata"); return; }
        auto& j = *job;
        if (j.frame == 0) ren.resetSim (4);
        ren.temporal = j.sub == 1;
        // ogni fotogramma e' la media di piu' istanti con campionamento spostato: motion blur e bordi puliti
        j.sum.assign ((size_t) j.w * (size_t) j.h * 3, 0);         for (int k = 0; k < j.sub; ++k)
        {
            // otturatore a 180 gradi: gli istanti coprono meta' fotogramma, il resto si recupera al giro dopo
            const double ta = ((double) j.frame + .5 * k / j.sub) / j.fps;
            const float dt = (float) ((k == 0 ? (j.sub > 1 ? .5 + .5 / j.sub : 1.) : .5 / j.sub) / j.fps);
            while (j.si + 1 < j.snaps.size() && (double) j.snaps[j.si + 1].pos <= ta * j.rate) ++j.si;
            const auto& s = j.snaps[j.si].s; const int end = (int) (ta * j.monoRate);
            for (int i = 0; i < Analyzer::N; ++i) { const int q = end - Analyzer::N + i; win[(size_t) i] = q >= 0 && q < (int) j.mono.size() ? j.mono[(size_t) q] : 0.f; }
            j.an->process (win.data(), dt, s.gain);
            for (size_t i = 0; i < 4; ++i) j.dyn[i].step (*j.an, s.p[i], dt);
            static constexpr float jit[4][2] { { -.125f, -.375f }, { .375f, -.125f }, { -.375f, .125f }, { .125f, .375f } };
            ren.jitter[0] = j.sub > 1 ? jit[k % 4][0] : 0; ren.jitter[1] = j.sub > 1 ? jit[k % 4][1] : 0;
            auto* px = ren.renderToPixels (s, j.dyn, 4, j.w, j.h, (double) j.frame / j.fps); auto* acc = j.sum.data();
            for (size_t i = 0, n = (size_t) j.w * (size_t) j.h; i < n; ++i, px += 4, acc += 3) { acc[0] += px[0]; acc[1] += px[1]; acc[2] += px[2]; }
        }
        ren.jitter[0] = ren.jitter[1] = 0; ren.temporal = true;
        if (j.img.isNull()) j.img = Image (Image::RGB, j.w, j.h, false, SoftwareImageType());
        {
            Image::BitmapData d (j.img, Image::BitmapData::writeOnly); const auto n = (uint32) j.sub;
            for (int y = 0; y < j.h; ++y)
            {
                auto* s = j.sum.data() + (size_t) (j.h - 1 - y) * (size_t) j.w * 3; auto* l = d.getLinePointer (y);
                for (int x = 0; x < j.w; ++x, s += 3, l += d.pixelStride) ((PixelRGB*) l)->setARGB (255, (uint8) ((s[0] + n / 2) / n), (uint8) ((s[1] + n / 2) / n), (uint8) ((s[2] + n / 2) / n));
            }
        }
        const int a = (int) ((int64) j.frame * (int64) j.rate / j.fps), b = (int) ((int64) (j.frame + 1) * (int64) j.rate / j.fps);
        j.mov->add (j.img, j.audio, a, b - a);
        if (! j.mov->ok()) { finishExport (false, "Disco pieno o cartella non scrivibile"); return; }
        prog = (float) ++j.frame / (float) j.frames;
        if (j.frame >= j.frames) { const bool ok = j.mov->finish(); finishExport (ok, ok ? String() : String ("Errore in scrittura")); return; }
    }
    while (Time::getMillisecondCounterHiRes() < until);
    // mostra il fotogramma appena esportato, senza toccare il fluido e la storia del video
    const double sc = gl.getRenderingScale(); const int w = jmax (16, roundToInt (getWidth() * sc)), h = jmax (16, roundToInt (getHeight() * sc));
    ren.blitLast (w, h, gl.getFrameBufferID());
}

void Stage::finishExport (bool ok, const String& why)
{
    std::unique_ptr<Job> j; { const ScopedLock l (jobLock); j = std::move (job); }
    const auto f = j->file; j.reset(); if (! ok) f.deleteFile();
    busy = false; last = Time::getMillisecondCounterHiRes();
    MessageManager::callAsync ([p = Component::SafePointer<Stage> (this), ok, f, why] { if (p != nullptr && p->onExportDone) p->onExportDone (ok, f, why); });
}

//==============================================================================
Look::Look()
{
    logo = loadFace ("logo.ttf");
    setColour (TooltipWindow::backgroundColourId, col::face); setColour (TooltipWindow::textColourId, Colours::white); setColour (TooltipWindow::outlineColourId, col::line);
}

Rectangle<float> Picker::cell (int i) const
{
    const float gap = style == segments ? 1.f : style == tiles ? 6.f : 5.f, in = style == segments ? 1.f : style == chips ? 0.f : 4.f;
    auto a = getLocalBounds().toFloat().reduced (in); const int rows = (items.size() + columns - 1) / columns;
    const float w = (a.getWidth() - gap * (float) (columns - 1)) / (float) columns, h = (a.getHeight() - gap * (float) (rows - 1)) / (float) rows;
    return { a.getX() + (float) (i % columns) * (w + gap), a.getY() + (float) (i / columns) * (h + gap), w, h };
}

void Picker::paint (Graphics& g)
{
    if (style == segments) g.fillAll (col::line);
    for (int i = 0; i < items.size(); ++i)
    {
        auto c = cell (i); const bool on = i == sel;
        if (style == segments || style == chips)
        {
            g.setColour (on ? accent : col::face); g.fillRect (c);
            if (style == chips && ! on) { g.setColour (col::line); g.drawRect (c, 1.f); }
            if (showMeters && i < 4) { g.setColour (on ? onAccent() : accent); g.fillRect (c.getX(), c.getBottom() - 3, c.getWidth() * jmin (1.f, meters[(size_t) i]), 3.f); }
            g.setColour (on ? onAccent() : col::ink); g.setFont (font (style == chips ? 14.f : 14.5f)); g.drawFittedText (items[i], c.toNearestInt().reduced (4, 0), Justification::centred, 1, .7f);
            continue;
        }
        auto box = style == tiles ? c.withTrimmedBottom (19) : c;
        if (on) { g.setColour (style == tiles ? accent : Colours::white); g.fillRect (box.expanded (3.5f)); if (style == swatches) { g.setColour (col::bg); g.fillRect (box.expanded (1.5f)); } }
        if (style == tiles)
        {
            g.setColour (col::face); g.fillRect (box);
            if (i < images.size() && images[i].isValid()) g.drawImage (images[i], box, RectanglePlacement::fillDestination);
            g.setColour (on ? Colours::white : col::soft); g.setFont (font (13.f)); g.drawFittedText (items[i], c.removeFromBottom (15).toNearestInt(), Justification::centred, 1, .7f);
        }
        else
        {
            g.setGradientFill (ColourGradient (Core::colour (i, 1), box.getTopLeft(), Core::colour (i, 2), box.getBottomRight(), false)); g.fillRect (box); Path a, b; const float k = box.getHeight() * .75f;
            a.addTriangle (box.getTopLeft(), box.getTopLeft().translated (k, 0), box.getTopLeft().translated (0, k)); b.addTriangle (box.getBottomRight(), box.getBottomRight().translated (-k, 0), box.getBottomRight().translated (0, -k));
            g.setColour (Core::colour (i, 0)); g.fillPath (a); g.setColour (Core::colour (i, 3)); g.fillPath (b); g.setColour (col::line); g.drawRect (box, 1.f);
        }
    }
}
void Picker::mouseDown (const MouseEvent& e) { for (int i = 0; i < items.size(); ++i) if (cell (i).expanded (2).contains (e.position)) { sel = i; repaint(); if (onChange) onChange (i); return; } }
void Picker::mouseMove (const MouseEvent& e) { if (style == swatches) for (int i = 0; i < items.size(); ++i) if (cell (i).contains (e.position)) setTooltip (items[i]); }

void Fader::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat(); const float x = b.getWidth() * (float) valueToProportionOfLength (getValue()), y = b.getBottom() - 11;
    g.setFont (font (14.5f)); auto t = b.withHeight (18); g.setColour (isMouseOverOrDragging() ? Colours::white : col::ink);
    g.drawText (label, t, Justification::centredLeft); g.drawText (String (roundToInt (getValue() * 100)), t, Justification::centredRight);
    g.setColour (col::line); g.fillRect (0.f, y, b.getWidth(), 4.f);
    g.setColour (accent.withAlpha (.25f)); g.fillRect (0.f, y - 2, x, 8.f); g.setColour (accent); g.fillRect (0.f, y, x, 4.f);
    g.setColour (Colours::white); g.fillRect (jlimit (0.f, b.getWidth() - 4, x - 2), y - 6, 4.f, 16.f);
}

//==============================================================================
static StringArray presetNames() { StringArray s; for (auto& p : *Core::json()["presets"].getArray()) s.add (p["name"].toString()); return s; }

Controls::Controls (MorsoProcessor& p, Stage& s) : proc (p), stage (s),
    presets (Picker::chips, presetNames(), 5), layouts (Picker::segments, Core::names ("layouts"), 4), tabs (Picker::segments, { "1" }, 1),
    mods (Picker::tiles, Core::names ("modules", 1), 5), srcs (Picker::segments, Core::names ("sources"), 4), pals (Picker::swatches, Core::names ("palettes"), Core::names ("palettes").size()),
    fmts (Picker::segments, Core::names ("formats"), 4), bgs (Picker::segments, Core::names ("backgrounds"), 4), mirs (Picker::segments, Core::names ("mirrors"), 3),
    res (Picker::segments, { "HD", "4K" }, 2), fps (Picker::segments, { "30", "60", "120" }, 3), mats (Picker::segments, Core::names ("materials"), 6), rq (Picker::segments, { "Veloce", "Cinema" }, 2)
{
    for (auto* c : { &presets, &layouts, &tabs, &mods, &srcs, &pals, &fmts, &bgs, &mirs, &res, &fps, &mats, &rq }) addAndMakeVisible (c);
    srcs.showMeters = true; mods.images.insertMultiple (0, Image(), Core::names ("modules").size());
    bgs.setTooltip ("Dietro ai pannelli"); mirs.setTooltip ("Specchio");
    presets.onChange = [this] (int i) { proc.applyPreset (i); setPanel (0); };
    tabs.onChange = [this] (int i) { setPanel (i); };
    auto bind = [this] (Picker& k, const char* q) { k.onChange = [this, q] (int i) { proc.set (q, (float) i); sync(); }; };
    bind (layouts, "layout"); bind (fmts, "fmt"); bind (bgs, "bg"); bind (mirs, "mir"); bind (res, "res"); bind (fps, "fps"); bind (rq, "rq"); fps.setTooltip ("Fotogrammi al secondo"); rq.setTooltip ("Cinema: motion blur e bordi perfetti, 8 volte piu lento");
    auto bindP = [this] (Picker& k, const char* q) { k.onChange = [this, q] (int i) { proc.set (id (q), (float) i); }; };
    bindP (mods, "mod"); bindP (srcs, "src"); bindP (pals, "pal"); bindP (mats, "mat");
    for (auto& e : *Core::json()["panel"].getArray()) { auto* f = pf.add (new Fader (e[1].toString())); addAndMakeVisible (f); }
    for (auto& e : *Core::json()["global"].getArray()) { auto* f = gf.add (new Fader (e[1].toString())); addAndMakeVisible (f); ga.push_back (std::make_unique<Att> (proc.apvts, e[0].toString(), *f)); }
    setPanel (0); setSize (W, H);
}

void Controls::setPanel (int i)
{
    panel = jlimit (0, 3, i); stage.uiPanel = panel; pa.clear();
    for (int k = 0; k < pf.size(); ++k) pa.push_back (std::make_unique<Att> (proc.apvts, id (Core::json()["panel"][k][0].toString().toRawUTF8()), *pf[k]));
    sync();
}

void Controls::sync()
{
    const int n = proc.choice ("layout") + 1;
    if (panel >= n) { setPanel (n - 1); return; }
    StringArray t; for (int i = 0; i < n; ++i) t.add (n == 1 ? "Pannello unico" : n == 2 ? "Pannello " + String (i + 1) : String (i + 1));
    if (tabs.sel != panel || tabs.getProperties()["n"] != var (n)) { tabs.getProperties().set ("n", n); tabs.setItems (t, n); tabs.select (panel); }
    layouts.select (n - 1); fmts.select (proc.choice ("fmt")); bgs.select (proc.choice ("bg")); mirs.select (proc.choice ("mir")); res.select (proc.choice ("res")); fps.select (proc.choice ("fps")); rq.select (proc.choice ("rq")); mats.select (proc.choice (id ("mat")));
    mods.select (proc.choice (id ("mod"))); srcs.select (proc.choice (id ("src"))); pals.select (proc.choice (id ("pal")));
    const int pl = proc.choice (id ("pal")); const auto cl = Core::colour (pl, 2); const auto a = cl.getSaturation() < .3f ? Colours::white : cl;   // palette neutre: accento bianco
    if (a != accent) { accent = a; getTopLevelComponent()->repaint(); }
}

void Controls::animate()
{
    for (int i = 0; i < 4; ++i) srcs.meters[(size_t) i] = stage.meter[i]; srcs.repaint();
    int i = 0; Image im; if (stage.takeThumb (i, im)) { mods.images.set (i, im); mods.repaint(); }
}

void Controls::paint (Graphics& g)
{
    g.setColour (accent); g.fillRect (5, rule, getWidth() - 23, 2);
    g.setColour (col::ink); g.setFont (font (15.5f)); for (auto& h : heads) g.drawText (h.first, h.second, Justification::centredLeft);
}

void Controls::resized()
{
    auto a = getLocalBounds().withTrimmedLeft (5).withTrimmedRight (18).withTrimmedTop (12); heads.clear();
    auto head = [this] (Rectangle<int>& r, const char* t) { heads.push_back ({ t, r.removeFromTop (24) }); };
    auto gap = [&a] (int n) { a.removeFromTop (n); };
    head (a, "Scene"); presets.setBounds (a.removeFromTop (74)); gap (10);
    head (a, "Pannelli"); layouts.setBounds (a.removeFromTop (36)); gap (14); rule = a.getY(); gap (12);
    tabs.setBounds (a.removeFromTop (36)); gap (6); mods.setBounds (a.removeFromTop (208).expanded (4, 0)); gap (6);
    mats.setBounds (a.removeFromTop (36)); gap (6); srcs.setBounds (a.removeFromTop (36)); gap (6); pals.setBounds (a.removeFromTop (42).expanded (4, 0)); gap (8);
    auto grid = [&a] (OwnedArray<Fader>& f) { for (int i = 0; i < f.size(); i += 2) { auto r = a.removeFromTop (38); a.removeFromTop (3); const int w = (r.getWidth() - 18) / 2; f[i]->setBounds (r.removeFromLeft (w)); r.removeFromLeft (18); if (i + 1 < f.size()) f[i + 1]->setBounds (r); } };
    grid (pf); gap (8); head (a, "Scena intera"); grid (gf); gap (5);
    auto r = a.removeFromTop (36); mirs.setBounds (r.removeFromLeft (170)); r.removeFromLeft (8); bgs.setBounds (r); gap (8);
    head (a, "Video"); r = a.removeFromTop (36); fmts.setBounds (r.removeFromLeft (142)); r.removeFromLeft (6); res.setBounds (r.removeFromLeft (54)); r.removeFromLeft (6); fps.setBounds (r.removeFromLeft (78)); r.removeFromLeft (6); rq.setBounds (r);
}

//==============================================================================
void MorsoEditor::Btn::paintButton (Graphics& g, bool over, bool)
{
    auto b = getLocalBounds().toFloat(); g.setColour (over ? bg.interpolatedWith (Colours::white, .12f) : bg); g.fillRect (b); g.setColour (col::line); g.drawRect (b, 1.f); g.setFont (font (16));
    if (dot) { g.setColour (bg == col::red ? Colours::white : col::red); auto d = Rectangle<float> (18, b.getCentreY() - 6, 12, 12); if (bg == col::red) g.fillRect (d); else g.fillEllipse (d); b.removeFromLeft (26); }
    g.setColour (fg);
    g.drawText (getButtonText(), b, Justification::centred);
}

MorsoEditor::MorsoEditor (MorsoProcessor& p) : AudioProcessorEditor (p), stage (p), proc (p), controls (p, stage)
{
    setLookAndFeel (&look);
    for (auto* c : std::initializer_list<Component*> { &stage, &controls, &rec, &full, &report, &size }) addAndMakeVisible (c);
    stage.onPick = [this] (int i) { controls.setPanel (i); };
    stage.onExportDone = [this] (bool ok, File f, String why) { status = ok ? "Video salvato: " + f.getFileName() : why; statusUntil = Time::getMillisecondCounter() + 12000; if (ok) { proc.clearRec(); f.revealToUser(); } };
    rec.dot = true; rec.onClick = [this] { recClicked(); };
    size.bg = col::face; size.fg = col::ink; size.setTooltip ("Grandezza della finestra"); size.onClick = [this] { chooseSize(); };
    report.bg = col::face; report.fg = col::ink; report.setButtonText ("Segnala"); report.setTooltip ("Copia i dati tecnici da incollare nel messaggio");
    report.onClick = [this] { SystemClipboard::copyTextToClipboard (stage.diagnostics()); status = "Dati copiati: incollali nel messaggio"; statusUntil = Time::getMillisecondCounter() + 8000; repaintHead(); };
    full.bg = col::face; full.fg = col::ink; full.setButtonText ("Solo video"); full.onClick = [this] { onlyStage = ! onlyStage; full.setButtonText (onlyStage ? "Mostra comandi" : "Solo video"); resized(); repaint(); };
    setResizable (true, true); setResizeLimits (W * 6 / 10, H * 6 / 10, W * 3 / 2, H * 3 / 2); getConstrainer()->setFixedAspectRatio ((double) W / H);
    const double was = jlimit (.6, 1.5, (double) proc.apvts.state.getProperty ("scala", 1.0)); setSize (roundToInt (W * was), roundToInt (H * was));
    startTimerHz (30); timerCallback();
}
MorsoEditor::~MorsoEditor() { stopTimer(); setLookAndFeel (nullptr); }

void MorsoEditor::recClicked()
{
    using R = MorsoProcessor::Rec;
    if (stage.exporting()) { stage.cancelExport(); return; }
    if (proc.rec == R::armed || proc.rec == R::running) { proc.stopRec(); return; }
    if (proc.rec != R::ready) { proc.startRec(); return; }
    chooser = std::make_unique<FileChooser> ("Salva il video", File::getSpecialLocation (File::userDesktopDirectory).getNonexistentChildFile ("Morso", ".mov"), "*.mov");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
        [this] (const FileChooser& c) { auto f = c.getResult(); if (f != File()) exportTo (f.withFileExtension ("mov")); else { proc.clearRec(); status = "Registrazione scartata"; statusUntil = Time::getMillisecondCounter() + 5000; } });
}

void MorsoEditor::exportTo (const File& f)
{
    auto k = Core::json()["formats"][proc.choice ("fmt")]; const int m = proc.choice ("res") == 1 ? 2 : 1;
    stage.startExport (f, (int) k[1] * m, (int) k[2] * m, 30 << proc.choice ("fps"), proc.choice ("rq") == 1 ? 8 : 1);
}

void MorsoEditor::timerCallback()
{
    const float h = stage.exporting() ? 0.f : stage.hit.load(); pulse += (h - pulse) * (h > pulse ? .8f : .22f); controls.animate(); repaintHead();
    using R = MorsoProcessor::Rec; const auto st = proc.rec.load();
    String t = "Rec", s; bool hot = false;
    if (stage.exporting()) { t = "Annulla"; s = "Creo il video, " + String (roundToInt (stage.progress() * 100)) + "%. Tieni aperta la finestra."; hot = true; }
    else if (st == R::armed) { t = "Stop"; s = "Pronto: premi Play nella DAW"; hot = true; }
    else if (st == R::running) { const int sec = (int) (proc.recSamples / proc.recRate); t = "Stop"; s = "Registro " + String (sec / 60) + ":" + String (sec % 60).paddedLeft ('0', 2); hot = true; }
    else if (st == R::ready) { t = "Crea video"; s = "Registrazione pronta"; }
    else if (Time::getMillisecondCounter() < statusUntil) s = status;
    else if (auto e = stage.error(); e.isNotEmpty()) s = "Scheda video non compatibile: " + e.upToFirstOccurrenceOf ("\n", false, false);
    rec.bg = hot ? col::red : col::face; rec.fg = hot ? Colours::white : col::ink;
    if (rec.getButtonText() != t) { rec.setButtonText (t); } rec.repaint();
    if (s != status) { if (Time::getMillisecondCounter() >= statusUntil) status = s; repaintHead(); if (s.isNotEmpty()) status = s; }
    controls.sync(); if (fmt != proc.choice ("fmt")) resized();
}

void MorsoEditor::paintLogo (Graphics& g)
{
    // si allarga a ogni cassa
    const float s = 40.f; GlyphArrangement ga; ga.addLineOfText (Font (FontOptions (look.logo).withHeight (s)), "MORSO", 0, 0); Path p; ga.createPath (p);
    auto b = p.getBounds(); const float y = (float) head.getCentreY() - b.getCentreY();
    auto draw = [&] (Colour c, float dx) { g.setColour (c); g.fillPath (p, AffineTransform::translation (-b.getX(), 0).scaled (1 + .28f * pulse, 1).translated ((float) head.getX() + dx, y)); };
    draw (Colours::white, 0);
}

void MorsoEditor::paint (Graphics& g)
{
    g.fillAll (col::bg); g.addTransform (AffineTransform::scale (k)); paintLogo (g);
    g.setColour (status.isEmpty() ? col::soft : col::ink); g.setFont (font (15.5f));
    g.drawFittedText (status, statusArea, Justification::centredRight, 2, .7f);
    g.setColour (col::line); g.drawHorizontalLine (head.getBottom() + 9, 0, (float) (onlyStage ? W : well.getRight() + 1)); if (! onlyStage) g.drawVerticalLine (well.getRight() + 1, 0, (float) H);
}

// Il disegno vive sempre in una tavola di W x H: la finestra la ingrandisce o rimpicciolisce tutta insieme.
// Solo il video resta in pixel veri, cosi' e' nitido a ogni misura.
void MorsoEditor::resized()
{
    k = (float) getWidth() / (float) W; const auto zoom = AffineTransform::scale (k);
    Rectangle<int> a (0, 0, W, H);
    controls.setVisible (! onlyStage);
    if (! onlyStage)
    {
        const float c = (float) H / (float) Controls::H; auto r = a.removeFromRight (roundToInt ((float) Controls::W * c));
        controls.setBounds (0, 0, Controls::W, Controls::H); controls.setTransform (AffineTransform::scale (c).translated ((float) r.getX(), 0).followedBy (zoom));
        a.removeFromRight (14);
    }
    head = a.removeFromTop (64).reduced (20, 9); well = a.withTrimmedTop (1); auto bar = head;
    auto put = [&] (Btn& b, int w) { b.setBounds (bar.removeFromRight (w)); b.setTransform (zoom); bar.removeFromRight (8); };
    put (rec, 124); put (full, 124); put (report, 88); put (size, 68);
    statusArea = bar.withTrimmedLeft (272); size.setButtonText (String (roundToInt (k * 100)) + "%");
    fmt = proc.choice ("fmt"); auto f = Core::json()["formats"][fmt]; const float asp = (float) f[1] / (float) f[2];
    auto in = well.reduced (1).toFloat() * k; const float w = jmin (in.getWidth(), in.getHeight() * asp);
    stage.setBounds (in.withSizeKeepingCentre (w, w / asp).toNearestInt());
    proc.apvts.state.setProperty ("scala", k, nullptr);
    repaint();
}

void MorsoEditor::chooseSize()
{
    PopupMenu m; const int now = roundToInt (k * 100);
    for (int p : { 75, 100, 125, 150 }) m.addItem (p, String (p) + "%", true, p == now);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (size), [e = Component::SafePointer<MorsoEditor> (this)] (int p) { if (e != nullptr && p > 0) e->setSize (W * p / 100, H * p / 100); });
}
