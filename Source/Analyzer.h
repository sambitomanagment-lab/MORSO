#pragma once
#include "Core.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Stessa matematica di web/engine.js.
class Analyzer
{
public:
    static constexpr int N = 2048;
    std::array<float, 32> spec {};
    std::array<float, 64> wave {};
    std::array<float, 4> b {};
    float hit = 0;

    explicit Analyzer (double sampleRate) : sr ((float) sampleRate), re (N), im (N), win (N)
    {
        for (int i = 0; i < N; ++i) win[(size_t) i] = .5f - .5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (N - 1));
        for (int i = 0; i < 33; ++i) edge[(size_t) i] = 35.f * std::pow (15000.f / 35.f, (float) i / 32.f);
    }

    void process (const float* x, float dt, float gain)   // x: ultimi N campioni mono
    {
        using std::max; using std::min;
        float mx = 0; for (int i = 0; i < N; ++i) mx = max (mx, std::abs (x[i]));
        wpk = max (max (mx, wpk * std::exp (-dt * .5f)), .02f);
        for (int i = 0; i < 64; ++i) { float s = 0; for (int k = 0; k < 16; ++k) s += x[N - 1024 + i * 16 + k]; wave[(size_t) i] = s / 16.f / wpk; }
        for (size_t i = 0; i < N; ++i) { re[i] = x[i] * win[i]; im[i] = 0; }
        fft();
        const float hz = sr / N;
        auto mag = [this] (int k) { return std::hypot (re[(size_t) k], im[(size_t) k]) * 4.f / N; };
        float top = 0, v[32];
        for (int i = 0; i < 32; ++i)
        {
            const float lo = edge[(size_t) i], hi = edge[(size_t) i + 1], a = lo / hz, c = hi / hz; float m = 0;
            if (c - a < 1.5f) { const float q = (a + c) / 2; const int k = (int) q; m = mag (k) * (1 - q + (float) k) + mag (k + 1) * (q - (float) k); }
            else for (int k = (int) std::ceil (a); k <= c && k < N / 2; ++k) m = max (m, mag (k));
            const float f = std::sqrt (lo * hi), dB = 20.f * std::log10 (m + 1e-7f) + 9.f * std::log10 (f / 300.f + .3f);
            v[i] = juce::jlimit (0.f, 1.f, (dB + 58.f) / 50.f); top = max (top, v[i]);
        }
        peak = max (max (top, peak * std::exp (-dt * .12f)), .3f);
        const float g = .4f + 1.2f * gain;
        for (int i = 0; i < 32; ++i) spec[(size_t) i] = juce::jlimit (0.f, 1.2f, std::pow (v[i] / peak, 2.2f) * g);
        auto avg = [this] (int p, int q) { float s = 0; for (int i = p; i < q; ++i) s += spec[(size_t) i]; return s / (float) (q - p); };
        const float lo = avg (0, 7), mi = avg (10, 21), hi = avg (24, 31);
        b = { lo, mi * 1.25f, hi * 1.3f, juce::jlimit (0.f, 1.2f, lo * .45f + mi * .6f + hi * .35f) };
        float e = 0; const int kb = juce::roundToInt (130.f / hz); for (int k = 1; k <= kb; ++k) e += mag (k);
        bmax = max (max (e, bmax * std::exp (-dt * .15f)), .004f);
        hit = juce::jlimit (0.f, 1.f, (e - slow * 1.2f) / bmax * 1.7f) * min (1.2f, g);
        slow += (e - slow) * (1 - std::exp (-dt * 5.f));
    }

private:
    float sr, peak = .4f, wpk = .1f, slow = 0, bmax = .02f;
    std::array<float, 33> edge {};
    std::vector<float> re, im, win;

    void fft()
    {
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit;
            if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        }
        for (int L = 2; L <= N; L <<= 1)
        {
            const double a = -juce::MathConstants<double>::twoPi / L, wr = std::cos (a), wi = std::sin (a); const int H = L / 2;
            double cr = 1, ci = 0;
            for (int k = 0; k < H; ++k)
            {
                const float c = (float) cr, s = (float) ci;
                for (int i = k; i < N; i += L)
                {
                    const auto p = (size_t) i, q = (size_t) (i + H);
                    const float xr = re[q] * c - im[q] * s, xi = re[q] * s + im[q] * c;
                    re[q] = re[p] - xr; im[q] = im[p] - xi; re[p] += xr; im[p] += xi;
                }
                const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
            }
        }
    }
};

// Corpo fluido di un pannello: inviluppi, molla con inerzia, gocce con massa, impatti.
struct PanelDyn
{
    static constexpr int NB = 12;
    static constexpr float simDt = 1.f / 60;
    struct SimStep { float E[12], G[9], drop[4], bass, visc; };

