#!/bin/sh
# cinclude-opaque: what the translator refuses or makes opaque (Q74, Q202).
#
# golden over the reader records, the `xlate` view and the `untranslated`
# list of opaque.h:
#   struct Opaque   incomplete tag: an opaque foreign type; a pointer to it
#                   and prototypes using the pointer still translate;
#   struct Bits     bit-field aggregate: opaque;
#   struct Flex     flexible array member: opaque;
#   struct Wide     a member of unmapped type (long double): opaque, and
#                   the long double typedef is untranslated;
#   struct VecBox   a member of __attribute__((vector_size(16))) type is not
#                   translated at all: E402 and `code=402` (Q202), and the
#                   vector typedef v4sf is untranslated too.
# The stderr block of the golden carries the E402 diagnostic and the summary.
#
# The records are normalised (path and time stripped, sorted), so the golden
# is the set of verdicts and reasons, not the transcript order.
set -eu
. "$(dirname "$0")/lib.sh"

sc_need_cinctool
INC=$SC_ROOT/tests/cinclude/inc
HERE=$(cd "$(dirname "$0")" && pwd)
GOLDEN=$HERE/cinclude/opaque.txt
TMP=$(sc_scratch cinclude-opaque)
sc_trap_rm "$TMP"

sc_cinc_case '=== opaque.h' "$INC" "$INC/opaque.h" --no-macros \
    >"$TMP/got"

sc_cinc_golden "$TMP/got" "$GOLDEN" cinclude-opaque
