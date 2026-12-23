/* SPDX-License-Identifier: MPL-2.0
 * HEILANDZACK - a pipe organ, every pipe computed. No samples.
 * A pipe is a set of overtones with measured levels; each builds up in its own measured way, breathes on its own,
 * and hangs on one common wind that gives way when many pipes speak. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
#include <memory>
namespace hz
{
#include "pipes.inc"
#include "nave.inc"
constexpr float TAU = 6.28318530718f;
struct Rng { uint32_t s = 0x1234567u; float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.f / 16777216.f); } float bi() { return 2 * uni() - 1; } };
static const float TA[12] = {0, .008f, .016f, .026f, .038f, .052f, .070f, .095f, .130f, .180f, .260f, .400f};
constexpr int BL = 32, KM = 40;
struct Stop { int rank; float semis; float gain; float cents; int div; float bright; };   /* semis: 0 = 8', -12 = 16', 12 = 4'; div 0 great, 1 swell, 2 pedal */

struct Pipe {
    static constexpr int TB = 1024; float tube[TB]; int tl = 0, ti = 0; float blow = 0, puff = 0, tz = 0, gust = 0, dk = 0, dkA = .2f, dk2 = 0, noble = 0, tau = .1f, calmPh = 0;   /* the wind you hear: it blows through the pipe and takes on its note */
    alignas(32) float re[KM], im[KM], cr[KM], ci[KM], amp[KM], inc[KM], goal[KM], rnd[KM], un[KM];
    float att[KM][12]; float f = 0, t = 0, late = 0, gl = 0, gr = 0, speed = 1, rel = 0, relA = 0, wind = 0, lvl = 1, n1 = 0, n2 = 0, nf = 0, nq = 0, draw = 0, glide = 0, breath = 0; int K = 0, key = -1, stop = -1, div = 0; bool on = false, live = false; Rng r;
    void start(const Stop &s, int stopIx, int keyNo, float sr, float touch, Rng &g, uint32_t place, const std::vector<Pipe> &all, float airy = 0, float slow = 1, float noble_ = 0, const float *room = nullptr)
    {
        r.s = g.s * 2654435761u + 77u; g.uni(); if (!r.s) r.s = 1; Rng own; own.s = place * 2654435761u + 12345u; own.uni(); own.uni();   /* what belongs to this pipe for good: always the same */
        const float p = (float)keyNo + s.semis; const Rank &R = RANKS[s.rank]; int b = 0; while (b < R.count - 1 && R.n[b].key < p) ++b; int a = std::max(0, b - 1); if (R.n[b].key < p) a = b;
        float x = a == b ? 0.f : std::clamp((p - R.n[a].key) / (R.n[b].key - R.n[a].key), 0.f, 1.f); const Node &A = R.n[a], &B = R.n[b];
        const float beat = s.cents > 2 || s.cents < -2 ? 1731.f * s.cents * .16f * std::pow(440.f * std::exp2((p - 69.f) / 12.f) / 261.f, .30f) / (440.f * std::exp2((p - 69.f) / 12.f)) : s.cents;   /* a celeste is tuned by its beats: about the same everywhere */
        f = 440.f * std::exp2((p - 69.f + (beat * std::clamp((p - 40.f) / 14.f, 0.f, 1.f) + own.bi() * (1.6f - 1.25f * noble_) * std::clamp((p - 44.f) / 16.f, 0.f, 1.f)) * .01f) / 12.f); K = std::min(KM, (int)(std::min(15500.f, .45f * sr) / f)); if (K < 1 || f < 30.f) { live = on = false; return; }
        const float dark = s.bright; int top = 0;
        for (int k = 0; k < K; ++k) {
            const float l = std::exp(std::log(A.lev[k] + 1e-5f) * (1 - x) + std::log(B.lev[k] + 1e-5f) * x) * std::pow((float)(k + 1), dark) * (1 + (.16f - .11f * noble_) * own.bi()) * (room && noble_ > 0 ? voiced(room, p + 12.f * std::log2((float)(k + 1))) : 1.f);
            goal[k] = l > 3e-4f ? l : 0; if (goal[k] > 0) top = k + 1;
            un[k] = std::min(.35f, ((1 - x) * A.un[k] + x * B.un[k]) / 40.f * .115f) * .8f * (1 - .88f * noble_); rnd[k] = 0; amp[k] = inc[k] = 0;
            const float ph = TAU * r.uni(); re[k] = std::cos(ph); im[k] = std::sin(ph);
            for (int q = 0; q < 12; ++q) att[k][q] = ((1 - x) * A.att[k][q] + x * B.att[k][q]) * .01f;
        }
        K = top; for (int k = K; k < KM; ++k) goal[k] = amp[k] = inc[k] = re[k] = im[k] = 0;
        /* even loudness over the keys: the ear wants less from high pipes, more pressure from low ones */
        const float lv = s.gain * std::pow(2.f, -(p - 60.f) / 12.f * .30f) * (1 + (.07f - .045f * noble_) * own.bi()) * (noble_ > 0 ? taper(keyNo, s.div, s.semis, noble_) : 1.f);
        /* where it stands: C side left, C sharp side right, the big ones outside */
        const float side = (keyNo & 1) ? 1.f : -1.f, wide = std::clamp((78.f - p) / 60.f, .12f, .75f), pan = side * wide * (s.div == 2 ? .8f : .9f);
        lvl = lv; gl = lv * std::sqrt(.5f * (1 - pan)); gr = lv * std::sqrt(.5f * (1 + pan));
        wind = ((1 - x) * A.wind + x * B.wind) * .8f * (1 - .6f * noble_); nf = 2 * std::sin(3.14159f * std::min(.16f, std::clamp((1 - x) * A.tone + x * B.tone, 1.6f * f, 7000.f) / sr)); nq = .9f; n1 = n2 = 0;
        speed = (.8f + .45f * touch) * slow; blow = airy * lv * std::pow(2.f, (p - 60.f) / 12.f * .22f) * (.85f + .3f * own.uni()); puff = 0; tz = 0; dk = dk2 = 0; dkA = 1 - std::exp(-TAU * (noble_ > 0 ? std::clamp(1.0f * f, 160.f, 340.f) : 1500.f) / sr); gust = r.bi(); tl = std::clamp((int)(sr / f), 8, TB - 1); ti = 0; if (blow > 0) std::memset(tube, 0, sizeof(float) * (size_t)tl); late = (.002f + .012f * r.uni()) * (1.3f - touch) + (s.div == 2 ? .006f : 0); t = -late; rel = 1; relA = 0; noble = noble_; tau = std::clamp(12.f / f, .055f, .190f); calmPh = r.uni() * TAU; glide = (1 - .75f * noble_) * (5.f + 5.f * r.uni()) * (own.uni() < .7f ? 1 : -.6f); breath = r.uni() * TAU;
        /* neighbours of one pitch pull each other into step, as real pipes do: otherwise chance would make one bass note boom and the next one vanish */
        for (const Pipe &o : all) if (&o != this && o.live && o.on && std::fabs(o.f / f - 1.f) < .0008f) { for (int k = 0; k < std::min({K, o.K, 6}); ++k) { const float n = std::sqrt(o.re[k] * o.re[k] + o.im[k] * o.im[k]) + 1e-9f, w = (.45f + .12f * k) * r.bi() + TAU * f * (float)(k + 1) * (late + std::min(0.f, o.t)), a1 = std::cos(w), b1 = std::sin(w); re[k] = (o.re[k] * a1 - o.im[k] * b1) / n; im[k] = (o.re[k] * b1 + o.im[k] * a1) / n; } break; }
        draw = lv * std::pow(2.f, -(p - 60.f) / 12.f * .5f); key = keyNo; stop = stopIx; div = s.div; on = live = true;
    }
    /* a builder voices every pipe in the church, not in the workshop: where the room swallows a bass note the pipe is opened, where it booms it is held back */
    static float voiced(const float *room, float note) { if (note > 78.f || note < 14.f) return 1.f; const int i = (int)note; const float x = note - (float)i, g = room[i] * (1 - x) + room[i + 1] * x; return note > 66.f ? 1 + (g - 1) * (78.f - note) / 12.f : g; }
    /* nothing gets in the way of the pedal: the hands grow lighter towards the bottom, and the top never pushes itself forward; a 16' in the hands only speaks above the bass */
    static float taper(int key, int div, float semis, float n) { auto sm = [](float x) { x = std::clamp(x, 0.f, 1.f); return x * x * (3 - 2 * x); }; if (div == 2) return 1.f; float g = .56f + .44f * sm((key - 40.f) / 16.f); if (semis < -6) g *= sm((key - 47.f) / 12.f); g *= 1 - .40f * sm((key - 69.f) / 20.f); return 1 + (g - 1) * n; }
    void stopIt() { on = false; }
    void run(float *L, float *R, float sr, float pressure, float bend, float trem)
    {
        const float dt = BL / sr; t += dt; if (t <= 0) { if (!on) live = false; return; }
        if (!on) { const float T = std::clamp(9.f / f, .012f, .085f); rel *= std::exp(-dt / T); if (rel < 2e-5f) { live = false; return; } }
        const float ta = t * speed; int q = 0; while (q < 10 && TA[q + 1] < ta) ++q; const float x = std::clamp((ta - TA[q]) / (TA[q + 1] - TA[q]), 0.f, 1.f);
        const float settle = std::clamp((ta - .4f) / .3f, 0.f, 1.f);
        /* pitch: starts a little off, follows the wind; falls as it dies */
        breath += dt * 4.1f; const float ce = glide * std::exp(-ta / .045f) + pressure * 34.f + trem * 9.f + .35f * std::sin(breath) - (on ? 0 : (1 - rel) * 9.f);
        const float w = TAU * f * std::exp2((bend + ce * .01f) / 12.f) / sr, c1 = std::cos(w), s1 = std::sin(w); float zr = c1, zi = s1;
        calmPh += dt * (.9f + .02f * (float)(key % 7)); const float loud = (1 + pressure * 1.6f + trem * .10f) * (1 + .014f * noble * std::sin(calmPh)), e = 1 - std::exp(-dt * 9.f), force = std::sqrt(2 / e);
        for (int k = 0; k < K; ++k) {
            cr[k] = zr; ci[k] = zi; const float nr = zr * c1 - zi * s1; zi = zr * s1 + zi * c1; zr = nr;
            rnd[k] += e * (r.bi() * force * .8f * un[k] - rnd[k]);
            float env = att[k][q] + (att[k][q + 1] - att[k][q]) * x; if (ta > .4f) env = att[k][11] + (1 - att[k][11]) * settle;
            if (noble > 0) { const float tk = tau * (1 + .05f * std::min(k, 14)), z = ta / tk, m = 1 - std::exp(-z * z * (1.f / (1 + .35f * z))); env += (m - env) * (.55f + .40f * noble); }   /* finely nicked: no spitting, the tone grows out of its ground */
            const float die = on ? 1.f : std::pow(rel, 1.f + .10f * k), up = 1 + (trem * .16f + pressure * 1.2f) * std::min(6, k) * .35f;
            const float g = goal[k] * env * die * loud * std::max(0.f, 1 + rnd[k]) * std::max(0.f, up); inc[k] = (g - amp[k]) * (1.f / BL);
            const float m = 1.5f - .5f * (re[k] * re[k] + im[k] * im[k]); re[k] *= m; im[k] *= m;
        }
        const int K8 = (K + 7) & ~7; const float air = wind * std::min(1.f, ta / .03f) * (1 + 1.8f * std::exp(-ta / .06f)) * (on ? 1 : rel);
        /* first the wind, then the tone; it never blows quite evenly */
        gust += dt * (r.bi() * 9.f - gust * 1.6f); const float a0 = puff, want = blow > 0 && noble > 0 ? blow / std::max(lvl, 1e-6f) * (1 - std::exp(-ta / .22f)) * std::clamp(1 + .10f * gust, .7f, 1.3f) * (on ? 1.f : rel * rel) : blow > 0 ? blow / std::max(lvl, 1e-6f) * std::min(1.f, (ta + .012f) / .05f) * (1 + .7f * std::exp(-ta / .16f)) * std::clamp(1 + .22f * gust, .4f, 1.7f) * (on ? 1.f : rel) : 0.f, a1 = puff = want;
        for (int i = 0; i < BL; ++i) {
            float y = 0;
            for (int k = 0; k < K8; ++k) { const float a = re[k] * cr[k] - im[k] * ci[k], b = re[k] * ci[k] + im[k] * cr[k]; re[k] = a; im[k] = b; amp[k] += inc[k]; y += amp[k] * a; }
            const float h = r.bi() * 2.2f - n1 - nq * n2; n2 += nf * h; n1 += nf * n2; y += air * n2;
            if (blow > 0) { float &q = tube[ti]; tz += .42f * (q - tz); q = n2 + .74f * tz; if (++ti >= tl) ti = 0; y += (a0 + (a1 - a0) * (float)i / BL) * (noble > 0 ? dk2 : dk); dk += dkA * (q + .5f * n2 - dk); dk2 += dkA * (dk - dk2); }
            L[i] += y * gl; R[i] += y * gr;
        }
    }
};

