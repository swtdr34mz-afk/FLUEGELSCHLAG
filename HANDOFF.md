# HANDOFF – FLÜGELSCHLAG

**Stand 23.12.2026:** Dritte Engine (V3). Jede Taste besteht aus gemessenen Resonanzen eines Konzertflügels (`src/Grand.h`), jetzt samt Einschwingvorgang; gespielt wird berechnet. Branch `test/first-sound`, noch kein Plugin, keine GUI, noch kein PR (der Build braucht CMakeLists.txt).
**Nächster Schritt:** Urteil zu den V3-Beispielen. Danach Plugin-Hülle wie NACHTEULE, dann GUI.

**Entschieden:** Keine Samples im Plugin. Erst Klang, dann GUI. Klangziel ist das Yamaha-Klavier des Auftraggebers (Aufnahmen nur zum Vergleichen, nicht im Repo).
**Rückmeldungen:** V1 (reine Physik) „20 % Klavier“, Mechanik zu laut, Filz falsch. V2 „auf dem richtigen Weg“, aber gummiartig, Anschlag wie Spielzeug, Knacken.

**Technik**
- 30 gemessene Tasten (kleine Terzen), dazwischen verschoben. Je Teilton bis zu 3 lange Schwingungen plus 3 kurze Begleiter, dazu ein Raster kurzer Holzresonanzen (rund 260 kurze je Taste, 5 Anschlagstärken). Alles zusammen beginnt genau bei null.
- Quelle: Salamander Grand Piano, Alexander Holm, CC BY 3.0 (steht im README, muss auch ins Manual).
- Abgleich mit den Aufnahmen: Mitte der Tastatur bis auf 1 dB, auch in den ersten 12 ms. Schwächer: tiefer Bass über 2,5 kHz (-4 dB, laut mehr), höchste Oktave über 6 kHz, Rumpeln unter 150 Hz nach 0,3 s.

**Gelernt**
- Gummi/Spielzeug = der Ton war sofort voll da. Ein echter Flügel braucht 10 bis 40 ms, darüber liegt der Hammerbiss. Immer die ersten 12 ms einzeln prüfen.
- Knacken = Summe der Schwingungen startet nicht bei null. Spitzen über 9 kHz an den Notenanfängen zählen und mit den Aufnahmen vergleichen.
- Einzelpegel der Teiltöne nie nachträglich verstellen (auch nicht zufällig), sonst hebt sich der Start nicht mehr auf. Klangregler gehören hinter die Engine.
- Einzeltöne UND echte Einspielungen prüfen (Pianisten-MIDIs unter NC-Lizenz nicht ins Repo).

**Offen:** Filz und linkes Pedal (`soft` ist Platzhalter), Ausgangspegel, Loslassgeräusch der Dämpfer, evtl. eigener Flügel als zweites Instrument (Aufnahme mit Mikrofonen nötig). Kern nach swtd-common, sobald der Klang abgenommen ist.
