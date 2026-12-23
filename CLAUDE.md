# Notes for working on FLUEGELSCHLAG

- Start with HANDOFF.md. Before you start: list the open PRs; if one covers the topic, build on its branch.
- Notes only under `## Unreleased` in CHANGES.md; never touch VERSION (the release sets it).
- `core/` is shared by the instrument series: nothing in it may know what a piano is. No JUCE in `core/` and `src/Piano.h`.
- `src/Grand.h` is generated: tools/profile.py (recordings -> resonances), tools/knock.py (the rest, reads cal.json = tools/grand_cal.json from the working folder). Never edit it by hand.
- No recordings in the repo or the plugin, ever: only measured numbers. Credit the source (README). Only sources whose licence allows it, never a maker's factory sounds.
- Build: `g++ -std=c++17 -O3 -ffast-math -fno-finite-math-only tools/X.cpp -o X` (render, fl_engine_test). Listening examples: `python3 tools/demos.py out` (needs ./render and ffmpeg).