/* THE CHURCH: first reflections off the walls and the vault, then sixteen crossed paths of stone. Low notes stay longest. */
struct Church {
    static constexpr int N_ = 16;
    /* the nave: 32 x 15 x 11 m, plain white walls, the organ behind on its gallery, the listener in front at the altar */
    struct Reflection { int d; float g; }; std::vector<Reflection> near_[2][2], far_[2][2]; float nv[2][4] = {}, nA = .5f, fA = .3f, t60low = 1, hs[N_] = {}; std::vector<float> pd[2]; int pa = 0;
    static constexpr int N = 16; std::vector<float> d[N], e[2], a[4]; int at[N] = {}, ea = 0, aa[4] = {}, len[N], al[4]; float lp[N] = {}, lo[N] = {}, g[N], ph[N], sr = 48000, hi = .4f, lc = .02f, lg = 1.02f, hc = 0, hz[2] = {}; float dir[2] = {}, noble = 0, dirA = 1, vocal[96]; float er[2] = {}, el[2] = {}, wl[2] = {}, ql = .02f, ql2 = .02f, lowL = 0, lowR = 0, low2L = 0, low2R = 0; Rng r;
    void prepare(float s) {
        sr = s; static const int B[N] = {1487, 1693, 1889, 2137, 2347, 2539, 2789, 3049, 3307, 3557, 3803, 4093, 4409, 4691, 5003, 5381}; static const int D[4] = {241, 557, 337, 683};
        for (int i = 0; i < N; ++i) { len[i] = (int)(B[i] * s / 44100.f * 1.7f); d[i].assign((size_t)len[i] + 64, 0.f); ph[i] = r.uni() * TAU; at[i] = 0; lp[i] = lo[i] = 0; }
        for (int i = 0; i < 4; ++i) { al[i] = (int)(D[i] * s / 44100.f); a[i].assign((size_t)al[i], 0.f); aa[i] = 0; } for (auto &x : e) x.assign((size_t)(.2f * s) + 8, 0.f); ea = 0; set(4.2f);
        auto fill = [&](int a, int b, const Tap *t, size_t n) { near_[a][b].clear(); far_[a][b].clear(); for (size_t i = 0; i < n; ++i) (t[i].o < 2 ? near_ : far_)[a][b].push_back({(int)(t[i].t * s), t[i].o ? t[i].g : t[i].g * .42f}); };
        fill(0, 0, NAVE_00, std::size(NAVE_00)); fill(0, 1, NAVE_01, std::size(NAVE_01)); fill(1, 0, NAVE_10, std::size(NAVE_10)); fill(1, 1, NAVE_11, std::size(NAVE_11));
        for (auto &x : pd) x.assign((size_t)(.034f * s), 0.f);
        pa = 0; nA = 1 - std::exp(-TAU * 5200.f / s); fA = 1 - std::exp(-TAU * 3400.f / s); std::memset(nv, 0, sizeof nv);
    }
    void set(float t60) { for (int i = 0; i < N; ++i) g[i] = std::pow(10.f, -3.f * len[i] / sr / t60); hi = 1 - std::exp(-TAU * 5200.f / sr); lc = 1 - std::exp(-TAU * 190.f / sr); ql = 1 - std::exp(-TAU * 150.f / sr); lg = .992f; }
    float ap(int i, float x) { float &q = a[i][(size_t)aa[i]]; const float y = q - .62f * x; q = x + .62f * y; if (++aa[i] >= al[i]) aa[i] = 0; return y; }
    void run(float *L, float *R, int n, float dry, float wet) {
        static const float T[2][9] = {{.0113f, .0197f, .0271f, .0389f, .0467f, .0613f, .0797f, .1013f, .131f}, {.0131f, .0179f, .0307f, .0359f, .0521f, .0587f, .0839f, .0967f, .139f}}, G[9] = {.75f, -.62f, .6f, .5f, -.48f, .42f, -.36f, .3f, .26f};
        float m[N]; for (int i = 0; i < N; ++i) { ph[i] += TAU * n / sr * (.11f + .021f * i); if (ph[i] > TAU) ph[i] -= TAU; m[i] = 9.f + 7.f * std::sin(ph[i]); }
        const int es = (int)e[0].size();
        for (int s = 0; s < n; ++s) {
            e[0][(size_t)ea] = L[s]; e[1][(size_t)ea] = R[s]; float E[2] = {0, 0};
            for (int c = 0; c < 2; ++c) for (int q = 0; q < 9; ++q) { int p = ea - (int)(T[c][q] * sr); if (p < 0) p += es; E[c] += G[q] * e[(q & 1) ? 1 - c : c][(size_t)p]; }
            const int here = ea; if (++ea >= es) ea = 0;
            for (int c = 0; c < 2; ++c) { er[c] += .52f * (E[c] - er[c]); el[c] += ql * (er[c] - el[c]); E[c] = er[c] - .75f * el[c]; }   /* deep notes have no single reflections: they fill the whole room */
            const float il = ap(1, ap(0, .6f * L[s] + .4f * E[0])), ir = ap(3, ap(2, .6f * R[s] + .4f * E[1])); float v[N], sum = 0, ol = 0, orr = 0;
            for (int i = 0; i < N; ++i) { const int S = (int)d[i].size(); float p = (float)at[i] - (float)len[i] - m[i] + 40.f; if (p < 0) p += S; int p0 = (int)p; if (p0 >= S) p0 -= S; const float fr = p - std::floor(p); int p1 = p0 + 1 >= S ? 0 : p0 + 1; float y = d[i][(size_t)p0] + (d[i][(size_t)p1] - d[i][(size_t)p0]) * fr;
                lp[i] += hi * (y - lp[i]); y = lp[i]; lo[i] += lc * (y - lo[i]); y += lo[i] * (lg - 1); v[i] = y * std::min(.9995f, g[i]); sum += v[i]; if (i & 1) orr += (i & 2) ? y : -y; else ol += (i & 2) ? y : -y; }
            sum *= 2.f / N; for (int i = 0; i < N; ++i) { d[i][(size_t)at[i]] = v[i] - sum + ((i & 1) ? ir : il) * ((i & 4) ? .35f : -.35f); if (++at[i] >= (int)d[i].size()) at[i] = 0; }
            wl[0] += ql * (ol - wl[0]); wl[1] += ql * (orr - wl[1]); ol -= .42f * wl[0]; orr -= .42f * wl[1];
            if (noble > 0) {
                /* direct and early sound: every wall, the floor and the ceiling where they are; the late sound: what is left of sixteen paths through the room */
                float e2[2]; for (int c = 0; c < 2; ++c) { float x0 = 0, x1 = 0; for (int q = 0; q < 2; ++q) { const float *b = e[q].data(); for (auto &z : near_[q][c]) { int w = here - z.d; if (w < 0) w += es; x0 += z.g * b[w]; } for (auto &z : far_[q][c]) { int w = here - z.d; if (w < 0) w += es; x1 += z.g * b[w]; } }
                    nv[c][0] += nA * (x0 - nv[c][0]); nv[c][1] += nA * (nv[c][0] - nv[c][1]); nv[c][2] += fA * (x1 - nv[c][2]); nv[c][3] += fA * (nv[c][2] - nv[c][3]); e2[c] = nv[c][1] + nv[c][3]; }
                lowL += ql2 * (e2[0] - lowL); lowR += ql2 * (e2[1] - lowR); low2L += ql2 * (lowL - low2L); low2R += ql2 * (lowR - low2R); const float mono = .5f * (low2L + low2R);
                std::swap(ol, pd[0][(size_t)pa]); std::swap(orr, pd[1][(size_t)pa]); if (++pa >= (int)pd[0].size()) pa = 0;
                L[s] = dry * (e2[0] + mono - low2L) + wet * ol; R[s] = dry * (e2[1] + mono - low2R) + wet * orr; continue; }
            L[s] = dry * (L[s] + .55f * E[0]) + wet * ol * .42f; R[s] = dry * (R[s] + .55f * E[1]) + wet * orr * .42f;
        }
    }
};

