# HANDOFF – FLÜGELSCHLAG

**Stand 23.12.2026:** Zweite Engine. Die erste (reine Physik) klang nicht nach Flügel und ist raus. Jetzt: jede Taste besteht aus gemessenen Resonanzen eines Konzertflügels (`src/Grand.h`), gespielt wird berechnet. Branch `test/first-sound`, noch kein Plugin, keine GUI, noch kein PR (der Build braucht CMakeLists.txt).
**Nächster Schritt:** Urteil zum Klang der V2-Beispiele. Danach Plugin-Hülle wie NACHTEULE, dann GUI.

**Entschieden:** Keine Samples im Plugin. Erst Klang, dann GUI. Mechanikgeräusche leise.
**Rückmeldung zu V1:** Nr. 3 „20 % Klavier“, Nr. 4 gut, aber synthetisch, Filz-Klavier zu dumpf fürs Klavier und zu hell fürs Pedal, Mechanik zu laut, Zusammenspiel unecht. Filz/linkes Pedal ist in V2 noch nicht neu gemacht (`soft` ist nur ein Platzhalter).

**Technik**
- 30 gemessene Tasten (kleine Terzen), dazwischen verschoben und leicht verändert. Je Teilton bis zu 3 Schwingungen (Tonhöhe, Verlust, Pegel/Phase links und rechts), 5 Anschlagstärken, dazu 66 kurze Holzresonanzen je Taste und zwei Rauschbänder.
- Quelle: Salamander Grand Piano, Alexander Holm, CC BY 3.0 (steht im README, muss auch ins Manual).
- Abgleich: in echten Einspielungen von 30 Hz bis 6 kHz bis auf ca. 1 dB wie die Aufnahmen.

**Gelernt**
- Einzeltöne messen reicht nicht, immer auch ein echtes Stück gegen die Aufnahmen spielen. Demo-Stücke mit echten Pianisten-MIDIs, getippte klingen unecht (MIDIs unter NC-Lizenz nicht ins Repo).
- Dämpfer muss vor dem Anschlag oben sein. Tiefe Schwingungen brauchen einen längeren Anschlagimpuls, sonst klickt es.
- Leise Schichten: Höhen im Aufnahmerauschen, deshalb pro Taste nachgeeicht.

**Offen:** Filz und linkes Pedal, Ausgangspegel, evtl. eigener Flügel als zweites Instrument (Aufnahme mit Mikrofonen nötig, tools/profile.py kann das). Kern nach swtd-common, sobald der Klang abgenommen ist.
