#pragma once
#include "Renderer.h"

// Tutto cio' che l'interfaccia disegna con la scheda video attorno al motore: la scia che esce dal taglio,
// la striscia del brano e la copertina. Legge il fotogramma finito, non tocca il motore. Solo thread OpenGL.
struct Canvas
{
    unsigned int tex = 0, fb = 0; int w = 0, h = 0;
    void size (int W, int H, bool loop = false)
    {
        using namespace juce::gl;
        if (tex == 0) { glGenTextures (1, &tex); glGenFramebuffers (1, &fb); }
        if (W == w && H == h) return;
        w = W; h = H; glActiveTexture (GL_TEXTURE0); glBindTexture (GL_TEXTURE_2D, tex);
        glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        for (auto p : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) glTexParameteri (GL_TEXTURE_2D, p, GL_LINEAR);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, loop ? GL_REPEAT : GL_CLAMP_TO_EDGE); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindFramebuffer (GL_FRAMEBUFFER, fb); glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        clear();
    }
    void clear() { using namespace juce::gl; glBindFramebuffer (GL_FRAMEBUFFER, fb); glViewport (0, 0, w, h); glDisable (GL_SCISSOR_TEST); glClearColor (.043f, .043f, .043f, 1); glClear (GL_COLOR_BUFFER_BIT); }
    juce::Image read()
    {
        using namespace juce::gl;
        std::vector<juce::uint8> px ((size_t) w * (size_t) h * 4); glBindFramebuffer (GL_FRAMEBUFFER, fb); glPixelStorei (GL_PACK_ALIGNMENT, 1); glReadPixels (0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        return toImage (px.data(), w, h);
    }
    static juce::Image toImage (const juce::uint8* px, int w, int h)
    {
        juce::Image im (juce::Image::RGB, w, h, false, juce::SoftwareImageType()); juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y) { auto* s = px + (size_t) (h - 1 - y) * (size_t) w * 4; auto* l = d.getLinePointer (y); for (int x = 0; x < w; ++x, s += 4, l += d.pixelStride) ((juce::PixelRGB*) l)->setARGB (255, s[0], s[1], s[2]); }
        return im;
    }
    void release() { using namespace juce::gl; if (tex != 0) { glDeleteTextures (1, &tex); glDeleteFramebuffers (1, &fb); } *this = {}; }
};

// Rettangoli pieni o con immagine, in pixel dall'alto a sinistra del bersaglio corrente
struct Quads
{
    unsigned int prog = 0, vao = 0; int uD = 0, uS = 0, uC = 0, uK = 0; float W = 1, H = 1;
    juce::String init()
    {
        using namespace juce::gl;
        auto sh = [] (GLenum t, const char* s) { auto x = glCreateShader (t); glShaderSource (x, 1, &s, nullptr); glCompileShader (x); return x; };
        auto v = sh (GL_VERTEX_SHADER, "#version 150\nuniform vec4 uD,uS; out vec2 v; void main(){ vec2 q=vec2(float(gl_VertexID%2),float(gl_VertexID/2)); v=mix(uS.xy,uS.zw,q); gl_Position=vec4(mix(uD.xy,uD.zw,q),0.,1.); }");
        auto f = sh (GL_FRAGMENT_SHADER, "#version 150\nin vec2 v; out vec4 o; uniform sampler2D uT; uniform vec4 uC; uniform float uK; void main(){ o=uK>.5?uC:texture(uT,v)*uC; }");
        prog = glCreateProgram(); glAttachShader (prog, v); glAttachShader (prog, f); glBindFragDataLocation (prog, 0, "o"); glLinkProgram (prog); glDeleteShader (v); glDeleteShader (f);
        GLint ok = 0; glGetProgramiv (prog, GL_LINK_STATUS, &ok); if (! ok) return "interfaccia: shader non compilato";
        uD = glGetUniformLocation (prog, "uD"); uS = glGetUniformLocation (prog, "uS"); uC = glGetUniformLocation (prog, "uC"); uK = glGetUniformLocation (prog, "uK");
        glGenVertexArrays (1, &vao); return {};
    }
    void release() { using namespace juce::gl; if (prog != 0) { glDeleteProgram (prog); glDeleteVertexArrays (1, &vao); } prog = 0; }
    void into (unsigned int fb, int w, int h)
    {
        using namespace juce::gl;
        W = (float) w; H = (float) h; glBindFramebuffer (GL_FRAMEBUFFER, fb); glViewport (0, 0, w, h); glDisable (GL_SCISSOR_TEST); glDisable (GL_DEPTH_TEST); glDisable (GL_CULL_FACE);
        glEnable (GL_BLEND); glBlendEquation (GL_FUNC_ADD); glBlendFunc (GL_ONE, GL_ONE_MINUS_SRC_ALPHA); glUseProgram (prog); glBindVertexArray (vao); glActiveTexture (GL_TEXTURE0);
    }
    void draw (float x, float y, float w, float h)
    {
        using namespace juce::gl;
        glUniform4f (uD, 2 * x / W - 1, 1 - 2 * (y + h) / H, 2 * (x + w) / W - 1, 1 - 2 * y / H); glDrawArrays (GL_TRIANGLE_STRIP, 0, 4);
    }
    void fill (juce::Rectangle<float> r, juce::Colour c) { using namespace juce::gl; glUniform1f (uK, 1); const float a = c.getFloatAlpha(); glUniform4f (uC, c.getFloatRed() * a, c.getFloatGreen() * a, c.getFloatBlue() * a, a); draw (r.getX(), r.getY(), r.getWidth(), r.getHeight()); }
    void frame (juce::Rectangle<float> r, float t, juce::Colour c) { fill (r.removeFromTop (t), c); fill (r.removeFromBottom (t), c); fill (r.removeFromLeft (t), c); fill (r.removeFromRight (t), c); }
    // u0,v0 in basso a sinistra, u1,v1 in alto a destra
    void image (unsigned int t, juce::Rectangle<float> r, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) { using namespace juce::gl; glUniform1f (uK, 0); glUniform4f (uC, 1, 1, 1, 1); glBindTexture (GL_TEXTURE_2D, t); glUniform4f (uS, u0, v0, u1, v1); draw (r.getX(), r.getY(), r.getWidth(), r.getHeight()); }
};

