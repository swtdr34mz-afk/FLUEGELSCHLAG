# Notes for working on FLUEGELSCHLAG

- Start with HANDOFF.md. Before you start: list the open PRs; if one covers the topic, build on its branch.
- Notes only under `## Unreleased` in CHANGES.md; never touch VERSION (the release sets it).
- `core/` is shared by the instrument series (grand, percussion, strings, winds): nothing in it may know what a piano is. No JUCE in `core/` and `src/Piano.h`.
- `src/Scale.h` holds every number of the piano. After changing it: rebuild `src/Trim.h` with tools/trim.cpp (twice), then run the test.
- No samples, ever. Keep the highs soft; no harsh sounds.
- Build: `g++ -std=c++17 -O3 -ffast-math -fno-finite-math-only tools/X.cpp -o X` (render, trim, fl_engine_test). Listening examples: `python3 tools/demos.py out` (needs ./render and ffmpeg).
