# HANDOFF – FLÜGELSCHLAG

**Stand 23.12.2026:** Erste Testversion des Plugins: Engine V4 (Klang vom Auftraggeber gelobt), GUI in schwarzem Klavierlack mit offenem Flügel, PR mit Labels `test` und `hold` (baut nur Windows).
**Nächster Schritt:** Rückmeldung zur Testversion in der DAW. Danach Homepage-Karte, Manual, Release (`hold` und `test` weg).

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
- Ausgang (`OUT` in `src/Player.h`) so leise, dass der Begrenzer beim Spielen nie arbeitet: zehn Finger mit voller Kraft und Pedal rund -4,5 dBFS. VOLUME wirkt hinter SAG.

**Offen:** Filz und linkes Pedal (`soft` ist Platzhalter), Loslassgeräusch der Dämpfer, evtl. eigener Flügel als zweites Instrument (Aufnahme mit Mikrofonen nötig). Kern nach swtd-common, sobald der Klang abgenommen ist.
