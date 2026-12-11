# Wortuhr (Schweizerdeutsch): Druckdateien

Alles, was für die fertige Uhr gebraucht wurde. Lizenz: siehe [LICENSE.md](LICENSE.md)
(CC BY-NC-SA 4.0, abgeleitet von johniaks Modell). Rückwand und Elektronik-Box: Originale von MakerWorld.

## Faceplate (12 Schraubpfosten)

Mit der Front nach unten drucken. Pro Seite 3 Schraubpfosten (Ecken plus 2 dazwischen), damit die
Rückwand überall plan anliegt.

| Variante | Ordner | Buchstaben |
|---|---|---|
| Zwei Farben (AMS) | `faceplate_ch.3mf` | 0-1,2 mm transparent, 1,2-1,6 mm weiss |
| Nur weisses PLA, heller | `nur-weiss-0.4mm/` | 0,4 mm weiss vorne, Rest offen |
| Nur weisses PLA, gleichmässiger | `nur-weiss-0.6mm/` | 0,6 mm weiss vorne, Rest offen |

Gegen Durchleuchten an den Buchstabenrändern: Elefantenfuss-Kompensation 0, „Dünne Wände erkennen“ an,
10 Bodenschichten, Prime Tower, kein Flush ins Objekt.

## Bohrschablone für die Rückwand

`bohrschablone.3mf`: zwei Streifen. Mit den Stiften in die bestehenden Eckenlöcher stecken,
die zusätzlichen Löcher anzeichnen und mit 3,3 mm bohren.
Streifen **A** für oben und unten, Streifen **B** für links und rechts.

## Fuss mit NodeMCU-Fach (`fuss/`)

`fuss_und_bodenplatte.3mf` ist schon richtig gedreht: Fuss mit der Oberseite aufs Bett, Platte flach,
keine Stützen. 16 mm hoch, so breit wie die Uhr, die Uhr lehnt 8° nach hinten.

1. Fuss bei offener Unterseite mit 4× M3×16 (Innensechskant, Winkelschlüssel) durch Rückwand in die
   4 unteren Pfosten schrauben.
2. NodeMCU Amica (ohne Stiftleisten unten) mit 4× M2,5×6 auf die Abstandshalter der Bodenplatte
   schrauben, Micro-USB nach hinten.
3. Displaykabel rechts vorne von oben in die Aussparung legen.
4. Bodenplatte mit 4× M3 Senkkopf von unten einschrauben (Senkungen, steht plan).

## Skripte (`../`)

- `build_faceplate.py`: Faceplate aus dem Original-STL, `--posts-all` für die 12 Pfosten
- `build_drill_guide.py`: Bohrschablone
- `build_stand.py`: Fuss und Bodenplatte
