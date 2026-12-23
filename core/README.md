# The instrument core
Header-only C++17, no JUCE, no samples. An instrument = something that strikes, blows or bows + things that ring + a body + a room.

| File | What it does | Who can use it |
|---|---|---|
| `Simd.h`, `Math.h` | four numbers at once, curves, random | all |
| `Modes.h` | a bank of damped resonances, with a damper | all: strings, bars, skins, tubes |
| `Contact.h` | a soft mass meets a ringing thing: force over time, 4x oversampled | hammers, mallets, sticks, plucks |
| `Strings.h` | 1 to 3 strings on one bridge (two-stage decay, beating), stiff partials | strings |
| `Body.h` | about 330 resonances of a body, 8 driving stations, two microphones | soundboards, violin bodies, drum shells |
| `Room.h` | attack spread, reverb, output guard at -3 dBFS | all |

Percussion: `Contact` + `Modes` with the ratios of the bar or skin + `Body`. Strings and winds need one more part, a driver that keeps feeding energy
(bow: friction, reed/lips/air jet: pressure). That driver belongs in here too, next to `Contact.h`.
`src/Piano.h` shows how the parts go together.
