# FLÜGELSCHLAG
A concert grand as a plugin: every string partial by partial, the wood and the action, everything calculated while you play, no samples.

Windows (VST3), Mac (VST3, AU, standalone) and Linux (VST3, LV2, standalone). Downloads: https://swtdr34mz-afk.github.io

The panel: OUT (VOLUME, WIDTH), GRAND (FELT, TOUCH, SUSTAIN, STRINGS), TONE (BASS, AIR), ROOM (STAGE, HALL, TIME, COLOUR), and the two lamps SAG and CLEAN UP.

Build: `git clone --recursive`, then `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.

The resonances were measured on recordings of the Salamander Grand Piano by Alexander Holm (CC BY 3.0, https://creativecommons.org/licenses/by/3.0/): pitch, loss, level and phase of every partial, as numbers. No recordings are included. GPL-3.0-or-later.
