# Schraubenspecht für FreeGEOS

**Version 1.0.3 (30. Dezember 2026):** Ursache der Schraffur im Info-Fenster behoben: Der GString des Info-Logos fehlte die Endemarke `GSEndString()`. Nur diese eine Zeile im Logo plus Versionsnummer geändert, sonst unverändert; die KI-Zeile „Programmiert mit Hilfe von KI (Muse, ChatGPT und Claude)“ steht unverändert im Info-Fenster. Von Johannes bestätigt und hochgeladen.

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
`fertig/SPECHTH.000` (»Schraubenspecht Hilfe«) in den Ordner `USERDATA\HELP` kopieren;
F1 oder das Fragezeichen in der Titelleiste öffnet die Hilfe. Nur eine
Sprachfassung mit demselben Langnamen darf dort liegen.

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
| F1, Fragezeichen | Hilfe öffnen |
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
und mit dem 16-Bit-Übersetzer, ergeben dieselbe Prüfsumme. Die Klänge sind
angehört und in Ordnung.

## Änderungen

- 1.0.1 (26. Dezember 2026): Echte GeoWrite-Hilfe `fertig/SPECHTH.000`
  (»Schraubenspecht Hilfe«, Berkeley-Systemschrift, aus `hilfe/HILFE-VORSCHLAG.TXT`
  erzeugt, gehört nach `USERDATA\HELP`). F1 löst die Hilfe nicht mehr selbst
  per `HelpSendHelpNotification()` aus – diese Routine alloziert zuerst ihren
  Block (bewegliche Ressourcen können dabei wandern) und kopiert die
  Text-Literale erst danach über die alten Zeiger, was bei GeoWeihnacht 1.3
  mit KR-09 abstürzte, sobald die Hilfedatei installiert war. F1 geht jetzt
  als `MSG_META_BRING_UP_HELP` ans Hauptfenster, und die Oberfläche öffnet
  die Hilfe über `ATTR_GEN_HELP_FILE` (Programmobjekt) und
  `ATTR_GEN_HELP_CONTEXT "TOC"` (Hauptfenster und Ansicht) – derselbe Weg
  wie der Fragezeichen-Knopf, kein Doppel-Öffnen. Nur lokal gebaut und in
  Basebox geprüft (`bilder/hilfe.png`, farbkorrigiert), noch nicht
  hochgeladen; Johannes' Retest steht aus.

## Version 1.0.2 (28. Dezember 2026)

Info-Fenster ergänzt: „Programmiert mit Hilfe von KI (Muse, ChatGPT und Claude)“. Übrige Info-Inhalte, Logo und ESC/OK unverändert; nur die Patch-Version ist erhöht. Noch nicht hochgeladen; Johannes’ Retest steht aus.

2026 © Johannes Möller, Syhra – Apache-Lizenz 2.0
