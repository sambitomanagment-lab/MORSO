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

    float t, hit = 0, raw = 0, spr = 0, sv = 0, cool = 0, acc = 0; int n = 0;
    std::array<float, 4> b {}, imp { 9, 0, 9, 0 }, drop { .5f, .5f, .05f, 0 };
    std::array<float, 32> spec {};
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
        const float F = p.flu * p.flu, at = 1 - exp (-dt / (.012f + .12f * F)), rl = 1 - exp (-dt / (.1f + .9f * F)), I = p.intensity * 1.3f;
        auto f = [=] (float c, float x) { return c + (x - c) * (x > c ? at : rl); };
        static constexpr float R[4][2] { { 0, 31 }, { 0, 8 }, { 9, 21 }, { 21, 31 } };
        for (int i = 0; i < 32; ++i)
        {
            const float x = R[p.src][0] + (R[p.src][1] - R[p.src][0]) * (float) i / 31.f; const int k = std::min (30, (int) x); const float u = x - (float) k;
            spec[(size_t) i] = f (spec[(size_t) i], (A.spec[(size_t) k] * (1 - u) + A.spec[(size_t) k + 1] * u) * I);
        }
        static constexpr float w4[4] { 1, .8f, .8f, .95f }; const float old = b[0];
        for (size_t i = 0; i < 4; ++i) b[i] = f (b[i], (p.src == 0 ? A.b[i] : A.b[(size_t) p.src - 1] * w4[i]) * I);
        const float now = (p.src < 2 ? A.hit : juce::jlimit (0.f, 1.f, (A.b[(size_t) p.src - 1] - old / std::max (I, .01f)) * 1.5f)) * I;
        hit = f (hit, now);
        cool -= dt; imp[0] += dt; imp[2] += dt;
        if (now > .28f && now > raw + .04f && cool <= 0)
        {
            const float k = std::min (1.2f, now); cool = .14f; imp = { 0, k, imp[0], imp[1] }; sv += k * (9 - 4 * p.flu);
            for (size_t i = 0; i < NB; ++i) for (size_t j = 0; j < 3; ++j)
                bv[i * 3 + j] += (dir[i * 3 + j] * .5f + bl[i * 4 + j] * .5f) * k * (3.1f - 1.6f * p.flu) * (.55f + .9f * (float) ((i * 7) % 5) / 4);
            ++n; drop = { .5f + .17f * sin ((float) n * 2.4f), .5f + .17f * cos ((float) n * 1.7f), .085f + .03f * k, .05f * k };
        }
        raw = now;
        const float sp = (.1f + 1.5f * p.vel) * (.5f + .8f * b[3]); t += dt * sp;
        const int m = std::max (1, (int) std::ceil (dt * 240 - 1e-4f)); const float h = dt / (float) m, w = 17 - 9 * p.flu, z = .17f + .25f * p.flu;
        const float dm = exp (-h * (1.5f + 2.5f * p.flu)), pull = 15 - 5 * p.flu, rr = 1 - exp (-h * 14);
        for (int q = 0; q < m; ++q)
        {
            sv += h * ((.25f * b[0] - spr) * w * w - 2 * z * w * sv); spr = juce::jlimit (-1.6f, 1.6f, spr + h * sv);
            for (size_t i = 0; i < NB; ++i)
            {
                const float g = (float) i, x = bl[i * 4], y = bl[i * 4 + 1], zz = bl[i * 4 + 2], e = spec[i * 31 / NB], o = .42f + .5f * e;
                const float cx = dir[i * 3] * o + .34f * sin (t * .9f + g * 1.7f), cy = dir[i * 3 + 1] * o + .3f * sin (t * .7f + g * 2.3f), cz = dir[i * 3 + 2] * o + .34f * cos (t * .8f + g * 1.3f);
                bv[i * 3] = (bv[i * 3] + h * ((cx - x) * pull + zz * 1.6f * sp)) * dm;
                bv[i * 3 + 1] = (bv[i * 3 + 1] + h * (cy - y) * pull) * dm;
                bv[i * 3 + 2] = (bv[i * 3 + 2] + h * ((cz - zz) * pull - x * 1.6f * sp)) * dm;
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
                const float g = (float) i, e = en[i], a = t * (.5f + .23f * g) + g * 2.1f, dr = t * (.9f + .3f * g) + g * 2.6f + (float) n * 1.9f;
                s.E[i * 4] = .5f + .25f * sin (a) * cos (a * .37f + g); s.E[i * 4 + 1] = .5f + .25f * cos (a * .83f + g); s.E[i * 4 + 2] = cos (dr) * e * mm[i]; s.E[i * 4 + 3] = sin (dr) * e * mm[i];
                s.G[i * 3] = rad[i] * (.8f + .5f * e); s.G[i * 3 + 1] = e; s.G[i * 3 + 2] = 0;
            }
            std::copy (drop.begin(), drop.end(), s.drop); drop[3] = 0; s.bass = b[0]; s.visc = .35f + .5f * p.flu;
            if (steps.size() >= 6) steps.erase (steps.begin());
            steps.push_back (s);
        }
    }
};
