/* measures all 88 keys and prints src/Trim.h: the scale becomes even, a quarter of the instrument's own unevenness stays */
#include "../src/Piano.h"
#include <cstdio>
using namespace core;
int main() { const double sr = 48000; auto P = std::make_unique<fl::Piano>(); P->prepare(sr); double lv[88]; const int n = 24000;
    for (int i = 0; i < 88; i++) { fl::Voicing v; v.knock = 0; v.sympathy = 0; auto Q = std::make_unique<fl::Piano>(); Q->prepare(sr, v); Q->noteOn(21 + i, .55f); std::vector<float> y[2]; y[0].resize(n); y[1].resize(n); Q->render(y[0].data(), y[1].data(), n);
        double e = 0; for (auto &x : y) for (int h = 1; h < 40; h++) { const double f = partial(Q->freq(21 + i), Q->inharm(21 + i), h); if (f > 12000) break; const double g = std::pow(10, curve(fl::scale::EAR, std::log2(f)) / 10); for (int c = -2; c <= 2; c++) { cplx s = 0; const cplx z = std::polar(1., -2 * PI * (f + c * 2.) / sr); cplx t = 1; for (int j = 0; j < n; j++) { s += t * (double)x[(size_t)j]; t *= z; } e += g * std::norm(s) / n / n; } }
        lv[i] = 10 * std::log10(e) - curve(fl::scale::LOUD, 21 + i); }
    double mean = 0; for (double x : lv) mean += x / 88; std::printf("// made by tools/trim: dB per key, so that a scale is even\ninline constexpr float TRIM[88] = {"); for (int i = 0; i < 88; i++) std::printf("%s%.1ff", i ? ", " : " ", fl::scale::TRIM[i] - .8 * (lv[i] - mean)); std::printf(" };\n"); double r = 0; for (double x : lv) r += (x - mean) * (x - mean) / 88; std::fprintf(stderr, "uneven by %.1f dB before\n", std::sqrt(r)); }
