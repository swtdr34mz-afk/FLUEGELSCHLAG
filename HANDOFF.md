# HANDOFF – FLÜGELSCHLAG

**Stand 23.12.2026:** Kern (`core/`) und Klavier-Engine (`src/Piano.h`) fertig zum ersten Anhören, Branch `test/first-sound`. Noch kein Plugin, keine GUI, deshalb noch kein PR (der Build braucht CMakeLists.txt).
**Nächster Schritt:** Urteil zum Klang (5 Beispiele: `tools/demos.py`). Danach Plugin-Hülle wie NACHTEULE, dann GUI.

**Entschieden:** Keine Samples. Erst Klang, dann GUI. Der Kern ist für die ganze Reihe (Percussion, Streicher, Bläser), siehe `core/README.md`.

**Technik**
- Pro Teilton 1–3 gekoppelte Saiten plus seitliche Schwingung; Verlust an den Steg kommt aus den Resonanzen des Resonanzbodens.
- Filzhammer nichtlinear, 4-fach überabgetastet; Dämpfer mit Halbpedal; offene Saiten schwingen mit; Bass knurrt bei hartem Anschlag (Phantom-Teiltöne).
- Geeicht an den Pegeln und Abklingzeiten eines gemeinfreien Flügels (nur Messwerte), 4 Anschlagstärken.
- Zweiter Charakter FILZ: linkes Pedal + Filzstreifen + mehr Mechanik (`FELT` in tools/demos.py).

**Gelernt (mit Test)**
- Mitschwingen anfangs 20 dB zu laut: verwaschen. Soll ca. -15 dB (gemessen 0,1 bis 2,1 s nach dem Anschlag).
- Phantom-Teiltöne wachsen quadratisch: brauchen eine weiche Decke, sonst explodiert der laute Bass.
- Der Direktton braucht `Spread`, sonst klingt der Anschlag nach Cembalo.

**Offen:** Ausgangspegel im Plugin festlegen (Fortissimo liegt roh über 0 dB, der Schutz soll nur selten greifen). Schnelles Wiederanschlagen klingender Tasten anhören. Kern nach swtd-common umziehen, sobald der Klang abgenommen ist.
