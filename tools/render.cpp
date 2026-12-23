// score (time dur key vel per line) -> raw stereo float. render SOUND score out.f32 [tail]
#include "../dsp/sounds.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
struct Ev { double t; int k; float v; };
int main(int c, char **a) { auto S = hz::sounds(); hz::Organ o; o.prepare(48000); hz::choose(o, S[(size_t)atoi(a[1])]); o.noFoot = std::getenv("HANDS") != nullptr; if (const char *w = std::getenv("WIND")) o.windKnob = (float)atof(w); std::vector<Ev> e; FILE *f = fopen(a[2], "r"); double t, d; int k; float v; double end = 0;
    while (fscanf(f, "%lf %lf %d %f", &t, &d, &k, &v) == 4) { e.push_back({t, k, v}); e.push_back({t + d, k, 0}); end = std::max(end, t + d); } fclose(f); end += c > 4 ? atof(a[4]) : 5;
    std::stable_sort(e.begin(), e.end(), [](const Ev &x, const Ev &y) { return x.t < y.t || (x.t == y.t && x.v < y.v); }); FILE *g = fopen(a[3], "wb"); size_t i = 0; float L[32], R[32]; int most = 0; auto t0 = std::chrono::steady_clock::now();
    for (double n = 0; n < end * 48000; n += 32) { while (i < e.size() && e[i].t * 48000 <= n) { if (e[i].v > 0) o.on(e[i].k, e[i].v); else o.off(e[i].k); ++i; } o.block(L, R); int q = 0; for (auto &p : o.p) q += p.live; most = std::max(most, q); for (int s = 0; s < 32; ++s) { fwrite(L + s, 4, 1, g); fwrite(R + s, 4, 1, g); } }
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); fclose(g); printf("%s pipes %d cpu %.1f %%\n", S[(size_t)atoi(a[1])].name, most, 100 * s / end); }