/* walk through the finished church with a tuning fork: how loud is every bass note where the listener stands? the pipes are voiced to that */
inline void voiceRoom(const Church &like, float t60, float dry, float wet, float sr, float *out)
{
    auto c = std::make_unique<Church>(like); c->prepare(sr); c->noble = 1; c->dirA = like.dirA; c->ql2 = like.ql2; c->set(t60); const int n = (int)(sr * t60 * .8f) / BL * BL; std::vector<float> l((size_t)n), r2((size_t)n); float L[BL], R[BL];
    for (int i = 0; i < n; i += BL) { std::memset(L, 0, sizeof L); std::memset(R, 0, sizeof R); if (!i) L[0] = R[0] = 1; c->run(L, R, BL, dry, wet); std::memcpy(&l[(size_t)i], L, sizeof L); std::memcpy(&r2[(size_t)i], R, sizeof R); }
    float h[96]; for (int k = 0; k < 96; ++k) { const double w = TAU * 440.0 * std::exp2((k - 69) / 12.0) / sr; h[k] = 0; if (k > 80 || k < 20) continue; double p = 0; for (auto *x : {&l, &r2}) { double a = 0, b = 0, cr = 1, ci = 0; const double c1 = std::cos(w), s1 = std::sin(w); for (int i = 0; i < n; ++i) { a += (*x)[(size_t)i] * cr; b += (*x)[(size_t)i] * ci; const double t = cr * c1 - ci * s1; ci = cr * s1 + ci * c1; cr = t; } p += a * a + b * b; } h[k] = (float)std::sqrt(p); }
    for (int k = 0; k < 96; ++k) { if (k > 80 || k < 20) { out[k] = 1; continue; } double m = 0, q = 0; for (int j = std::max(20, k - 9); j <= std::min(80, k + 9); ++j) { const double z = std::exp(-.5 * (j - k) * (j - k) / 25.0); m += z * std::log(h[j] + 1e-9); q += z; } out[k] = (float)std::clamp(std::exp(m / q) / (h[k] + 1e-9), .56, 1.75); }
}

