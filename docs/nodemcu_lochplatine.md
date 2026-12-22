# NodeMCU mit Stromverteilung auf der Lochplatine

Der LED-Strom läuft nicht mehr durch den NodeMCU, sondern vom USB-C-Modul direkt zum Streifen.

```
USB-C-Modul 5V ── Polyfuse 3 A ──┬── 5V-Schiene ──┬── LED-Streifen 5V (beide roten Drähte)
                                 │                └── NodeMCU VIN
                              Elko (+)
                              1000 µF
                              Elko (−)
                                 │
USB-C-Modul GND ─────────────────┴── GND-Schiene ─┬── LED-Streifen GND (beide)
                                                  └── NodeMCU GND

NodeMCU RX (GPIO3) ── 330 Ω ── LED-Streifen DIN
```

- **Elko-Polung:** Der Streifen auf dem Gehäuse markiert Minus. Falsch herum kann er platzen.
- 5V- und GND-Schiene mit dickem Draht oder viel Zinn ausführen, die dünnen Kupferringe allein reichen nicht.
- Netzteil: 5 V, mindestens **2 A**. Die LEDs sind auf berechnete 1000 mA begrenzt (`LED_MAX_MA`), dazu kommt der NodeMCU.

## Reihenfolge

1. NodeMCU **ohne alles andere** per Micro-USB flashen: `pio run -e nodemcuv2 -t upload`
2. Streifen allein prüfen, ohne Strom: zwischen 5V und GND darf das Multimeter keinen Durchgang zeigen.
   Der Grund für den Ausfall des ersten NodeMCU wurde nie gemessen.
3. Lochplatine löten, **noch ohne NodeMCU und Streifen**. Durchgang 5V–GND prüfen (mit Elko piepst es höchstens kurz).
4. USB-C einstecken und messen: 5V-Schiene gegen GND etwa 5 V, Plus und Minus richtig herum.
5. Ausstecken, NodeMCU und Streifen anlöten, wieder einstecken.

## Micro-USB später nur noch ohne Streifen

Hängt der NodeMCU per Micro-USB am PC und ist der Streifen verbunden, fliesst der LED-Strom wieder durch das Board.
Zum Flashen darum **VIN von der 5V-Schiene trennen und die Uhr gleichzeitig über USB-C versorgen**. GND bleibt verbunden.
(Der Streifen braucht Strom, weil er sonst die RX-Leitung blockiert.) Am einfachsten geht das mit einem Stecker oder Jumper in der VIN-Leitung.

## Falls die LEDs flackern

Der Streifen erhält jetzt volle 5 V, das Datensignal hat nur 3,3 V. Meist geht das. Wenn nicht, das Datenkabel kürzen
oder eine Diode (1N5400 oder 1N5822, Strich zum Streifen) in die 5-V-Leitung zum Streifen setzen.
