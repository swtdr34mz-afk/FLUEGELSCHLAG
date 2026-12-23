/* events in, sound out: render <seconds> <events> <out.f32> [name=value ...]; an event is: t type(1 on, 0 off, 2 pedal) key value */
#include "../src/Piano.h"
#include "../core/Room.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
struct Ev { double t; int a, m; double v; };
int main(int c, char **a) { std::vector<Ev> e; Ev x; FILE *f = std::fopen(a[2], "r"); while (std::fscanf(f, "%lf %d %d %lf", &x.t, &x.a, &x.m, &x.v) == 4) e.push_back(x); std::fclose(f); std::stable_sort(e.begin(), e.end(), [](auto &p, auto &q) { return p.t < q.t; });
    std::map<std::string, float> o; for (int i = 4; i < c; i++) { std::string s = a[i]; const auto p = s.find('='); o[s.substr(0, p)] = (float)std::atof(s.c_str() + p + 1); } fl::Voicing v; auto set = [&](const char *n, float &d) { if (o.count(n)) d = o[n]; };
    set("hardness", v.hardness); set("unison", v.unison); set("decay", v.decay); set("sympathy", v.sympathy); set("knock", v.knock); set("body", v.body); set("width", v.width); set("soft", v.soft); set("strip", v.strip); set("tone", v.tone); set("phantom", v.phantom); set("age", v.age);
    float room = 0, time = 1.6f, air = .4f, gain = 1; set("room", room); set("time", time); set("air", air); set("gain", gain); const double sr = 48000; fl::Piano P; auto t0 = std::chrono::steady_clock::now(); auto ms = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }; P.prepare(sr, v); const double tp = ms();
    core::Reverb rv; rv.prepare(sr); for (int i = 0; i < 400; i++) rv.set(time, air); core::Guard gd; gd.prepare(sr); const long N = (long)(std::atof(a[1]) * sr); std::vector<float> L((size_t)N), R((size_t)N), y((size_t)N * 2); size_t i = 0; t0 = std::chrono::steady_clock::now(); int most = 0;
    for (long n = 0; n < N;) { while (i < e.size() && e[i].t * sr <= n) { auto &q = e[i++]; if (q.a == 2) P.pedal((float)q.v); else if (q.a) P.noteOn(q.m, (float)q.v); else P.noteOff(q.m); } long to = std::min(N, n + 256); if (i < e.size()) to = std::min(to, std::max(n + 1, (long)std::ceil(e[i].t * sr))); P.render(&L[(size_t)n], &R[(size_t)n], (int)(to - n)); most = std::max(most, P.sounding()); n = to; }
    const double tr = ms(); float pk = 0; for (long n = 0; n < N; n++) { float d[2] = { L[(size_t)n] * gain, R[(size_t)n] * gain }, w[2] = { 0, 0 }; if (room > 0) rv.run(d, w); float z[2] = { d[0] * (1 - .3f * room) + room * w[0], d[1] * (1 - .3f * room) + room * w[1] }; const float m = std::max(std::fabs(z[0]), std::fabs(z[1])); pk = std::max(pk, m); if (!o.count("raw")) gd.run(z, m); y[(size_t)n * 2] = z[0]; y[(size_t)n * 2 + 1] = z[1]; }
    f = std::fopen(a[3], "wb"); std::fwrite(y.data(), 4, y.size(), f); std::fclose(f); std::fprintf(stderr, "ready in %.2f s, load %.1f %% of one core, most notes %d, peak %.2f\n", tp, tr / std::atof(a[1]) * 100, most, pk); }
