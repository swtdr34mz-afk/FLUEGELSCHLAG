// What was not measured: tuning, dampers, the answer of the open strings (x = MIDI note). Included inside namespace fl.
namespace scale {
inline constexpr Pt STRETCH[] = { { 21, -11 }, { 33, -4.5 }, { 45, -1.5 }, { 60, -.5 }, { 72, 1 }, { 84, 4 }, { 96, 10 }, { 108, 24 } };   // cents
inline constexpr Pt STRIKE[] = { { 21, .121 }, { 60, .118 }, { 80, .105 }, { 96, .08 }, { 108, .062 } };                                    // of the length
inline constexpr Pt EARLY[] = { { 21, 5 }, { 35, 9 }, { 43, 14 }, { 48, 18 }, { 57, 26 }, { 64, 41 }, { 72, 50 }, { 80, 56 }, { 91, 64 }, { 100, 74 }, { 108, 88 } }; // dB/s all strings together
inline constexpr Pt DAMPER[] = { { 21, 7 }, { 36, 10 }, { 60, 15 }, { 72, 18 }, { 88, 26 } };                                                          // 1/s
inline constexpr float SYMPATHY = .12f;
#include "Trim.h"
}
