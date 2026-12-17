# Unreal-Übertragung: Offene Weite

Dieses Verzeichnis ist eine eigenständige Unreal-Engine-Version; das Browser-Spiel bleibt daneben erhalten. Das UE-5.9-Grundgerüst enthält Fahrsteuerung, Motor-/Drehzahlanzeige, zwei Bulldogs und eine stilisierte Scheibenegge. Der Bulldog hat nun versetzte Kabinenteile, größere bodennahe Reifen, rote Felgen und eine sichtbare Fahrerfigur. Die Egge ist auf etwa 3 m Arbeitsbreite mit zwei Scheibenreihen und gelber Packerwalze ausgelegt. Sie besteht weiterhin aus Unreal-Grundformen, nicht aus einem Hersteller-3D-Modell. Die 8-Bit-Höhenkarte liegt als importfähige 16-Bit-RAW-Datei bereit.

## Projekt öffnen

1. Unreal Engine **5.9** und einen passenden C++-Compiler installieren.
2. `Unreal/OffeneWeite/OffeneWeite.uproject` öffnen und die C++-Module bauen lassen.
3. Eine neue leere Level-Datei erstellen und speichern.
4. Im Landscape-Modus **Import from File** wählen und `Content/Import/OffeneWeite_2017.r16` importieren. Die Datei ist **2017 × 2017**, 16-bit little-endian.
5. Für eine quadratische 4-km-Landscape die Skalierung **X 198,4 cm**, **Y 198,4 cm**, **Z 18,79** verwenden. Damit belegt die 2017 × 2017-Höhenkarte ungefähr 4 × 4 km; die vertikale Höhenspanne bleibt etwa 96,2 m.
6. Das Level als `Content/Maps/OffeneWeite` speichern und in `Config/DefaultEngine.ini` für `GameDefaultMap` und `EditorStartupMap` eintragen. Nach dem Anlegen des Landscapes kann die temporäre flache Testfläche im Traktor-Code entfernt werden.

Die mitgelieferte `Entry`-Startkarte ist im Editor absichtlich leer. Eine schwarze Editor-Ansicht mit nur einem `PlayerStart` ist vor dem Spielstart normal; klicke auf den grünen **Play**-Pfeil, um den zur Laufzeit erzeugten Traktor, Boden, Himmel und Licht zu sehen. Der aktuelle Laufzeitboden ist eine flache, dunkelgrüne Wiese in einem 4 × 4-km-Quadrat; Spieler und Traktoren werden am sichtbaren Außenrand angehalten. Die beigefügte Farming-Simulator-Textur wurde nicht importiert, weil ihre Nutzungsrechte für ein anderes Spiel aus der Mod-Seite nicht hervorgehen. Die Höhenkarte kann später als Landschaft in denselben Maßstab importiert werden.

Die RAW-Datei lässt sich bei Bedarf aus der Originalkarte erneut erzeugen:

```sh
python3 Unreal/Tools/convert_heightmap.py
```

## Windows-EXE paketieren

Zum Erstellen einer eigenständigen Windows-Version muss der Unreal Editor geschlossen sein. Auf Windows im Ordner `Unreal` die Datei `Package-Windows.bat` doppelklicken. Das Skript verwendet UE 5.9 unter dem aus dem Buildlog bekannten Pfad `C:\not epic\UE_5.9`; wenn die Engine woanders installiert ist, vorher in einer Eingabeaufforderung `set UE_ROOT=C:\Pfad\zu\UE_5.9` ausführen und die Batch-Datei aus diesem Fenster starten. Die Development-Version wird nach `OffeneWeite/Build/Windows` gepackt. Dort `OffeneWeite.exe` suchen und zum Weitergeben den ganzen Spielordner behalten, nicht nur die EXE. Diese Umgebung kann keine Windows-EXE erzeugen; Build und Start des Pakets erfolgen lokal mit Unreals Windows-Toolchain.

## Steuerung im Prototyp

