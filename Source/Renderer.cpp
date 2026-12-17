#include "Renderer.h"
using namespace juce::gl;

int Renderer::Prog::operator() (const char* n)
{
    auto it = loc.find (n);
    return it != loc.end() ? it->second : (loc[n] = glGetUniformLocation (id, n));
}

static const char* prelude = "#version 150\n";

unsigned int Renderer::compile (unsigned int type, const juce::String& src, juce::String& err)
{
    auto s = glCreateShader (type);
    const auto utf8 = src.toStdString(); const char* c = utf8.c_str();
    glShaderSource (s, 1, &c, nullptr); glCompileShader (s);
    GLint ok = 0; glGetShaderiv (s, GL_COMPILE_STATUS, &ok);
    if (! ok) { char log[2048] {}; glGetShaderInfoLog (s, sizeof (log) - 1, nullptr, log); err = log; }
    return s;
}

juce::String Renderer::build (const juce::String& id)
{
    if (abort) return "interrotto";
    const bool bake = id.startsWith ("bake:");
    juce::String err, body = Core::text (id.fromLastOccurrenceOf (":", false, false) + ".glsl");
    auto src = juce::String (prelude);
    if (id != juce::String ("composite") && ! id.startsWith ("sim") && id != juce::String ("resolve") && id != juce::String ("bloom") && id != juce::String ("edges"))
    {
        src << Core::text ("common.glsl");
        if (body.contains ("float map(")) src << Core::text ("march.glsl");
        if (body.contains ("relief(")) src << Core::text ("field.glsl");
    }
    src << (bake ? body.replace ("void main()", "void unused()") + Core::text ("bake.glsl") : body);
    auto fs = compile (GL_FRAGMENT_SHADER, src, err);
    if (err.isNotEmpty()) return id + ": " + err;
    auto p = glCreateProgram();
    glAttachShader (p, vs); glAttachShader (p, fs); glBindFragDataLocation (p, 0, "o"); glLinkProgram (p); glDeleteShader (fs);
    GLint ok = 0; glGetProgramiv (p, GL_LINK_STATUS, &ok);
    if (! ok) { char log[2048] {}; glGetProgramInfoLog (p, sizeof (log) - 1, nullptr, log); return id + ": " + juce::String (log); }
    progs[id].id = p;
    return {};
}

juce::String Renderer::init()
{
    juce::String err;
    glGenVertexArrays (1, &vao); glGenFramebuffers (1, &fb); glGenFramebuffers (1, &outFb);
    for (auto& t : tex) { t = {}; glGenTextures (1, &t.id); }
    out = {}; glGenTextures (1, &out.id);
    vs = compile (GL_VERTEX_SHADER, juce::String (prelude)
        + "void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(p,0.,1.);}", err);
    if (err.isNotEmpty()) return err;
    {
        auto fs = compile (GL_FRAGMENT_SHADER, juce::String (prelude) + "uniform sampler2D uT;uniform int uF;uniform float uA;out vec4 o;"
            "void main(){ivec2 s=textureSize(uT,0);ivec2 p=ivec2(gl_FragCoord.xy);if(uF==1)p.y=s.y-1-p.y;vec4 c=texelFetch(uT,p,0);o=vec4(c.rgb,mix(c.a,1.,uA));}", err);
        if (err.isNotEmpty()) return "copy: " + err;
        copyProg = glCreateProgram(); glAttachShader (copyProg, vs); glAttachShader (copyProg, fs); glBindFragDataLocation (copyProg, 0, "o"); glLinkProgram (copyProg); glDeleteShader (fs);
        copyT = glGetUniformLocation (copyProg, "uT"); copyF = glGetUniformLocation (copyProg, "uF"); copyA = glGetUniformLocation (copyProg, "uA");
        glGenFramebuffers (1, &accFb); glGenFramebuffers (1, &packFb); glGenTextures (1, &acc.id); glGenTextures (1, &pack.id); glGenBuffers (3, pbo);
    }
    ids = Core::names ("modules");
    for (auto& id : ids) if (err = build (id); err.isNotEmpty()) return err;
    simIds = Core::names ("sim");
    for (auto* id : { "simA", "simB", "resolve", "bloom", "edges" }) if (err = build (id); err.isNotEmpty()) return err;
    for (auto& id : ids) if (Core::text (id + ".glsl").contains ("relief("))
    {
        fieldIds.add (id);
        if (err = build ("bake:" + id); err.isNotEmpty()) return err;
    }
    heightMap = makeSim (384, 0, 0, 0, 0);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return build ("composite");
}

