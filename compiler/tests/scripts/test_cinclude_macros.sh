#!/bin/sh
# cinclude-macros: object-like C macros translated by the form of their full
# expansion (Q67), over macros.h.
#
# The golden selects the macros named in the fixture, so it shows both the
# reader's macro record and the translator's verdict:
#   CINC_INT, CINC_NEG, CINC_HEX, CINC_SUM, CINC_CAST   integer constant
#       expressions, with the C type of the expression (c_int, c_ulong,
#       c_uint) as the Craft constant's type;
#   CINC_CHAR       a character constant becomes an integer constant;
#   CINC_ENUM       an enumeration constant becomes an integer constant;
#   CINC_MACRO_OF_MACRO   a macro whose expansion uses another macro;
#   CINC_STRING, CINC_JOINED   string literals become str(static) constants
#       holding the bytes without the terminating NUL (adjacent literals are
#       concatenated first);
#   CINC_FLOAT, CINC_FLOAT32, CINC_FLOAT_EXPR   floating constants become
#       f64/f32 constants;
#   CINC_FUNC       a function-like macro is not translated;
#   CINC_RUNTIME    a run-time expression is not translated;
#   CINC_EMPTY, CINC_LONG_DOUBLE   an empty macro and a long double constant
#       are not translated.
# Every refusal is in the `untranslated` records with its header and reason.
#
# The records are selected by name and normalised (path and time stripped,
# sorted), so the golden is independent of the C compiler's -dM order.
set -eu
. "$(dirname "$0")/lib.sh"

sc_need_cinctool
INC=$SC_ROOT/tests/cinclude/inc
HERE=$(cd "$(dirname "$0")" && pwd)
GOLDEN=$HERE/cinclude/macros.txt
TMP=$(sc_scratch cinclude-macros)
sc_trap_rm "$TMP"

sc_cinc_case '=== macros.h' "$INC" "$INC/macros.h" \
    --names=CINC_INT,CINC_NEG,CINC_HEX,CINC_SUM,CINC_CAST,CINC_CHAR,CINC_ENUM,CINC_MACRO_OF_MACRO,CINC_STRING,CINC_JOINED,CINC_FLOAT,CINC_FLOAT32,CINC_FLOAT_EXPR,CINC_FUNC,CINC_RUNTIME,CINC_EMPTY,CINC_LONG_DOUBLE \
    >"$TMP/got"

sc_cinc_golden "$TMP/got" "$GOLDEN" cinclude-macros