/* mixture IV: small principals that fall back an octave as they climb. semitones above 8' */
static const float MIX[4][4] = {{31, 36, 43, 48}, {24, 31, 36, 43}, {19, 24, 31, 36}, {12, 19, 24, 31}};

struct Organ {
    static constexpr int NP = 420; std::vector<Pipe> p{(size_t)NP}; std::vector<Stop> stops; Church church; float sr = 48000, press = 0, pv = 0, flut = 0, tremPh = 0, trem = 0, tremGo = 0; Rng r; bool held[128] = {}, sus = false, under[128] = {}; int pedal = -1, mix = 0; float mixGain = 0, air = 0, slow = 1, noble = 0, t60 = 4, room[96], lvA = 0, lvB = 0, gA = 1, gB = 1, xl[4] = {}, hpL = 0, hpR = 0, hqL = 0, hqR = 0, swell = 1, sw = 1, dry = .5f, wet = .5f, wOut = 0, touch = .5f, bend = 0; float sl[2] = {};
    void prepare(float s) { sr = s; church.prepare(s); }
    void speak(const Stop &s, int ix, int key, float v) { Pipe *b = nullptr; for (auto &q : p) if (!q.live) { b = &q; break; } if (!b) { float w = 9; for (auto &q : p) if (!q.on && q.rel < w) { w = q.rel; b = &q; } } if (b) b->start(s, ix, key, sr, v, r, (uint32_t)(ix * 131 + key), p, air * (s.div == 2 ? .5f : 1.f), slow, noble, room); }
    void shut(int key, bool ped) { for (auto &q : p) if (q.live && q.on && q.key == key && (q.div == 2) == ped) q.stopIt(); }
    void feet() { int lowest = -1; for (int i = 0; i < 128; ++i) if (held[i] || under[i]) { lowest = i; break; } if (lowest > 62) lowest = -1; if (lowest == pedal) return; if (pedal >= 0) shut(pedal, true); pedal = lowest; if (pedal >= 0) for (size_t i = 0; i < stops.size(); ++i) if (stops[i].div == 2) speak(stops[i], (int)i, pedal, touch); }
    void on(int k, float v) { touch = v; if (held[k] || under[k]) { shut(k, false); } held[k] = true; under[k] = false; for (size_t i = 0; i < stops.size(); ++i) if (stops[i].div < 2) speak(stops[i], (int)i, k, v);
        if (mixGain > 0) { const float *m = MIX[k < 48 ? 0 : k < 60 ? 1 : k < 72 ? 2 : 3]; for (int j = 0; j < 4; ++j) speak({OCTAVE, m[j], mixGain * (j == 0 ? 1.f : .85f), 0, 0, 0}, 40 + j, k, v); } feet(); }
    void off(int k) { if (!held[k]) return; held[k] = false; if (sus) { under[k] = true; return; } shut(k, false); feet(); }
    void pedalSustain(bool d) { sus = d; if (!d) { for (int k = 0; k < 128; ++k) if (under[k]) { under[k] = false; shut(k, false); } feet(); } }
    void settle() { church.noble = noble; church.dirA = 1 - std::exp(-TAU * 3600.f / sr); church.ql2 = 1 - std::exp(-TAU * 120.f / sr); for (float &x : room) x = 1; if (noble > 0) voiceRoom(church, t60, dry, wet, sr, room); }
    /* the last touch of the mix: the bass is held at one height, slowly, like a carpet; the whole leans together by a decibel or two */
    void glue(float *L, float *R) {
        const float a = 1 - std::exp(-TAU * 125.f / sr), at = 1 - std::exp(-BL / (.18f * sr)), re = 1 - std::exp(-BL / (.9f * sr)); float eb = 0, ea = 0, bl[BL], br[BL];
        for (int i = 0; i < BL; ++i) { xl[0] += a * (L[i] - xl[0]); xl[1] += a * (xl[0] - xl[1]); xl[2] += a * (R[i] - xl[2]); xl[3] += a * (xl[2] - xl[3]); bl[i] = xl[1]; br[i] = xl[3]; eb += bl[i] * bl[i] + br[i] * br[i]; ea += L[i] * L[i] + R[i] * R[i]; }
        eb /= 2 * BL; ea /= 2 * BL; lvB += (eb > lvB ? at : re) * (eb - lvB); lvA += (ea > lvA ? at : re) * (ea - lvA);
        auto want = [](float p, float ref, float ratio, float most) { const float d = 10 * std::log10(p / ref + 1e-9f); return d > 0 ? std::pow(10.f, -std::min(most, d * (1 - 1 / ratio)) / 20) : std::pow(10.f, std::min(.7f, -d * .2f) * std::clamp((d + 22) / 10, 0.f, 1.f) / 20); };
        const float tb = want(lvB, .060f, 3.0f, 6.f), ta = want(lvA, .22f, 1.6f, 4.f), b0 = gB, a0 = gA; gB += .012f * (tb - gB); gA += .012f * (ta - gA);
        for (int i = 0; i < BL; ++i) { const float x = (float)i / BL, b = b0 + (gB - b0) * x, g = a0 + (gA - a0) * x; L[i] = g * (L[i] + (b - 1) * bl[i]); R[i] = g * (R[i] + (b - 1) * br[i]); }
    }
    void block(float *L, float *R) {   /* BL samples */
        std::memset(L, 0, sizeof(float) * BL); std::memset(R, 0, sizeof(float) * BL); const float dt = BL / sr;
        float need = 0; for (auto &q : p) if (q.live && q.on && q.t > 0) need += q.draw; need *= .0016f; need = need / (1 + 6 * need);
        /* the bellows: a weight on a spring of air, a little underdamped */
        pv += dt * (900.f * (-need - press) - 46.f * pv); press += dt * pv; flut += dt * (r.bi() * .05f - flut * 3.f);
        tremPh += dt * 5.3f * TAU; if (tremPh > TAU) tremPh -= TAU; trem += (tremGo - trem) * dt * 3; const float tr = trem * std::sin(tremPh), pr = (press + flut * .05f) * (1 - .8f * noble);   /* a modern organ has regulators right under the pipes: the wind stands like a rock */
        float SL[BL] = {}, SR[BL] = {}; for (auto &q : p) if (q.live) { if (q.div == 1) q.run(SL, SR, sr, pr, bend, tr); else q.run(L, R, sr, pr, bend, tr * .6f); }
        for (int i = 0; i < BL; ++i) { sw += (swell - sw) * .0006f; const float c = .06f + .94f * sw * sw; sl[0] += c * (SL[i] - sl[0]); sl[1] += c * (SR[i] - sl[1]); const float g = .22f + .78f * sw; L[i] += g * sl[0]; R[i] += g * sl[1]; }
        church.run(L, R, BL, dry, wet);
        if (noble > 0) glue(L, R);
        const float hc = 1 - std::exp(-TAU * 27.f / sr); for (int i = 0; i < BL; ++i) { hpL += hc * (L[i] - hpL); L[i] -= hpL; hpR += hc * (R[i] - hpR); R[i] -= hpR; hqL += hc * (L[i] - hqL); L[i] -= hqL; hqR += hc * (R[i] - hqR); R[i] -= hqR; }   /* no rumble */
    }
};
}