void Renderer::release()
{
    for (auto& p : progs) glDeleteProgram (p.second.id);
    progs.clear(); fieldIds.clear(); glDeleteTextures (1, &heightMap); heightMap = 0;
    for (auto& s : sims) { glDeleteTextures (2, s.second.a); glDeleteTextures (2, s.second.b); }
    sims.clear();
    for (auto& h : hists) glDeleteTextures (3, h.second.t);
    hists.clear(); frames.clear();
    for (auto& t : tex) { glDeleteTextures (1, &t.id); t = {}; }
    glDeleteTextures (1, &out.id); out = {};
    glDeleteProgram (copyProg); copyProg = 0; glDeleteFramebuffers (1, &accFb); glDeleteFramebuffers (1, &packFb); accFb = packFb = 0;
    glDeleteTextures (1, &acc.id); glDeleteTextures (1, &pack.id); acc = {}; pack = {}; glDeleteBuffers (3, pbo); pbo[0] = pbo[1] = pbo[2] = 0; pboHead = pboUsed = 0;
    glDeleteShader (vs); glDeleteFramebuffers (1, &fb); glDeleteFramebuffers (1, &outFb); glDeleteVertexArrays (1, &vao);
}

void Renderer::resize (int i, int w, int h)
{
    auto& T = tex[(size_t) i];
    glActiveTexture (GL_TEXTURE0 + (GLenum) i); glBindTexture (GL_TEXTURE_2D, T.id);
    if (T.w == w && T.h == h) return;
    T.w = w; T.h = h;
    glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void Renderer::aim (unsigned int t, int w, int h)
{
    glBindFramebuffer (GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    glViewport (0, 0, w, h);
}

unsigned int Renderer::makeSim (int size, float r, float g, float b, float a)
{
    unsigned int t = 0; glGenTextures (1, &t);
    glActiveTexture (GL_TEXTURE5); glBindTexture (GL_TEXTURE_2D, t);
    glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA16F, size, size, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    aim (t, size, size); glClearColor (r, g, b, a); glClear (GL_COLOR_BUFFER_BIT);
    return t;
}

void Renderer::resetSim (int slot)
{
    for (int i = slot; i < slot + 4; ++i)
        if (auto it = sims.find (i); it != sims.end()) { glDeleteTextures (2, it->second.a); glDeleteTextures (2, it->second.b); sims.erase (it); }
    for (int i = slot; i < slot + 4; ++i)
        if (auto it = hists.find (i); it != hists.end()) { glDeleteTextures (3, it->second.t); hists.erase (it); }
    frames.erase (slot);
}

// porta il pannello a piena risoluzione accumulando i fotogrammi
const Renderer::Hist& Renderer::resolve (int slot, int unit, int w, int h)
{
    auto& H = hists[slot]; bool fresh = ! temporal;
    if (H.w != w || H.h != h)
    {
        if (H.w > 0) glDeleteTextures (3, H.t);
        H.w = w; H.h = h; fresh = true; glGenTextures (3, H.t);
        for (int n = 0; n < 3; ++n)
        {
            const auto x = H.t[n]; const int tw = n == 2 ? std::max (8, w >> 3) : w, th = n == 2 ? std::max (8, h >> 3) : h;
            glActiveTexture (GL_TEXTURE5); glBindTexture (GL_TEXTURE_2D, x);
            glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA16F, tw, th, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
    }
    glActiveTexture (GL_TEXTURE5); glBindTexture (GL_TEXTURE_2D, tex[(size_t) unit].id); glGenerateMipmap (GL_TEXTURE_2D);
    const int ew = tex[(size_t) unit].w, eh = tex[(size_t) unit].h;
    resize (4, ew, eh); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    auto& E = progs["edges"]; glUseProgram (E.id); glUniform1i (E ("uCur"), 5); aim (tex[4].id, ew, eh); glDrawArrays (GL_TRIANGLES, 0, 3);
    auto& P = progs["resolve"]; glUseProgram (P.id);
    glActiveTexture (GL_TEXTURE6); glBindTexture (GL_TEXTURE_2D, H.t[0]);
    glUniform1i (P ("uCur"), 4); glUniform1i (P ("uHist"), 6); glUniform2f (P ("uOut"), (float) w, (float) h);
    glUniform2f (P ("uJit"), temporal ? jit[0] : 0.f, temporal ? jit[1] : 0.f); glUniform1f (P ("uFresh"), fresh ? 1.f : 0.f);
    aim (H.t[1], w, h); glDrawArrays (GL_TRIANGLES, 0, 3); std::swap (H.t[0], H.t[1]);
    auto& B = progs["bloom"]; const int bw = std::max (8, w >> 3), bh = std::max (8, h >> 3);
    glUseProgram (B.id); glUniform1i (B ("uCur"), 5); glUniform2f (B ("uOut"), (float) bw, (float) bh);
    aim (H.t[2], bw, bh); glDrawArrays (GL_TRIANGLES, 0, 3);
    return H;
}

unsigned int Renderer::fluid (PanelDyn& d, int slot)
{
    constexpr int NA = 192, NBt = 384;
    auto it = sims.find (slot);
    if (it == sims.end())
    {
        Sim s; for (int i = 0; i < 2; ++i) { s.a[i] = makeSim (NA, 0, 0, 1, 0); s.b[i] = makeSim (NBt, .3f, .3f, 0, 0); }
        it = sims.emplace (slot, s).first;
    }
    auto& s = it->second;
    auto bind = [] (GLenum unit, unsigned int t) { glActiveTexture (GL_TEXTURE0 + unit); glBindTexture (GL_TEXTURE_2D, t); };
    for (auto& k : d.steps)
    {
        auto& A = progs["simA"]; glUseProgram (A.id);
        glUniform4fv (A ("uE[0]"), 3, k.E); glUniform3fv (A ("uF[0]"), 3, k.G); glUniform1f (A ("uVisc"), k.visc); glUniform1i (A ("uA"), 5);
        for (int i = 0; i < 2; ++i) { bind (5, s.a[0]); aim (s.a[1], NA, NA); glDrawArrays (GL_TRIANGLES, 0, 3); std::swap (s.a[0], s.a[1]); }
        auto& B = progs["simB"]; glUseProgram (B.id);
        glUniform4fv (B ("uE[0]"), 3, k.E); glUniform3fv (B ("uF[0]"), 3, k.G); glUniform1i (B ("uA"), 5); glUniform1i (B ("uBt"), 6); glUniform1f (B ("uBass"), k.bass);
        for (int i = 0; i < 2; ++i)
        {
            if (i == 0) glUniform4fv (B ("uDrop"), 1, k.drop); else glUniform4f (B ("uDrop"), 0, 0, 1, 0);
            bind (5, s.a[0]); bind (6, s.b[0]); aim (s.b[1], NBt, NBt); glDrawArrays (GL_TRIANGLES, 0, 3); std::swap (s.b[0], s.b[1]);
        }
    }
    d.steps.clear();
    return s.b[0];
}

void Renderer::setUniforms (Prog& P, const PanelParams& p, const PanelDyn& d, int w, int h, float zoom, float light)
{
    glUniform2f (P ("uRes"), (float) w, (float) h); glUniform2f (P ("uJit"), jit[0], jit[1]);
    glUniform1f (P ("uT"), d.t); glUniform1f (P ("uHit"), d.hit); glUniform1f (P ("uSpr"), d.spr); glUniform1f (P ("uGira"), d.gira);
    // a Intensita' alta le forme isolate si allargano: l'inquadratura arretra quel tanto che basta
    const float fit = 1 - (p.mod == 1 ? .07f : p.mod == 0 || p.mod == 2 || p.mod == 6 ? .13f : 0.f) * juce::jlimit (0.f, 1.f, (p.intensity - .7f) / .3f);
    glUniform1f (P ("uZoom"), zoom * std::pow (2.f, (p.zoom - .5f) * 2.f) * fit); glUniform1f (P ("uLight"), light); glUniform1i (P ("uMat"), p.mat);
    glUniform4fv (P ("uB"), 1, d.b.data()); 
    float sp[32];      // sfumato tra bande vicine, cosi' le superfici non hanno gradini
    for (int i = 0; i < 32; ++i) { float a = 0, g = 0; for (int k = -5; k <= 5; ++k) { const float e = std::exp ((float) (-k * k) / 8); a += d.spec[(size_t) juce::jlimit (0, 31, i + k)] * e; g += e; } sp[i] = a / g * 1.15f; }
    glUniform1fv (P ("uSpec[0]"), 32, sp);
    glUniform4fv (P ("uBl[0]"), PanelDyn::NB, d.bl.data()); glUniform4fv (P ("uImp"), 1, d.imp.data());
}

void Renderer::module (const PanelParams& p, PanelDyn& d, int slot, int unit, int w, int h, float zoom, float light)
{
    const auto& id = ids[p.mod]; unsigned int sim = 0;
    if (simIds.contains (id)) sim = fluid (d, slot); else d.steps.clear();
    const bool field = fieldIds.contains (id);
    if (field)   // il rilievo si calcola una volta in una mappa, poi si legge
    {
        auto& K = progs["bake:" + id]; glUseProgram (K.id);
        glActiveTexture (GL_TEXTURE7); glBindTexture (GL_TEXTURE_2D, 0);
        if (sim != 0) { glActiveTexture (GL_TEXTURE6); glBindTexture (GL_TEXTURE_2D, sim); glUniform1i (K ("uSimB"), 6); }
        setUniforms (K, p, d, w, h, zoom, light);
        aim (heightMap, 384, 384); glDrawArrays (GL_TRIANGLES, 0, 3);
    }
    auto& P = progs[id];
    glUseProgram (P.id);
    if (field) { glActiveTexture (GL_TEXTURE7); glBindTexture (GL_TEXTURE_2D, heightMap); glUniform1i (P ("uHm"), 7); }
    if (sim != 0) { glActiveTexture (GL_TEXTURE6); glBindTexture (GL_TEXTURE_2D, sim); glUniform1i (P ("uSimB"), 6); }
    aim (tex[(size_t) unit].id, w, h);
    setUniforms (P, p, d, w, h, zoom, light);
    float c[12];
    for (int i = 0; i < 4; ++i)
    {
        auto k = Core::colour (p.pal, i);
        c[i * 3] = std::pow (k.getFloatRed(), 2.2f); c[i * 3 + 1] = std::pow (k.getFloatGreen(), 2.2f); c[i * 3 + 2] = std::pow (k.getFloatBlue(), 2.2f);
    }
    glUniform3fv (P ("uC[0]"), 4, c);
    glDrawArrays (GL_TRIANGLES, 0, 3);
}

Renderer::Rects Renderer::layoutRects (int n, float w, float h)
{
    const float ms = std::min (w, h), X = w / ms, Y = h / ms;
    if (n == 0) return { { 0, 0, X, Y } };
    const float m = .055f, g = .035f, ax = X - m, ay = Y - m, hx = (ax - g) / 2, hy = (ay - g) / 2, cx = (ax + g) / 2, cy = (ay + g) / 2;
    const bool wide = w >= h;
    if (n == 1) return wide ? Rects { { -cx, 0, hx, ay }, { cx, 0, hx, ay } } : Rects { { 0, cy, ax, hy }, { 0, -cy, ax, hy } };
    if (n == 2)
    {
        const float s = wide ? ax : ay, a = s * .6f - g / 2, b = s * .4f - g / 2;
        return wide ? Rects { { -ax + a, 0, a, ay }, { ax - b, cy, b, hy }, { ax - b, -cy, b, hy } }
                    : Rects { { 0, ay - a, ax, a }, { -cx, -ay + b, hx, b }, { cx, -ay + b, hx, b } };
    }
    return { { -cx, cy, hx, hy }, { cx, cy, hx, hy }, { -cx, -cy, hx, hy }, { cx, -cy, hx, hy } };
}

void Renderer::render (const Scene& S, Dyns& dyn, int simSlot, int W, int H, float q, double time, unsigned int target)
{
    glDisable (GL_BLEND); glDisable (GL_DEPTH_TEST); glDisable (GL_SCISSOR_TEST); glDisable (GL_CULL_FACE); glDisable (GL_FRAMEBUFFER_SRGB);
    glBindVertexArray (vao);
    auto R = layoutRects (S.layout, (float) W, (float) H);
    const float ms = (float) std::min (W, H), mv = S.move, t = (float) time; const bool one = R.size() == 1;
    float Q[16] {}, Pp[16] {}; const Hist* res[4] {};
    if (temporal)
    {
        auto halton = [] (int i, int b) { float f = 1, x = 0; while (i > 0) { f /= (float) b; x += f * (float) (i % b); i /= b; } return x - .5f; };
        const int k = 1 + frames[simSlot]++ % 16; jit[0] = halton (k, 2); jit[1] = halton (k, 3);
    }
    else { jit[0] = jitter[0]; jit[1] = jitter[1]; }
    for (size_t i = 0; i < R.size(); ++i)
    {
        auto& d = dyn[i]; auto& r = R[i]; const float f = (float) i;
        const int w = std::max (16, juce::roundToInt (r[2] * ms * q)), h = std::max (16, juce::roundToInt (r[3] * ms * q));
        resize ((int) i, w, h);
        module (S.p[i], d, simSlot + (int) i, (int) i, w, h, 1 + mv * .14f * d.spr, (S.light - .5f) * 4 + d.t * .1f * S.light + .35f * mv * d.spr);
        res[i] = &resolve (simSlot + (int) i, (int) i, std::max (16, juce::roundToInt (r[2] * ms)), std::max (16, juce::roundToInt (r[3] * ms)));
        if (! one && S.drift != 0)   // fermi di base: oscillano solo se richiesto
        {
            const float s = i % 2 ? -1.f : 1.f;
            Q[i * 4] = mv * (.16f * std::sin (t * .5f + f * 2.1f) + .12f * d.spr * std::sin (f * 3.7f));
            Q[i * 4 + 1] = mv * (.2f * std::sin (t * .41f + f * 1.7f + 1) + .16f * s * d.spr);
            Q[i * 4 + 2] = mv * (.28f * d.spr - .12f);
            r[1] += mv * .03f * std::sin (t * .6f + f * 2.6f);
        }
        for (size_t k = 0; k < 4; ++k) Pp[i * 4 + k] = r[k];
    }
    glBindFramebuffer (GL_FRAMEBUFFER, target); glViewport (0, 0, W, H);
    auto& P = progs["composite"]; glUseProgram (P.id);
    const char* names[] { "uTex0", "uTex1", "uTex2", "uTex3" };
    const char* blooms[] { "uBlo0", "uBlo1", "uBlo2", "uBlo3" };
    for (int i = 0; i < 4; ++i)
    {
        glActiveTexture (GL_TEXTURE0 + (GLenum) i); glBindTexture (GL_TEXTURE_2D, res[std::min (i, (int) R.size() - 1)]->t[0]);
        glActiveTexture (GL_TEXTURE8 + (GLenum) i); glBindTexture (GL_TEXTURE_2D, res[std::min (i, (int) R.size() - 1)]->t[2]); glUniform1i (P (blooms[i]), 8 + i);
        glUniform1i (P (names[i]), i);
    }
    const auto a = Core::colour (S.p[0].pal, 0), b = Core::colour (S.p[0].pal, 1);
    auto mixc = [] (float x, float y) { return x * .28f + y * .5f; };
    const juce::Colour bgs[] { juce::Colours::black, juce::Colour::fromFloatRGBA (mixc (b.getFloatRed(), a.getFloatRed()), mixc (b.getFloatGreen(), a.getFloatGreen()), mixc (b.getFloatBlue(), a.getFloatBlue()), 1.f), juce::Colour (0xfff5f5f2), juce::Colour (0xff00b040) };
    const auto bg = bgs[S.bg];
    glUniform2f (P ("uRes"), (float) W, (float) H); glUniform4fv (P ("uP[0]"), 4, Pp); glUniform4fv (P ("uQ[0]"), 4, Q);
    glUniform1i (P ("uN"), (int) R.size()); glUniform3f (P ("uBg"), bg.getFloatRed(), bg.getFloatGreen(), bg.getFloatBlue());
    glUniform1f (P ("uGlow"), S.glow * 2); glUniform1f (P ("uLens"), S.lens); glUniform1i (P ("uMir"), S.mir);
    glUniform1f (P ("uTime"), (float) std::fmod (time, 100.0)); glUniform1f (P ("uRound"), one ? 0.f : .03f);
    glDrawArrays (GL_TRIANGLES, 0, 3);
    glActiveTexture (GL_TEXTURE0); glBindTexture (GL_TEXTURE_2D, 0); glUseProgram (0); glBindVertexArray (0);
}

const juce::uint8* Renderer::renderToPixels (const Scene& S, Dyns& dyn, int simSlot, int w, int h, double time)
{
    if (out.w != w || out.h != h)
    {
        out.w = w; out.h = h;
        glActiveTexture (GL_TEXTURE0); glBindTexture (GL_TEXTURE_2D, out.id);
        glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glBindFramebuffer (GL_FRAMEBUFFER, outFb);
        glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, out.id, 0);
    }
    render (S, dyn, simSlot, w, h, 1.f, time, outFb);
    pixels.resize ((size_t) w * (size_t) h * 4);
    glBindFramebuffer (GL_FRAMEBUFFER, outFb);
    glPixelStorei (GL_PACK_ALIGNMENT, 1);
    glReadPixels (0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    return pixels.data();
}

static void sizeTarget (unsigned int fbo, unsigned int id, int w, int h, GLenum fmt, GLenum type)
{
    glActiveTexture (GL_TEXTURE0); glBindTexture (GL_TEXTURE_2D, id);
    glTexImage2D (GL_TEXTURE_2D, 0, (GLint) (fmt == GL_HALF_FLOAT ? GL_RGBA16F : GL_RGBA8), w, h, 0, GL_RGBA, type, nullptr);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindFramebuffer (GL_FRAMEBUFFER, fbo); glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, id, 0);
}

void Renderer::copyPass (unsigned int src, int w, int h, bool flip, float alphaOne)
{
    glViewport (0, 0, w, h); glUseProgram (copyProg); glBindVertexArray (vao);
    glActiveTexture (GL_TEXTURE0); glBindTexture (GL_TEXTURE_2D, src); glUniform1i (copyT, 0); glUniform1i (copyF, flip ? 1 : 0); glUniform1f (copyA, alphaOne);
    glDrawArrays (GL_TRIANGLES, 0, 3);
    glBindTexture (GL_TEXTURE_2D, 0); glUseProgram (0); glBindVertexArray (0);
}

void Renderer::beginFrame (int w, int h)
{
    if (acc.w != w || acc.h != h) { acc.w = w; acc.h = h; sizeTarget (accFb, acc.id, w, h, GL_HALF_FLOAT, GL_HALF_FLOAT); }
    glBindFramebuffer (GL_FRAMEBUFFER, accFb); glViewport (0, 0, w, h); glClearColor (0, 0, 0, 0); glClear (GL_COLOR_BUFFER_BIT);
}

// ogni sottofotogramma passa dagli 8 bit come prima, poi si somma col suo peso: stesso risultato della media sul processore
void Renderer::addSubframe (const Scene& S, Dyns& dyn, int simSlot, int w, int h, double time, float weight)
{
    if (out.w != w || out.h != h) { out.w = w; out.h = h; sizeTarget (outFb, out.id, w, h, GL_UNSIGNED_BYTE, GL_UNSIGNED_BYTE); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); }
    render (S, dyn, simSlot, w, h, 1.f, time, outFb);
    glBindFramebuffer (GL_FRAMEBUFFER, accFb);
    glEnable (GL_BLEND); glBlendEquation (GL_FUNC_ADD); glBlendColor (0, 0, 0, weight); glBlendFunc (GL_CONSTANT_ALPHA, GL_ONE);
    copyPass (out.id, w, h, false, 0.f);
    glDisable (GL_BLEND);
}

void Renderer::endFrame()
{
    const int w = acc.w, h = acc.h; const auto bytes = (GLsizeiptr) w * h * 4;
    if (pack.w != w || pack.h != h)
    {
        pack.w = w; pack.h = h; sizeTarget (packFb, pack.id, w, h, GL_UNSIGNED_BYTE, GL_UNSIGNED_BYTE); pboHead = pboUsed = 0;
        for (auto b : pbo) { glBindBuffer (GL_PIXEL_PACK_BUFFER, b); glBufferData (GL_PIXEL_PACK_BUFFER, bytes, nullptr, GL_STREAM_READ); }
        glBindBuffer (GL_PIXEL_PACK_BUFFER, 0);
    }
    glBindFramebuffer (GL_FRAMEBUFFER, packFb); copyPass (acc.id, w, h, true, 1.f);
    if (pboUsed == 3) return;   // non succede: chi chiama legge prima di riempire
    glBindBuffer (GL_PIXEL_PACK_BUFFER, pbo[(pboHead + pboUsed) % 3]); glPixelStorei (GL_PACK_ALIGNMENT, 4);
    glReadPixels (0, 0, w, h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, nullptr);
    glBindBuffer (GL_PIXEL_PACK_BUFFER, 0); ++pboUsed;
}

bool Renderer::takePixels (std::vector<juce::uint8>& dst, bool drain)
{
    if (pboUsed == 0 || (pboUsed < 2 && ! drain)) return false;
    const auto bytes = (size_t) pack.w * (size_t) pack.h * 4; dst.resize (bytes);
    glBindBuffer (GL_PIXEL_PACK_BUFFER, pbo[pboHead]);
    if (auto* p = glMapBufferRange (GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr) bytes, GL_MAP_READ_BIT)) { std::memcpy (dst.data(), p, bytes); glUnmapBuffer (GL_PIXEL_PACK_BUFFER); }
    else std::fill (dst.begin(), dst.end(), (juce::uint8) 0);
    glBindBuffer (GL_PIXEL_PACK_BUFFER, 0); pboHead = (pboHead + 1) % 3; --pboUsed;
    return true;
}

void Renderer::blitLast (int w, int h, unsigned int target)
{
    glBindFramebuffer (GL_READ_FRAMEBUFFER, outFb); glBindFramebuffer (GL_DRAW_FRAMEBUFFER, target);
    glBlitFramebuffer (0, 0, out.w, out.h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer (GL_FRAMEBUFFER, target);
}
