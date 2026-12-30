##############################################################################
#
#  PROJEKT:   Schraubenspecht 1.0.3 fuer FreeGEOS
#  DATEI:     specht.gp  -  Geode-Parameter fuer den GLUE-Linker
#
##############################################################################

name     specht.app
longname "Schraubenspecht"

# Kennung SPEC mit eigener Hersteller-ID 16506 (Programm und Icon)
tokenchars "SPEC"
tokenid    16506

type   appl, process, single
class  SRProcessClass
appobj SRApp

heapspace 9000
stack     4000

library geos
library ui
library ansic
library sound

resource AppResource  ui-object
resource Interface    ui-object
# Das Spielfeld laeuft im UI-Thread; der Prozess-Thread spielt die Klaenge.
resource Content      ui-object
resource ICONRESOURCE ui-object
resource StringsUI    lmem read-only shared
# Die Bretter, erzeugt von tools/level.c
resource LevelsA      lmem read-only shared
resource LevelsB      lmem read-only shared
resource LevelsC      lmem read-only shared
# Bilder, erzeugt von tools/make_sprites.py (Namen siehe srsprite.goh).
# Die Zeilen zwischen den Marken schreibt das Werkzeug selbst.
# >>> Bilder
resource Spr000       lmem read-only shared
resource Spr001       lmem read-only shared
resource Spr002       lmem read-only shared
resource Spr003       lmem read-only shared
resource Spr004       lmem read-only shared
resource Spr005       lmem read-only shared
resource Spr006       lmem read-only shared
resource Spr100       lmem read-only shared
resource Spr101       lmem read-only shared
resource Spr102       lmem read-only shared
resource Spr103       lmem read-only shared
resource Spr104       lmem read-only shared
resource Spr105       lmem read-only shared
resource Spr106       lmem read-only shared
resource Spr107       lmem read-only shared
resource Spr108       lmem read-only shared
resource Spr109       lmem read-only shared
resource Spr200       lmem read-only shared
resource Spr201       lmem read-only shared
resource Spr202       lmem read-only shared
resource Spr203       lmem read-only shared
resource Spr204       lmem read-only shared
resource Spr205       lmem read-only shared
resource Spr206       lmem read-only shared
resource Spr207       lmem read-only shared
resource Spr208       lmem read-only shared
resource Spr209       lmem read-only shared
resource Spr210       lmem read-only shared
resource Spr211       lmem read-only shared
resource Spr212       lmem read-only shared
resource Spr213       lmem read-only shared
resource Spr214       lmem read-only shared
resource Spr300       lmem read-only shared
resource Spr301       lmem read-only shared
resource Spr302       lmem read-only shared
resource Spr303       lmem read-only shared
resource Spr304       lmem read-only shared
resource Spr305       lmem read-only shared
resource Spr306       lmem read-only shared
resource Spr307       lmem read-only shared
resource Spr308       lmem read-only shared
resource Spr309       lmem read-only shared
resource Spr310       lmem read-only shared
resource Spr311       lmem read-only shared
resource Spr312       lmem read-only shared
resource Spr313       lmem read-only shared
resource Spr314       lmem read-only shared
resource Spr315       lmem read-only shared
resource Spr316       lmem read-only shared
resource Spr317       lmem read-only shared
resource Spr318       lmem read-only shared
resource Spr319       lmem read-only shared
resource SprTexWood   lmem read-only shared
resource SprTexGrass  lmem read-only shared
# <<< Bilder
resource PhysCode     code read-only shared
resource DrawCode     code read-only shared
resource HudCode      code read-only shared
resource MoveCode     code read-only shared
resource LogicCode    code read-only shared

export SRContentClass
export SRFieldClass
