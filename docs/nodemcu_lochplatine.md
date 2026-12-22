# Elektronik im Fuss: NodeMCU, Lochplatine und USB-C

Der Strom für die LEDs läuft vom USB-C-Modul über eine Lochplatine direkt zum Streifen und nicht durch den NodeMCU.
Dessen USB-Buchse und Leiterbahnen sind für den LED-Strom nicht ausgelegt.

```
USB-C VBUS ── Polyfuse ──┬── LED 5V          NodeMCU RX ── 330 Ω ── LED DIN
                         ├── NodeMCU VIN
                         └── Elko +
USB-C GND ───────────────┬── LED GND
                         ├── NodeMCU GND
                         └── Elko −  (heller Streifen am Gehäuse)
```

## Teile

| Teil | Angaben |
|---|---|
| NodeMCU Amica v2 (ESP8266) | mit oder ohne Stiftleisten |
| USB-C-Modul | 20 × 14 mm, 2 Löcher im Abstand 15 mm, mit zwei 5,1-kΩ-Widerständen (Aufdruck «512») |
| Lochplatine | 5 × 7 cm, Schraublöcher im Abstand 63,5 × 40 mm |
| Polyfuse | 3 A Haltestrom |
| Elko | 1000 µF, mindestens 6,3 V, höchstens 9 mm dick und 18 mm lang |
| Widerstand | 330 Ω, 1/4 W |
| Kabel | 0,5 mm² für Strom, dünne Litze für Daten, blanker Kupferdraht 0,8 mm |
| Schrauben | 8× M2,5×6, 2× M2×5 (oder Heisskleber), 4× M3 Senkkopf |
| Netzteil | USB-C, 5 V, mindestens 2 A |

Ohne die 5,1-kΩ-Widerstände an CC1 und CC2 liefert ein USB-C-Netzteil an einem C-auf-C-Kabel keinen Strom.
Andere Masse lassen sich oben in [`faceplate/build_stand.py`](../faceplate/build_stand.py) eintragen.

## Platz im Fuss

![Platz im Fuss](img/fuss_platz.svg)

Über der Bodenplatte sind 11,6 mm frei.

- **NodeMCU:** links, kopfüber verschraubt, Bauteile nach unten. Stiftleisten zeigen nach oben und werden mit dem Seitenschneider
  so gekürzt, dass 2 bis 3 mm über dem Kunststoff stehen bleiben. Schutzbrille tragen. Erst nach dem Flashen kürzen,
  Steckkabel halten danach kaum noch.
- **USB-C-Modul:** hinten rechts an der Öffnung (11,5 × 8 mm). Für Stecker mit grösserem Gehäuse die Öffnung etwas auffeilen.
- **Lochplatine:** in der Mitte. Zu kleine Schraublöcher für M2,5 auf 2,7 mm aufbohren.
  An der hinteren rechten Ecke auf 9 mm Länge 1 mm abfeilen, dort steht ein Schraubpfosten.
- **Elko:** liegt rechts neben der Lochplatine.
- **Schraubklemmen** sind zu hoch (über der Lochplatine sind 7 mm frei), die Kabel werden direkt angelötet.

## So funktioniert eine Lochplatine

- Die Bauteile stecken auf der einen Seite, gelötet wird auf der anderen mit den Kupferringen.
- **Punktraster** (einzelne Ringe): Die Löcher sind nicht verbunden. Die Verbindungen entstehen mit blankem Draht auf der Lötseite.
- **Streifenraster** (durchgehende Kupferbahnen): Die Bahnen müssen **entlang der Reihen** laufen (im Bild waagrecht).
  Dann muss nichts aufgetrennt werden. Die Verbindungen von Reihe zu Reihe entstehen auch hier mit umgebogenen Beinen. In den Reihen 4, 7 und 10 wegen des Stroms trotzdem den Draht auflöten.
- Löten: Spitze etwa 350 °C (bleihaltiges Lot etwas weniger). Ring **und** Bein 1–2 s erhitzen, Lot dazugeben, Lot weg, Spitze weg.
  Gut ist ein glänzender kleiner Kegel. Eine Kugel, die nur obenauf sitzt, nochmals erhitzen.

## Lageplan

![Von oben](img/lochplatine_oben.svg)

![Lötseite](img/lochplatine_unten.svg)

Oben im Bild ist hinten am Fuss. Beim Umdrehen sind links und rechts vertauscht, darum hilft eine Markierung bei Loch 1/1 auf beiden Seiten.
Gezeichnet sind 24 × 18 Löcher. Bei einer anderen Lochzahl ebenfalls von links oben zählen, wichtig sind nur die Abstände.

| Bauteil | von (Spalte/Reihe) | nach |
|---|---|---|
| Polyfuse (Richtung egal) | 17/4 | 17/6 |
| Widerstand 330 Ω, orange-orange-braun (Richtung egal) | 8/12 | 12/14 |
| Elko **+** (langes Bein) | 23/8 | |
| Elko **−** (Seite mit hellem Streifen) | 23/11 | |

| Kabel | Loch | Querschnitt |
|---|---|---|
| USB-C-Modul VBUS (5 V) | 20/4 | 0,5 mm² |
| USB-C-Modul GND | 14/11 | 0,5 mm² |
| LED 5V | 21/8 | 0,5 mm² |
| LED GND | 18/11 | 0,5 mm² |
| LED DIN | 14/14 | dünn |
| NodeMCU VIN | 2/8 | dünn oder 0,5 mm² |
| NodeMCU GND | 2/11 | dünn oder 0,5 mm² |
| NodeMCU RX | 5/12 | dünn |