// Il brano a estratti: ogni casella mostra un pezzo di scia a grandezza vera e si scrive una volta sola.
// La durata del brano non si conosce: quando le caselle finiscono, il tempo coperto raddoppia e ne resta una ogni due.
struct Mosaic
{
    Canvas c, tmp; int cols, rows, w, h; double longest, span = 16; std::vector<char> done; int cur = -1; double t0 = 0, last = 0; float x = 0; bool on = false;
    Mosaic (int co, int ro, int W, int H, double l) : cols (co), rows (ro), w (W), h (H), longest (l), done ((size_t) (co * ro)) {}
    int n() const { return cols * rows; }
    juce::Rectangle<float> cell (int i) const { const float a = (float) w / (float) cols, b = (float) h / (float) rows; return { (float) (i % cols) * a, (float) (i / cols) * b, a, b }; }
    void init() { c.size (w, h); tmp.size (w, h); }
    void release() { c.release(); tmp.release(); std::fill (done.begin(), done.end(), 0); cur = -1; }
    void wipe() { c.clear(); std::fill (done.begin(), done.end(), 0); cur = -1; span = 16; on = false; }
    template <typename F> void step (Quads& q, double t, bool rewrite, F&& wrote, const Canvas& src, float u, std::function<void()> grew)
    {
        while (t >= span) { grow (q); grew(); }
        const int i = juce::jlimit (0, n() - 1, (int) (t / span * n())); const double T = juce::jmin (span / n() * .96, longest);
        if (i != cur || t < last - .05 || t > last + 1.5)
        {
            if (on && x > 0 && x < 1 && i == cur + 1) { put (q, src, u, cur, x, 1); done[(size_t) cur] = 1; }
            cur = i; on = ! done[(size_t) i] || rewrite; t0 = t; x = 0;
        }
        last = t; if (! on) return;
        const float nx = (float) juce::jlimit (.02, 1.0, (t - t0) / T);
        if (nx > x) { put (q, src, u, i, x, nx); if (x <= 0) wrote (i); x = nx; }
        if (x >= 1) { on = false; done[(size_t) i] = 1; }
    }
private:
    void put (Quads& q, const Canvas& src, float u, int i, float a, float b)
    {
        auto r = cell (i); q.into (c.fb, w, h); const float px = 1.f / (float) src.w;
        q.image (src.tex, { r.getX() + a * r.getWidth(), r.getY(), (b - a) * r.getWidth() + (b < 1 ? 1.f : 0.f), r.getHeight() }, u, 0, u + 2 * px, 1);
    }
    void grow (Quads& q)
    {
        tmp.clear(); q.into (tmp.fb, w, h); std::vector<char> d (done.size());
        for (int i = 0; i < n() / 2; ++i) if (done[(size_t) i * 2]) { auto s = cell (i * 2); d[(size_t) i] = 1; q.image (c.tex, cell (i), s.getX() / (float) w, 1 - s.getBottom() / (float) h, s.getRight() / (float) w, 1 - s.getY() / (float) h); }
        std::swap (c, tmp); done = d; span *= 2; cur = -1; on = false;
    }
};

struct Trail
{
    Canvas c; double head = 0, acc = 0; static constexpr int TW = 1536, TH = 600;
    void init() { c.size (TW, TH, true); }
    void step (Quads& q, const Canvas& src, float u, double ms)
    {
        acc += juce::jmin (ms, 80.0) * .11 * TW / 1280; const int v = (int) acc; if (v <= 0) return; acc -= v;
        q.into (c.fb, TW, TH); const float px = 1.f / (float) src.w, x = (float) ((juce::int64) head % TW);
        for (float o : { 0.f, -(float) TW }) q.image (src.tex, { x + o, 0, (float) v, (float) TH }, u, 0, u + 2 * px, 1);
        head += v;
    }
    // le ultime "units" unita' (su 1280) fino al bordo destro
    void show (Quads& q, juce::Rectangle<float> r, float units) const { const float b = ((float) std::fmod (head, (double) TW) - .5f) / TW, l = units / 1280.f; q.image (c.tex, r, b - l + 1, 0, b + 1, 1); }
};
