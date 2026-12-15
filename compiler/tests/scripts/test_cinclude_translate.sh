#!/bin/sh
# cinclude-translate: the translated view of a cinclude'd header (Q74).
#
# The golden compares the reader records and the translator's `xlate` view
# for two hand-written fixtures:
#   basic.h  a C typedef keeps its SafeC name (my_int = c_int), a typedef of
#            a typedef, an array typedef, `const char *`, an untranslated
#            function pointer typedef, and function prototypes;
#   tags.h   struct/union/enum tags become struct_X / union_X / enum_X, a
#            complete aggregate whose members all map is a transparent
#            foreign aggregate with its fields, an enum maps to its
#            compatible integer type with const enumerators, and the
#            incomplete tag is an opaque foreign type.
#
# The records are selected by name and normalised (fixture paths and the
# time column are stripped, records sorted) so the golden is about the
# translation, not about the C compiler's -dM order.
set -eu
. "$(dirname "$0")/lib.sh"

sc_need_cinctool
INC=$SC_ROOT/tests/cinclude/inc
HERE=$(cd "$(dirname "$0")" && pwd)
GOLDEN=$HERE/cinclude/translate.txt
TMP=$(sc_scratch cinclude-translate)
sc_trap_rm "$TMP"

{
    sc_cinc_case '=== basic.h' "$INC" "$INC/basic.h" --no-macros \
        --names=my_int,my_ulong,my_int_alias,int4,cstr_t,binop_fn,Pair,add,scale,greet,count
    sc_cinc_case '=== tags.h' "$INC" "$INC/tags.h" --no-macros \
        --names=Point,struct_Point,PointPtr,Value,union_Value,Nested,struct_Nested,COLOR_GREEN,Color,enum_Color,Rect,struct_Rect,Fwd,struct_Fwd,UsesFwd,struct_UsesFwd
} >"$TMP/got"

sc_cinc_golden "$TMP/got" "$GOLDEN" cinclude-translate