Am USB-C-Modul bleiben CC1, CC2, D+, D−, SBU1 und SBU2 frei. Hat der LED-Streifen einen JST-Stecker und zusätzlich zwei
einzelne Stromkabel, wird vom JST-Stecker nur die Datenader gebraucht. Seine 5V- und GND-Ader einzeln isolieren.

## Schritt für Schritt

**Bis Schritt 9 bleibt alles stromlos.**

1. **NodeMCU flashen**, solange nichts angelötet ist. Danach muss der Hotspot `WORTUHR-SETUP` erscheinen. Erst dann die Pins kürzen.
2. **LED-Streifen prüfen:** mit dem Multimeter auf Durchgang zwischen 5V und GND messen. Dauerndes Piepsen heisst Kurzschluss,
   der zuerst behoben werden muss.
3. **Probesitz:** die Ecke der Lochplatine abfeilen und alle Teile ohne Löten auf die Bodenplatte legen. Am NodeMCU VIN, GND und RX
   auf der Pin-Seite markieren, denn eingebaut liegt die Beschriftung unten. Teile wieder herausnehmen.
4. **Widerstand** einstecken, Beine auf der Lötseite leicht spreizen und löten.
5. **Polyfuse** einstecken, löten und flach auf die Platine biegen.
6. **Elko:** Beine rechtwinklig biegen, sodass er neben dem rechten Rand liegt. Polung zweimal prüfen, dann löten.
   Falsch herum kann er platzen.
7. **Verbindungen auf der Lötseite:**
   - Die 5V-Schiene (Reihe 7) und die GND-Schiene (Reihe 10) aus blankem Draht oder verdrillter Litze von Spalte 2 bis 23 auflegen, etwa an jedem
     vierten Ring festlöten und auf ganzer Länge verzinnen. Die Schienen verdecken ihre Löcher, darum stecken Beine und Kabel in der Reihe daneben.
   - Beine und Kabelenden aus den Reihen 6 und 8 zur 5V-Schiene biegen und anlöten, die aus Reihe 11 zur GND-Schiene.
   - Reihe 9 bleibt frei, sie trennt 5V von GND.
   - Die kurzen Drähte in den Reihen 4, 12 und 14 auflegen und an beiden Enden anlöten. Überstehende Beine abschneiden.
8. **USB-C-Modul anlöten:** Kabelenden abisolieren, verdrillen, verzinnen, einstecken, löten.
   Für dicke Kabel das Loch auf 1,2 mm aufbohren.
9. **Ohne Strom messen:**

   | Zwischen | Soll |
   |---|---|
   | 5V-Schiene und GND-Schiene | höchstens kurz piepsen, dann still (der Elko lädt) |
   | USB-C VBUS und 5V-Schiene | piepst (Polyfuse leitet) |
   | USB-C GND und GND-Schiene | piepst |
   | RX (5/12) und DIN (14/14), Messbereich Ω | etwa 330 Ω |
   | RX oder DIN und 5V oder GND | kein Piepsen |

10. **Erstes Einschalten, noch ohne NodeMCU und Streifen:** USB-C einstecken und Gleichspannung messen
    (rote Spitze an die 5V-Schiene, schwarze an die GND-Schiene). Soll: **+4,75 bis +5,25 V**. Ein Minuszeichen heisst verpolt.
    Wird etwas warm oder riecht es, sofort ausstecken.
11. **Ausstecken**, eine Minute warten. **NodeMCU** anlöten (VIN, GND, RX): Kabel seitlich an die markierten Pins löten
    und mit Schrumpfschlauch isolieren. Nichts darf über die Pinspitzen hinausragen.
    Nach dem Einstecken erscheint nach etwa 20 s der Hotspot `WORTUHR-SETUP`.
12. **Ausstecken.** **LED-Streifen** anlöten (5V, GND, DIN) und nochmals die erste Zeile aus Schritt 9 messen.
    Nach dem Einstecken läuft die Uhr. Im Hotspot-Betrieb blinken die Minutenpunkte blau.
13. **Testlauf:** etwa 15 Minuten laufen lassen und Polyfuse, Kabel und NodeMCU vorsichtig fühlen. Handwarm ist in Ordnung.
14. **Einbauen:** alles auf die Bodenplatte schrauben, Kabel flach verlegen und mit Heisskleber gegen Zug sichern.

## Firmware später aktualisieren

Die Micro-USB-Buchse des NodeMCU ist nur bei abgenommener Bodenplatte erreichbar.

**Vor dem Anschliessen an den PC VIN trennen**, sonst fliesst der LED-Strom durch den NodeMCU. GND bleibt verbunden, und die Uhr
wird gleichzeitig über USB-C versorgt: Ein stromloser Streifen blockiert die RX-Leitung und damit das Flashen.
Eine Steckverbindung im VIN-Kabel macht das einfach.

## Strombegrenzung

Die Firmware begrenzt die LEDs auf berechnete 1000 mA (`LED_MAX_MA`), dazu kommt der NodeMCU.

## Falls die LEDs flackern

Der Streifen erhält volle 5 V, das Datensignal hat nur 3,3 V. Meist geht das. Wenn nicht, das Datenkabel kürzen
oder eine Diode (1N5400 oder 1N5822, Strich zum Streifen) in das 5-V-Kabel zum Streifen setzen.