    float t, hit = 0, raw = 0, spr = 0, sx = 0, sv = 0, sj = 0, h0 = 0, gira = 0, gv = 0, gj = 0, cool = 0, acc = 0; int n = 0;
    std::array<float, 4> b {}, imp { 9, 0, 9, 0 }, drop { .5f, .5f, .05f, 0 };
    std::array<float, 32> spec {}, ms {}, s0 {};
    std::array<float, 4> m4 {}, b0 {}; std::array<float, NB * 3> bj {};
    std::array<float, NB * 4> bl {}; std::array<float, NB * 3> bv {}, dir {};
    std::vector<SimStep> steps;

    explicit PanelDyn (int i = 0) : t ((float) i * 11.3f + 4.f)
    {
        for (size_t k = 0; k < NB; ++k)
        {
            const float y = 1 - 2 * ((float) k + .5f) / NB, r = std::sqrt (1 - y * y), a = (float) k * 2.399963f;
            dir[k * 3] = std::cos (a) * r; dir[k * 3 + 1] = y; dir[k * 3 + 2] = std::sin (a) * r;
            for (size_t j = 0; j < 3; ++j) bl[k * 4 + j] = dir[k * 3 + j] * .7f;
            bl[k * 4 + 3] = .3f;
        }
        steps.reserve (8);
    }