- Zu Fuß: **W / A / S / D** bewegen, **F** sprinten, **Leertaste** springen; die Maus umsehen und das Mausrad zoomen lassen.
- Neben einem Traktor **E** drücken, um in das nächstgelegene Fahrzeug einzusteigen. Im Traktor mit **E** aussteigen; während des Aussteigens bremst er sicher ab.
- Zu Fuß führt **Tab** direkt in den jeweils nächsten Bulldog; im Traktor wechselt **Tab** zum anderen Fahrzeug.
- Im Traktor: **W / S** Gas und bremsen, **A / D** lenken, **Leertaste** Fahrtrichtung wechseln.
- **Enter** startet oder stoppt den Motor.
- **M** öffnet/schließt die Feldkarte mit der gespeicherten Bodenbearbeitung; **−/+** verkleinert/vergrößert den Kartenausschnitt (4 km bis 250 m). Die Karte bleibt auf Spieler/Traktor zentriert. Während sie offen ist, pausieren Fahren und Kamerasteuerung.
- Die blaue Zeitanzeige steuert den Kalender: **−/+** anklicken, **9** langsamer/Pause oder **0** schneller. Die Stufen sind **Pause, x1, x2, x10, x500, x1000 und x2000**. **P** öffnet das Pausenmenü und hält die Uhr an. Die rote Anzeige zeigt die 24-Stunden-Uhr, die gelbe das Datum im Format **01.Januar.2025**. Zum Jahreslauf springt der Kalender pro Monat über den **1., 10. und 20.** zum nächsten Monatsanfang. Uhr, Datum, Zeittempo und der separate Tageszähler fürs Pflanzenwachstum werden mit dem Spielstand gespeichert.
- **Q** kuppelt die Egge im Umkreis von 5,8 m an oder ab; **V** hebt oder senkt sie.
- Beim Spielstart erscheint zuerst ein Menü; die Weltobjekte werden erst mit **Spiel starten** erzeugt. **Spiel laden** lädt Spielerposition, beide Traktoren und Einstellungen. Standardmäßig öffnet **P** das Menü (im Tastenmenü umbelegbar); **ESC** bleibt zum Stoppen des Unreal-Editor-Playtests frei. Speichere über **Spiel speichern**, beende über **Spiel beenden** oder kehre über **Weiterspielen** zurück.
- Wenn du aus dem fahrenden Traktor aussteigst oder etwa **0,65 Sekunden** kein Gas gibst, bremst er automatisch; selbst bei Höchstgeschwindigkeit steht er in ungefähr **1,6 Sekunden**. Der Motor bleibt dabei an.
- In den Einstellungen lässt sich die Master-Lautstärke per Klick auf den Regler ändern und zwischen **randlosem Vollbild** und **Fenster** umschalten. Die Optionen werden zusammen mit dem Spielstand im Unreal-Save-Slot gespeichert.
- Die Sämaschine hat **4 Reihen im Abstand von 75 cm** (3 m Arbeitsbreite). **B** schaltet sie ein oder aus; aktive Saatkästen leuchten orange. Mit **V** senkst oder hebst du das Gerät. Die Saatfurche bleibt erhalten; Maiskörner liegen alle **20 cm**. Vorderräder schwenken beim Lenken mit, und die Radrotation ist auf Vorwärtsfahrt ausgerichtet. Das Pflanzenalter wird aus dem tatsächlichen Kalenderdatum relativ zum Pflanzdatum berechnet (Saat am 01.01.2025: am 02.01. einen Tag, am 10.01. neun Tage alt). Pro verstrichenem Kalendertag wächst der Stängel 15 cm hoch und 0,33 cm breit, bis er nach 15 Tagen **225 cm Höhe und 4,95 cm Breite** erreicht. Ab Tag 5 entstehen pro Pflanze reproduzierbar 2–4 Blätter, mindestens eines links und eines rechts; ab Tag 10 kommen Kolben und gelbe Rispe hinzu. Pflanzdatum und Pflanzenstand werden gespeichert. Die orange Feldkarte markiert ausgesäte 1 × 1-m-Rasterfelder. Boden und Pflanzen werden innerhalb eines Radius von **100 m** um Spieler/Traktor fein gerendert; außerhalb bleiben sie gespeichert und erscheinen bei der Rückkehr wieder. Beim An-/Abkuppeln sowie Heben/Senken ertönt ein kurzer Klick.
- Unter **Tastenbelegung** sind die Aktionen auf zwei Seiten für **zu Fuß/Allgemein** und **Traktor** getrennt. Zu Fuß bleibt der Mauszeiger sichtbar, beim Fahren im Traktor wird er ausgeblendet. Mausrad-Empfindlichkeit im unteren Regler einstellen; Aktion anklicken und eine neue Taste drücken. **Rücktaste** bricht die Tastenaufnahme ab.

Der Bulldog und die rote Scheibenegge sind stilisierte Modelle aus Unreal-Grundformen, keine detailgetreuen Hersteller-Modelle. **Q** kuppelt die Egge an oder ab, **V** senkt oder hebt sie. Boden, Saatkörner, Pflanzalter und Rasterdaten werden dauerhaft in dünn besetzten **10 × 10 m** Speicher-Kacheln mit **2,5-cm-Bit-Raster** gesichert. Für jedes Maiskorn wird das echte Kalenderdatum der Aussaat gespeichert; das Alter wird bei Anzeige aus diesem Datum und dem aktuellen Datum ermittelt. Damit entspricht ein am 01.01.2025 gesätes Korn am 02.01. einem Tag und am 10.01. neun Tagen. Frühere Spielstände werden beim Laden anhand ihres damaligen Pflanzenalters in die aktuelle Datumsbasis umgerechnet. Mais wird alle **20 cm** gesät und wächst bis Tag 15 auf **225 cm × 4,95 cm**. Jede Pflanze erhält eine reproduzierbare, beidseitige Anordnung von 2–4 Blättern; Kolben und Rispe erscheinen an Tag 10. Gesäte Bereiche sind auf der Feldkarte orange als **1 × 1-m-Zellen** markiert. Die Pflanzen werden im Nahbereich aus Stängel-, Blatt-, Kolben- und Rispen-Quadern aufgebaut und außerhalb des 100-m-Sichtbereichs nur ausgeblendet, nicht gelöscht. Diese Änderungen wurden statisch geprüft, aber noch nicht in Unreal gebaut. Das Höhenkartenformat und die Importparameter folgen der [Epic-Dokumentation zum Landscape-Höhenkartenimport](https://dev.epicgames.com/documentation/unreal-engine/importing-and-exporting-landscape-heightmaps-in-unreal-engine).
