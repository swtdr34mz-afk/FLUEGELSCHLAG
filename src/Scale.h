// The measurements of the instrument over the keyboard (x = MIDI note) and over the frequency (x = log2 Hz).
// Included inside namespace fl.
namespace scale {
constexpr int TWO = 33, THREE = 44; // from here two, from here three strings
inline constexpr Pt LENGTH[] = { { 21, 2.01 }, { 33, 1.85 }, { 43, 1.52 }, { 50, 1.12 }, { 60, .655 }, { 72, .345 }, { 84, .185 }, { 96, .098 }, { 108, .052 } }; // m
inline constexpr Pt TENSION[] = { { 21, 1500 }, { 33, 1250 }, { 44, 850 }, { 60, 700 }, { 84, 690 }, { 108, 700 } };                        // N, one string
inline constexpr Pt INHARM[] = { { 21, 2.6e-4 }, { 28, 1.1e-4 }, { 36, 6.5e-5 }, { 44, 7.5e-5 }, { 52, 1.5e-4 }, { 60, 3.1e-4 }, { 72, 9e-4 }, { 84, 2.9e-3 }, { 96, 8e-3 }, { 108, 1.8e-2 } };
inline constexpr Pt STRETCH[] = { { 21, -11 }, { 33, -4.5 }, { 45, -1.5 }, { 60, -.5 }, { 72, 1 }, { 84, 4 }, { 96, 10 }, { 108, 24 } };   // cents
inline constexpr Pt HAMMER[] = { { 21, .0105 }, { 36, .0092 }, { 60, .0076 }, { 84, .0056 }, { 108, .0040 } };                             // kg
inline constexpr Pt FELTK[] = { { 21, 3e+08 }, { 36, 6.5e+08 }, { 48, 1.8e+09 }, { 60, 6e+09 }, { 72, 2.8e+10 }, { 84, 1.7e+11 }, { 96, 3e+12 }, { 108, 5e+13 } };
inline constexpr Pt FELTP[] = { { 21, 2.3 }, { 48, 2.4 }, { 60, 2.5 }, { 84, 2.8 }, { 108, 3.0 } };
inline constexpr Pt FELTWIDTH[] = { { 21, .014 }, { 48, .010 }, { 72, .006 }, { 108, .0028 } };                                             // m touching the string
inline constexpr Pt STRIKE[] = { { 21, .121 }, { 60, .118 }, { 80, .105 }, { 96, .08 }, { 108, .062 } };                                    // of the length
inline constexpr Pt UNISON[] = { { 21, .5 }, { 44, .45 }, { 60, .40 }, { 72, .45 }, { 84, .6 }, { 108, 1.4 } };                             // cents between the strings
inline constexpr Pt EARLY[] = { { 21, 5 }, { 35, 9 }, { 43, 14 }, { 48, 18 }, { 57, 26 }, { 64, 41 }, { 72, 50 }, { 80, 56 }, { 91, 64 }, { 100, 74 }, { 108, 88 } }; // dB/s all strings together
inline constexpr Pt LATE[] = { { 21, 0.8 }, { 48, 1.1 }, { 64, 1.5 }, { 72, 1.9 }, { 80, 2.8 }, { 91, 5.5 }, { 108, 18 } };                    // dB/s one string alone
inline constexpr Pt DAMPER[] = { { 21, 13 }, { 36, 19 }, { 60, 44 }, { 88, 90 } };                                                          // 1/s
inline constexpr Pt STRETCHMODE[] = { { 21, 17 }, { 36, 16 }, { 48, 15 }, { 64, 13 } };                                                     // first stretching mode against the note
inline constexpr float PHANTOM = .5f;
inline constexpr Pt BOARD[] = { { 5.5, .25 }, { 6.5, .7 }, { 7.5, 1 }, { 10, 1 }, { 11.3, .8 }, { 12.8, .45 } };                            // how well the wood speaks
inline constexpr Pt AIR[] = { { 4.7, -22 }, { 5, -21 }, { 5.5, -20 }, { 6, -15 }, { 6.5, -7.5 }, { 7, -6 }, { 7.5, -13.5 }, { 8, -11 }, { 9, -9 }, { 9.5, -10 }, { 10, -4.5 }, { 10.5, -1.5 }, { 11, -1.5 }, { 11.5, -5 }, { 12, -5.5 }, { 13, -7 }, { 14, -10 } };                                                                                  // dB on every partial: measured correction
inline constexpr Pt EAR[] = { { 4.7, -28 }, { 5.6, -16 }, { 6.6, -8 }, { 7.6, -3 }, { 8.6, -1 }, { 10, 0 }, { 11.3, 1.5 }, { 12.3, 1 }, { 13.5, -4 } }; // for the loudness of a note
inline constexpr Pt LOUD[] = { { 21, 1 }, { 48, 1 }, { 64, 0 }, { 76, -1.5 }, { 88, -4 }, { 100, -8 }, { 108, -11 } };                      // dB
inline constexpr float KNOCK = 16; // keys and action against the strings
#include "Trim.h"
}
