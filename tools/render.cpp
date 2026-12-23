/* events in, sound out: render <seconds> <events> <out.f32> [name=value ...]; an event is: t type(1 on, 0 off, 2 pedal) key value */
#include "../src/Player.h"
#include <memory>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
struct Ev { double t; int a, m; double v; };
int main(int c, char **a) { std::vector<Ev> e; Ev x; FILE *f = std::fopen(a[2], "r"); while (std::fscanf(f, "%lf %d %d %lf", &x.t, &x.a, &x.m, &x.v) == 4) e.push_back(x); std::fclose(f); std::stable_sort(e.begin(), e.end(), [](auto &p, auto &q) { return p.t < q.t; });
    std::map<std::string, float> o; for (int i = 4; i < c; i++) { std::string s = a[i]; const auto p = s.find('='); o[s.substr(0, p)] = (float)std::atof(s.c_str() + p + 1); } fl::Voicing v; auto set = [&](const char *n, float &d) { if (o.count(n)) d = o[n]; };
    set("hardness", v.hardness); set("dynamic", v.dynamic); set("decay", v.decay); set("sympathy", v.sympathy); set("width", v.width); set("soft", v.soft); set("age", v.age);
    const double sr = 48000; const bool raw = o.count("raw"); fl::Settings q; q.sag = o.count("sag") ? (int)o["sag"] : 3; set("clean", q.cleanUp); set("gain", q.level); set("stage", q.stage); set("hall", q.hall); set("time", q.hallTime); set("air", q.hallTone);
    auto t0 = std::chrono::steady_clock::now(); auto ms = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }; auto A = std::make_unique<fl::Player>(); A->prepare(sr, v, q); fl::Piano &P = A->grand(); const double tp = ms();
    const long N = (long)(std::atof(a[1]) * sr); std::vector<float> L((size_t)N), R((size_t)N), y((size_t)N * 2); size_t i = 0; t0 = std::chrono::steady_clock::now(); int most = 0;
    for (long n = 0; n < N;) { while (i < e.size() && e[i].t * sr <= n) { auto &x = e[i++]; if (raw) { if (x.a == 2) P.pedal((float)x.v); else if (x.a) P.noteOn(x.m, (float)x.v); else P.noteOff(x.m); } else { if (x.a == 2) A->pedal((float)x.v); else if (x.a) A->noteOn(x.m, (float)x.v); else A->noteOff(x.m); } }
        long to = std::min(N, n + 256); if (i < e.size()) to = std::min(to, std::max(n + 1, (long)std::ceil(e[i].t * sr))); if (raw) P.render(&L[(size_t)n], &R[(size_t)n], (int)(to - n)); else A->render(&L[(size_t)n], &R[(size_t)n], (int)(to - n)); most = std::max(most, P.sounding()); n = to; }
    const double tr = ms(); float pk = 0; for (size_t n = 0; n < (size_t)N; n++) { y[n * 2] = L[n]; y[n * 2 + 1] = R[n]; pk = std::max(pk, std::max(std::fabs(L[n]), std::fabs(R[n]))); }
    f = std::fopen(a[3], "wb"); std::fwrite(y.data(), 4, y.size(), f); std::fclose(f); std::fprintf(stderr, "ready in %.2f s, load %.1f %% of one core, most notes %d, peak %.2f\n", tp, tr / std::atof(a[1]) * 100, most, pk); }
