# FLÜGELSCHLAG
A concert grand as a plugin: every string partial by partial, the wood and the action, everything calculated while you play, no samples.

In the making: a first test version of the plugin. Windows, Mac (VST3, AU, standalone) and Linux (VST3, LV2, standalone).

Build: `git clone --recursive`, then `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.

The resonances were measured on recordings of the Salamander Grand Piano by Alexander Holm (CC BY 3.0, https://creativecommons.org/licenses/by/3.0/): pitch, loss, level and phase of every partial, as numbers. No recordings are included. GPL-3.0-or-later.
