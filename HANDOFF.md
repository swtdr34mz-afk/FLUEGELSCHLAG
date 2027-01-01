# HANDOFF – FLÜGELSCHLAG

**Stand 26.12.2026:** 1.3 draußen, Mono-Fix und rundere Höhen (PR #4) zum Release freigegeben. Kein offener PR.

**Entschieden:** Keine Samples im Plugin. Erst Klang, dann GUI. Klangziel ist das Yamaha-Klavier des Auftraggebers (Aufnahmen nur zum Vergleichen, nicht im Repo). SAG und CLEAN UP gehören dazu, ab Werk an (SAG HEAVY wie NACHTEULE).
**Rückmeldungen:** V1 „20 % Klavier“. V2 gummiartig, Knacken. V3 „wir kommen der Sache näher“.

**Technik**
- `src/Piano.h` die Tasten, `src/Player.h` alles zwischen Taste und Ausgang (SAG, CLEAN UP, Bühne, Hall, Schutz). Das Plugin soll nur `Player` benutzen.
- 30 gemessene Tasten, 5 Anschlagstärken (Aufnahmestufen 1, 4, 8, 12, 16). Je Taste rund 185 lange Schwingungen (Teiltöne und das, was dazwischen klingt) und 260 kurze für den Anschlag.
- SAG: leise Tasten kommen bis zu 27 ms später, harte Akkorde geben nach und blühen auf (`core/Touch.h`). CLEAN UP: tiefe Töne über einem noch tieferen geben ihren Grundton ab; ein neuer Bass unter dem Pedal räumt den alten sanft weg.
- Jeder Teilton startet samt seinen Begleitern bei null, deshalb darf sein Pegel je Anschlag und je Taste leicht schwanken.
- Quelle: Salamander Grand Piano, Alexander Holm, CC BY 3.0 (steht im README, muss auch ins Manual).
- Abgleich bei mittelstarkem Anschlag: 30 Hz bis 6 kHz überwiegend unter 1 dB. Schwächer: ganz harter Bass über 6 kHz, tiefes Holzrumpeln nach 1 s.

**GUI**
- `tools/design/action.py` (Innenleben, 10 Bilder), `front.py` (Front und Regler), `assets.py` (macht daraus `res/gui`). Blender als Python-Paket: `pip install bpy`. Volle Größe: action `100 32`, front `100 48 panel`, `100 32 knob`.
- Editor bewegt je Taste eine Spalte durch die 10 Bilder. Maße in `src/PluginEditor.cpp` und `front.py` müssen gleich sein.
- Test samt Bildern: cmake mit `-DFL_TOOLS=ON`, Ziel `fl_render`, dann `xvfb-run fl_render shots`.

**Gelernt**
- Gummi/Spielzeug = der Ton war sofort voll da. Immer die ersten 12 ms einzeln prüfen.
- Knacken = die Summe startet nicht bei null. Messung und Engine müssen dieselben Pegel benutzen (`G` in tools/attack.py). Spitzen über 9 kHz an Notenanfängen zählen.
- Nah beieinander liegende Schwingungen gemeinsam ausgleichen, sonst zählt derselbe Klang doppelt.
- Einzeltöne UND echte Einspielungen prüfen (Pianisten-MIDIs unter NC-Lizenz nicht ins Repo).

- STRINGS: nur echte Teiltöne dürfen offene Saiten sein (Holzrumpeln unter dem Grundton brummte sonst im Cluster mit), gespielte Tasten antworten nicht doppelt, die mitschwingenden Saiten bleiben hinter dem Ton (`HALO` in `src/Piano.h`). Cluster immer mitprüfen.
- Stimmung (2.1.2027, Meldung #559): der vermessene Flügel hatte selbst Fehler, und jede gemessene Taste gilt für drei. `src/Tuner.h` (auch in GRAIN PIANO, dort `dsp/grand/`) zieht beim Bauen verstimmte Saiten heran und lässt fremde Töne dicht neben einem Teilton mit dem Anschlag ausklingen (Abklingen kürzen, nie den Pegel: sonst knackt der Start). Maß: Schwankung des Grundtons je Taste, alt bis 8,7 Cent, jetzt unter 3; Test in `tools/fl_engine_test.cpp`.
- Ausgang (`OUT` in `src/Player.h`) so leise, dass der Begrenzer beim Spielen nie arbeitet: zehn Finger mit voller Kraft und Pedal rund -4,5 dBFS. VOLUME wirkt hinter SAG.
- Loslassen: `DAMPER` in `src/Scale.h` und `land` in `src/Piano.h` sind an den Yamaha-Aufnahmen abgeglichen (mittleres C: -8 dB nach 0,1 s, rund -20 nach 0,2 s, -30 nach 0,4 s). Schneller klingt abgehackt. Wer DAMPER ändert, muss `oldTo` (CLEAN UP) mitziehen.
- Mono: Tasten, deren rechte Seite gegen die linke drückte, sind rechts als Ganzes umgepolt (`side()` in `src/Piano.h`). Nie einzelne Teiltöne umpolen: ihre Anschläge heben sich am Start nur gemeinsam auf, sonst knackt es. `src/Trim.h` ist danach nachgezogen.
- Höhen: hart gespielt klang die obere Hälfte wie ein 90er-ROMpler. Ab E3 (52, voll ab 66) wächst die Farbe harter Anschläge nur halb so schnell (`FELTED`), dazu schließt sich der Bereich über 4 kHz um bis zu 6 dB (`CLOSED`). Maßstab ist das Höhenprofil der tiefen Lage, die gefällt. Leise Töne nicht anfassen, sonst wird es dumpf.
- Wandern: ein Teil jedes Teiltons läuft minimal schneller und zieht zur anderen Seite; beide starten zusammen exakt wie gemessen, sonst knackt der Anfang. Schimmer und Korpus werden vom Ton angestoßen, nie vom Hammer.

**Offen:** Filz und linkes Pedal (CC 67 macht den Ton nur weicher, eigener Klang fehlt), Loslassgeräusch der Dämpfer, evtl. eigener Flügel als zweites Instrument (Aufnahme mit Mikrofonen nötig). Kern nach swtd-common, sobald der Klang abgenommen ist.

- MTS-ESP (24.12.2026): `swtd::Tuning tuning` in the processor, the engines read `tuned[key]` in semitones all the time. Check: target `TuningTest` (`-DSWTD_STANDARD=ON`, needs /usr/local/lib/libMTS.so, see build.yml). Not checked by hand: M1CR0 and this plugin together in a DAW.