    void step (const Analyzer& A, const PanelParams& p, float dt)
    {
        using std::sin; using std::cos; using std::exp;
        // Intensita': quanto resta del fondo (A0), quanto esplode il colpo (P), quanta spinta (J).
        // Densita': da scattante a viscoso, con un rapporto di 30-50 a 1.
        const float q = p.intensity, d = p.flu, at = 1 - exp (-dt / (.007f * std::pow (28.f, d))), rl = 1 - exp (-dt / (.045f * std::pow (30.f, d))), sl = 1 - exp (-dt / .45f);
        const float A0 = 1.05f * q, P = 4.2f * std::pow (q, 2.4f), J = .35f + 2.6f * q * q;
        auto f = [=] (float c, float x) { return c + (x - c) * (x > c ? at : rl); };
        auto go = [=] (float x, float slow) { const float v = x * A0 * (1 - .5f * q) + std::max (0.f, x - slow * .92f) * P; return v < .8f ? v : .8f + .75f * (1 - exp ((.8f - v) / .75f)); };
        const float r2 = 1 - exp (-dt / (.022f + .02f * d));   // secondo stadio: nessun salto fra un fotogramma e l'altro
        static constexpr float R[4][2] { { 0, 31 }, { 0, 8 }, { 9, 21 }, { 21, 31 } };
        for (size_t i = 0; i < 32; ++i)
        {
            const float x = R[p.src][0] + (R[p.src][1] - R[p.src][0]) * (float) i / 31.f; const int k = std::min (30, (int) x); const float u = x - (float) k;
            const float v = A.spec[(size_t) k] * (1 - u) + A.spec[(size_t) k + 1] * u; s0[i] = f (s0[i], go (v, ms[i])); spec[i] += (s0[i] - spec[i]) * r2; ms[i] += (v - ms[i]) * sl;
        }
        static constexpr float w4[4] { 1, .8f, .8f, .95f };
        auto tr = [&] (size_t i) { return juce::jlimit (0.f, 1.f, (A.b[i] - m4[i] * 1.12f - .03f) * 2.6f); };
        const float now = std::min (1.2f, p.src == 0 ? std::max (A.hit, std::max (.8f * tr (1), .6f * tr (2))) : p.src == 1 ? A.hit : tr ((size_t) p.src - 1));
        for (size_t i = 0; i < 4; ++i)
        {
            const size_t s = p.src == 0 ? i : (size_t) p.src - 1; const float g = p.src == 0 ? 1.f : w4[i];
            b0[i] = f (b0[i], go (A.b[s] * g, m4[s] * g)); b[i] += (b0[i] - b[i]) * r2;
        }
        for (size_t i = 0; i < 4; ++i) m4[i] += (A.b[i] - m4[i]) * sl;
        h0 = f (h0, std::min (1.5f, now * (.2f + 1.5f * q))); hit += (h0 - hit) * r2;
        const float w = 26 - 20 * d, z = .07f + .4f * d;
        cool -= dt; imp[0] += dt; imp[2] += dt;
        if (now > .2f && now > raw + .04f && cool <= 0 && q > 0)
        {
            const float k = now * J, kc = std::min (2.f, k); cool = .07f + .12f * d; imp = { 0, kc, imp[0], imp[1] }; sj += k * w * (.5f - .14f * d); gj += now * q * q * (4.2f - 2.2f * d);
            for (size_t i = 0; i < NB; ++i) for (size_t j = 0; j < 3; ++j)
                bj[i * 3 + j] += (dir[i * 3 + j] * .5f + bl[i * 4 + j] * .5f) * k * (3.4f - 2 * d) * (.55f + .9f * (float) ((i * 7) % 5) / 4);
            ++n; drop = { .5f + .17f * sin ((float) n * 2.4f), .5f + .17f * cos ((float) n * 1.7f), .085f + .025f * kc, .05f * kc };
        }
        raw = now;
        const float sp = (.1f + 1.5f * p.vel) * (.45f + .6f * b[3] + 4.2f * q * q * hit * (1 - .6f * d)), sw = std::min (2.5f, sp); t += dt * sp;
        const int m = std::max (1, (int) std::ceil (dt * 240 - 1e-4f)); const float h = dt / (float) m;
        const float dm = exp (-h * (1.2f + 4 * d)), pull = 30 - 24 * d, rr = 1 - exp (-h * (22 - 14 * d)), rj = 1 - exp (-h / .026f), gd = exp (-h * (6 - 2.5f * d));
        for (int c = 0; c < m; ++c)
        {
            // la spinta del colpo si scarica in qualche fotogramma, non tutta in uno
            const float dj = sj * rj, dg = gj * rj; sj -= dj; gj -= dg; gv = (gv + dg) * gd; gira += h * gv; for (size_t i = 0; i < NB * 3; ++i) { const float u = bj[i] * rj; bj[i] -= u; bv[i] += u; }
            sv += dj + h * ((.25f * std::min (1.5f, b[0]) - sx) * w * w - 2 * z * w * sv); sx += h * sv; spr = (sx > 0 ? 1.1f : 1.5f) * std::tanh (sx / 1.1f);
            for (size_t i = 0; i < NB; ++i)
            {
                const float g = (float) i, x = bl[i * 4], y = bl[i * 4 + 1], zz = bl[i * 4 + 2], e = std::min (1.5f, spec[i * 31 / NB]), o = .42f + .5f * e;
                const float cx = dir[i * 3] * o + .34f * sin (t * .9f + g * 1.7f), cy = dir[i * 3 + 1] * o + .3f * sin (t * .7f + g * 2.3f), cz = dir[i * 3 + 2] * o + .34f * cos (t * .8f + g * 1.3f);
                bv[i * 3] = (bv[i * 3] + h * ((cx - x) * pull + zz * 1.6f * sw)) * dm;
                bv[i * 3 + 1] = (bv[i * 3 + 1] + h * (cy - y) * pull) * dm;
                bv[i * 3 + 2] = (bv[i * 3 + 2] + h * ((cz - zz) * pull - x * 1.6f * sw)) * dm;
                const float dist = std::sqrt (x * x + y * y + zz * zz), brake = dist > 1.15f ? exp (-h * (dist - 1.15f) * 30) : 1.f;
                for (size_t j = 0; j < 3; ++j) { bv[i * 3 + j] *= brake; bl[i * 4 + j] += h * bv[i * 3 + j]; }
                bl[i * 4 + 3] += (.2f + .14f * (float) ((i * 5) % 7) / 6 + .2f * e + .03f * spr - bl[i * 4 + 3]) * rr;
            }
        }
        // passi a tempo fisso per la simulazione sulla GPU
        acc = std::min (acc + dt * (.5f + p.vel), simDt * 4);
        while (acc >= simDt)
        {
            acc -= simDt; SimStep s;
            const float en[3] { b[0] * .8f + hit * 1.1f, b[1], b[2] }, mm[3] { 17, 15, 12 }, rad[3] { .075f, .055f, .04f };
            for (int i = 0; i < 3; ++i)
            {
                const float g = (float) i, e = std::min (2.8f, en[i]), a = t * (.5f + .23f * g) + g * 2.1f, dr = t * (.9f + .3f * g) + g * 2.6f + (float) n * 1.9f;
                s.E[i * 4] = .5f + .25f * sin (a) * cos (a * .37f + g); s.E[i * 4 + 1] = .5f + .25f * cos (a * .83f + g); s.E[i * 4 + 2] = cos (dr) * e * mm[i]; s.E[i * 4 + 3] = sin (dr) * e * mm[i];
                s.G[i * 3] = rad[i] * (.8f + .5f * e); s.G[i * 3 + 1] = e; s.G[i * 3 + 2] = 0;
            }
            std::copy (drop.begin(), drop.end(), s.drop); drop[3] = 0; s.bass = std::min (1.6f, b[0]); s.visc = .2f + .75f * p.flu;
            if (steps.size() >= 6) steps.erase (steps.begin());
            steps.push_back (s);
        }
    }
};
