# Offene Weite

Eine Unreal-Engine-Projektgrundlage und die vorbereitete 16-Bit-Höhenkarte liegen zusätzlich in [`Unreal/README.md`](Unreal/README.md). Das ist ein erster Migrationsschritt; die Browserfassung bleibt weiterhin erhalten.

Eine kleine 3D-Welt mit HTML, JavaScript und [Three.js](https://threejs.org/). Die Höhenkarte liegt im Originalmaßstab **1:1**. Die Spielfigur ist etwa 1,8 m groß; der grüne Traktor ist an einen Fendt 415 Vario angelehnt.

## Starten

1. Starte im Projektordner einen lokalen Webserver: `python3 -m http.server 8000`.
2. Öffne im Browser <http://localhost:8000>.
3. Warte, bis die Höhenkarte geladen wurde, und klicke auf **„Welt betreten“**.

**Wichtig:** Beim Start ist eine Internetverbindung nötig, damit Three.js von einem öffentlichen CDN geladen werden kann. Der lokale Webserver liefert zusätzlich die Höhenkarte `assets/heightmap.png`; ein Doppelklick auf `index.html` kann das Laden der Datei aus Sicherheitsgründen blockieren.

## Steuerung

- **W / A / S / D**: bewegen
- **Leertaste**: springen
- **Maus ziehen**: Kamera drehen
- **Mausrad**: Kamera heran- oder herauszoomen
- Gehe zum Traktor und drücke **E**, um einzusteigen.
- **Enter**: Motor starten; im Stand erneut drücken, um ihn auszuschalten.
- **W / S**: Gas geben / bremsen
- **Leertaste**: jederzeit zwischen Vorwärts und Rückwärts wechseln
- **A / D**: lenken
- **E**: bei abgestelltem Motor aussteigen
- **Q**: die Scheibenegge hinter dem Traktor an- oder abhängen. Zum Abhängen wird die Egge automatisch angehoben.
- **V**: die angehängte Egge absenken oder heben.
- Die gelbe Walze dreht sich beim Fahren. Wenn die abgesenkte Egge über den Boden gezogen wird, bleibt ein braunes, bearbeitetes Feld zurück.
- In der oberen Leiste schaltest du sanftes Windrauschen und einzelne, unregelmäßige Vogelrufe ein oder aus. Der Kupplungsklick wird über dasselbe Symbol mit stummgeschaltet; Geräusche starten erst nach Klick auf **„Welt betreten“**.
- Die Minikarte zeigt deinen Standort, Blickrichtung und Höhe im **4,61 × 4,56 km** großen Kartenausschnitt. Das **N** und der rote Kompasspfeil markieren Norden.
- Wenn du mit **E** einsteigst, erscheint rechts unten der Tacho bis **100 km/h** samt Motorstatus und Betriebsstunden. Die Betriebsstunden zählen nur bei laufendem Motor und bleiben in diesem Browser gespeichert; die Minikarte sitzt links unten.
- Die grün-gelb-rote Anzeige unter dem Tacho zeigt die Motordrehzahl: ca. **1000 U/min** beim Starten, **800 U/min** im Leerlauf und ca. **1800 U/min** unter Last.
- Das Spiel braucht eine PC-Ansicht mit mindestens **851 px Bildschirmbreite** und **561 px Höhe**; auf Mobilbildschirmen zeigt es stattdessen einen Hinweis.
- Die Scheibenegge steht auf der Wiese direkt hinter dem Traktor. Ein kleiner Punkt zeigt den Standort von Maschinen auf der Minikarte; innerhalb von 5,8 m kuppelt **Q** die Egge an.

## Höhenkarte und Maßstab

- Fläche: **4.610 × 4.560 m**, Maßstab **1:1**
- Originalauflösung: **1494 × 1477 Pixel**, **3,09 m pro Pixel**
- Geländehöhe: etwa **269–366 m** über dem Bezugsniveau der Quelle (ca. **96,2 m** Relief; die Vorschau rundet die absoluten Höhenwerte).
- Ein innerer Mischwaldgürtel aus Laub- und Nadelbäumen rahmt das offene Feld; ein zweiter Waldsaum schirmt die Kartengrenze ab. Die Bäume werden an der richtigen Höhe auf das Gelände gesetzt.
- Die Höhenkarte ist eine 8-Bit-Graustufenkopie; ein kleiner 5×5-Medianfilter entfernt Maßstabsschrift aus der Vorschau und glättet Höhenwerte auf etwa 15 m, ohne die 1:1-Kartenabmessungen zu ändern.
- **?** oben rechts: Spielanleitung erneut öffnen

Im Traktor zeigt der Tacho **0–100 km/h** an. Die Betriebsstunden zählen nur bei laufendem Motor und bleiben im Browser gespeichert. Die Minikarte sitzt links unten; rechts unten werden Tacho und Betriebsstunden angezeigt. Abgestellte Maschinen sind dort durch einen kleinen Punkt markiert.

## Modellmaße

Der vereinfachte Traktor ist ungefähr **4,27 m lang**, **2,48 m breit** und **2,95 m hoch**; der Radstand beträgt etwa **2,42 m**. Die Modellmaße sind Richtwerte, keine exakte technische Zeichnung.

Der Traktor fährt mit Metern pro Sekunde; die Spielfigur geht mit 2,2 m/s. Auch Lauf- und Fahrwege, Hangneigungen, Bearbeitungsbreite und die Positionsanzeige verwenden echte Meter.
