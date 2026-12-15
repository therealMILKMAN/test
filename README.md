# Offene Weite

Eine kleine 3D-Welt mit HTML, JavaScript und [Three.js](https://threejs.org/). Die Spielfigur ist im Spiel etwa 1,8 m groß. Steige in einen grünen, an einen Fendt 415 Vario angelehnten Traktor mit roten Felgen und fahre über das flache Feld.

## Starten

1. Öffne `index.html` in deinem Browser.
2. Klicke auf **„Welt betreten“**.

**Wichtig:** Beim Öffnen muss eine Internetverbindung bestehen, damit Three.js von einem öffentlichen CDN geladen werden kann. Es ist keine Installation nötig.

## Steuerung

- **W / A / S / D**: bewegen
- **Leertaste**: springen
- **Maus ziehen**: Kamera drehen
- **Mausrad**: Kamera heran- oder herauszoomen
- Gehe zum Traktor und drücke **E**, um einzusteigen.
- **W / S**: vorwärts / rückwärts fahren
- **A / D**: lenken
- Drücke **E** im Stand, um wieder auszusteigen.
- **Q**: die Scheibenegge hinter dem Traktor an- oder abhängen. Zum Abhängen wird die Egge automatisch angehoben.
- **V**: die angehängte Egge absenken oder heben.
- Die gelbe Walze dreht sich beim Fahren. Wenn die abgesenkte Egge über den Boden gezogen wird, bleibt ein braunes, bearbeitetes Feld zurück.
- In der oberen Leiste schaltest du das leise Windrauschen und die einzelnen, unregelmäßigen Vogelrufe ein oder aus. Der Kupplungsklick wird über dasselbe Symbol mit stummgeschaltet; Geräusche starten erst nach Klick auf **„Welt betreten“**.
- Die Minikarte zeigt deinen genauen Standort und deine Blickrichtung innerhalb der **100 × 100 m** großen Welt. Das **N** und der rote Kompasspfeil markieren Norden.

## Weltkarte und Landschaft

Das begehbare Feld ist auf **100 × 100 m** begrenzt. Ein dichter Mischwald aus Laub- und Nadelbäumen sowie Hügel schirmen den Rand ab; die Minikarte zeigt deine Position und Blickrichtung.
- **?** oben rechts: Spielanleitung erneut öffnen

## Modellmaße

Der vereinfachte Traktor ist ungefähr **4,27 m lang**, **2,48 m breit** und **2,95 m hoch**; der Radstand beträgt etwa **2,42 m**. Die Modellmaße sind Richtwerte, keine exakte technische Zeichnung.

Falls dein Browser die Seite nicht direkt öffnet, starte im Projektordner einen lokalen Webserver mit `python3 -m http.server 8000` und öffne danach <http://localhost:8000>.
