# Wortuhr (Schweizerdeutsch): Druckdateien

Alle Teile für die fertige Uhr. Lizenz: siehe [LICENSE.md](LICENSE.md)
(CC BY-NC-SA 4.0, abgeleitet von johniaks Modell). Die Rückwand hier ist vom Original abgeleitet.

## Faceplate (12 Schraubpfosten)

Mit der Front nach unten drucken. Pro Seite 3 Schraubpfosten (Ecken plus 2 dazwischen), damit die
Rückwand überall plan anliegt.

| Variante | Datei / Ordner | Buchstaben |
|---|---|---|
| Zwei Farben (AMS) | `faceplate_ch.3mf` | 0-1,2 mm transparent, 1,2-1,6 mm weiss |
| Nur weisses PLA | `nur-weiss-0.4mm/` | 0,4 mm weiss vorne, Rest offen |

Gegen Durchleuchten an den Buchstabenrändern: Elefantenfuss-Kompensation 0, „Dünne Wände erkennen“ an,
10 Bodenschichten, Prime Tower, kein Flush ins Objekt.

## Rückwand mit 12 Löchern

`rueckwand_12_loecher.stl`: die Original-Rückwand mit 8 zusätzlichen Löchern (d3,3), passend zu den
12 Pfosten der Faceplate. Flach drucken.

## Fuss mit NodeMCU, Lochplatine und USB-C (`fuss/`)

![Bodenplatte und Fuss](fuss/vorschau.png)

`fuss_und_bodenplatte.3mf` enthält beide Teile richtig gedreht: Fuss mit der Oberseite aufs Bett, Platte flach,
keine Stützen. Einzeln: `fuss.stl` und `bodenplatte.stl`. Der Fuss ist 16 mm hoch und so breit wie die Uhr, die Uhr lehnt 8° nach hinten.

Zusammenbau (Verdrahtung: [docs/nodemcu_lochplatine.md](../docs/nodemcu_lochplatine.md)):

1. Fuss bei offener Unterseite mit 4× M3×16 (Innensechskant, Winkelschlüssel) durch die Rückwand in die
   4 unteren Pfosten der Frontplatte schrauben. Die Rückwand wird dabei mit festgeschraubt.
2. Auf die Bodenplatte schrauben:
   - Lochplatine mit 4× M2,5×6 und dünner Unterlegscheibe (die Löcher sind 4,2 mm tief)
   - NodeMCU Amica v2 mit den Pins nach oben (auf 2 bis 3 mm gekürzt) und der Micro-USB-Buchse nach hinten, 4× M2,5×6
   - USB-C-Modul in seine Führung, Buchse nach hinten, 2× M2×5 oder Heisskleber
3. LED-Kabel rechts vorne von oben in die Aussparung legen.
4. Bodenplatte mit 4× M3 Senkkopf von unten einschrauben.

## Skripte (`../faceplate/`)

- `build_faceplate.py`: Faceplate aus dem Original-STL, `--posts-all` für die 12 Pfosten
- `build_back.py`: Rückwand aus dem Original-STL, `--all` für 12 Löcher
- `build_stand.py`: Fuss und Bodenplatte
