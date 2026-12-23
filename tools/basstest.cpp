// every key of the lowest octaves held alone: how even is it? basstest SOUND
#include "../dsp/sounds.h"
#include <cstdio>
#include <cstdlib>
int main(int c, char **a) { (void)c; auto S = hz::sounds(); double m = 0, q = 0; int n = 0; for (int wet = 0; wet < 2; ++wet) { m = q = n = 0; printf(wet ? "church " : "dry    "); for (int k = 36; k <= 60; ++k) { hz::Organ o; o.r.s = 99 + k; o.prepare(48000); hz::choose(o, S[(size_t)atoi(a[1])]); if (!wet) o.wet = 0; float L[32], R[32]; o.on(k, .5f); double e = 0; for (int i = 0; i < 6000; ++i) { o.block(L, R); if (i > 3000) for (int s = 0; s < 32; ++s) e += L[s] * L[s] + R[s] * R[s]; } const double d = 10 * std::log10(e / 96000 / 2); m += d; q += d * d; ++n; printf("%.0f ", d); } m /= n; printf("| spread %.1f dB\n", std::sqrt(q / n - m * m)); } }
