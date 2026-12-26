# Schraubenspecht für FreeGEOS

Ein Denkspiel im Wald: Bunte Hölzer sind auf ein Brett geschraubt. Wer die
Schrauben geschickt in freie Löcher versetzt, lässt ein Holz nach dem anderen
herunterfallen. Der Specht fiebert mit, und manchmal schaut ein Holzwurm aus
einem Loch.

![Spiel in FreeGEOS](bilder/schraubenspecht.gif)

| 1024 x 768 | VGA 640 x 480, 16 Farben |
|---|---|
| ![1024 x 768](bilder/spiel.png) | ![VGA](bilder/vga-16-farben.png) |

## Installation

`fertig/specht.geo` in den Ordner `WORLD` kopieren und **Schraubenspecht**
öffnen. `spechtec.geo` ist die Fehlerprüf-Version.

## Regeln

- Schraube anklicken, dann ein freies Loch anklicken (oder hinüberziehen).
- An zwei Schrauben sitzt ein Holz fest, an einer pendelt es, ohne fällt es.
- Eine Schraube passt nur, wo kein Holz im Weg ist oder wo ein Loch des Holzes
  genau über dem Loch im Brett liegt.
- Fallende Hölzer prallen an Schrauben ab und können an ihnen hängen bleiben.
- Sind alle Hölzer unten, ist das Brett geschafft.

## Bedienung

| Eingabe | Wirkung |
|---|---|
| Pfeiltasten, Leertaste oder Eingabe | Loch auswählen, Schraube nehmen und setzen |
| Esc | Schraube wieder hineindrehen |
| Z, Rücktaste | Zug zurücknehmen (bis zu 60) |
| H | Tipp |
| D | der Specht bohrt ein Zusatzloch, einmal je Brett |
| L | die ganze Lösung vorführen |
| N, F2 | Brett von vorn |
| B | Brett auswählen |
| V | volle Fenstergröße ein / aus |
| T | Töne ein / aus |

48 Bretter, von 2 bis 12 Hölzern. Offen ist immer das erste ungelöste und die
zwei danach. Drei Sterne gibt es ohne Tipp und Bohren mit höchstens zwei Zügen
über dem Ziel. Sterne und Optionen stehen in `GEOS.INI` unter
`[Schraubenspecht]`.

## Quelltext

| Datei | Inhalt |
|---|---|
| `specht.goc` | Klassen, Menüs, Zustand, Nachrichten – **hier anfangen** |
| `srlogik.goh` | Spielablauf, Zurücknehmen, Tipp, Eingaben |
| `srphysik.goh` | Schrauben und Hölzer: pendeln, fallen, hängen bleiben |
| `srbeweg.goh` | Specht, Holzwurm, fliegende Schrauben, Konfetti |
| `srbild.goh` | Wald, Brett und was sich darauf geändert hat |
| `srtafel.goh` | Leiste, Knöpfe, Sprechblase, Tafel |
| `srmal.goh`, `srasm.h` | Bilder im Speicher zusammensetzen |
| `srton.goh` | Klänge |
| `srlevel.goh` | die Bretter samt Lösungen, erzeugt von `tools/level.c` |
| `srsprite.goh` | Palette und Bilder, erzeugt von `tools/make_sprites.py` |
| `sricon.goh` | Programmsymbol, erzeugt von `tools/make_icon.py` |

Alle Texte liegen in Ressourcen und lassen sich im ResEdit übersetzen. Schrift
ist die Systemschrift. Kennung `SPEC`, Hersteller-ID 16506.

### Bretter

`tools/level.c` denkt sich Bretter aus und löst sie mit derselben Physik wie das
Spiel. Nur gelöste kommen hinein; die Lösung ist im Spiel der Tipp. Nach einer
Änderung an `srphysik.goh`:

```
tools/loese_neu.sh        Bretter neu lösen
tools/pruefe_level.sh     alle Lösungen nachspielen
```

## Bauen

```
copy Specht %LOCAL_ROOT%\Appl\Specht
cd %LOCAL_ROOT%\Appl\Specht
mkmf
pmake depend
pmake spechtec.geo
pmake specht.geo
```

## Geprüft

In FreeGEOS (CI-latest, Dezember 2026) unter DOSBox 0.74 mit 60 000 Zyklen:
1024 x 768 mit 64K Farben, 1280 x 1024 mit 256 Farben und VGA 640 x 480 mit 16
Farben. Auf dem Fehlerprüf-Kernel: Maus, Tastatur, Bohren, Tipp, Zurücknehmen,
Beenden und über 500 zufällige Eingaben. Alle 48 Lösungen, nachgespielt mit gcc
und mit dem 16-Bit-Übersetzer, ergeben dieselbe Prüfsumme. Die Klänge kommen aus
dem Soundtreiber, sind aber noch nicht angehört.

2026 © Johannes Möller, Syhra – Apache-Lizenz 2.0
