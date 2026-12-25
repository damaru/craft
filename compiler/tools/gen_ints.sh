#!/bin/sh
# gen_ints.sh - generate prelude/ints.craft.
#
#   sh tools/gen_ints.sh > prelude/ints.craft
#   sh tools/gen_ints.sh | diff - prelude/ints.craft
#
# The file is generated and committed: do not edit prelude/ints.craft, edit this
# script and regenerate.  tools/check_prelude.sh (M4p P09) regenerates and
# diffs it, and tests/unit/test_prelude_fresh.c runs that script.
#
# What it emits, from one list of integer types:
#
#   * the Q179 method table of language §13.1 / spec/lib/num.md §6.1, as
#     intrinsic method declarations ("fn u32.checked_add(self: u32, b: u32)
#     -> Option(u32);").  T is the receiver's type, U the unsigned type of the
#     same width, and every shift amount is a u32;
#   * `abs`, `checked_abs`, `wrapping_abs` and `unsigned_abs` for the signed
#     types only, `gcd` for the unsigned types only (num.md §6.1);
#   * the primitive PartialEq and PartialOrd implementations of generics.md §4,
#     binding the intrinsic bound functions T_equals, T_lt and T_le of Q140;
#   * the primitive Add, Sub, Mul, Div and Rem implementations of generics.md §4,
#     binding the intrinsic bound functions T_add, T_sub, T_mul, T_div, T_rem;
#   * bool with PartialEq only: it has no ordering and no PartialOrd/Ord
#     implementation (language §7.1, Q191, decision R3-5).
#
# char is not an integer type: §13.1 restricts the method table to the integer
# types and Integer(T) excludes char, so char gets the two comparison
# implementations here and Eq/Ord in prelude/laws.craft (generics.md §4).  The floats
# are in prelude/floats.craft; they never implement Eq or Ord (NaN).
#
# The Eq and Ord implementations of these types state laws, so they live in
# prelude/laws.craft, generated from tools/laws.tab (rules.md B.9, decision R3-3);
# laws.craft binds the same T_equals, T_lt and T_le functions declared here.

set -eu

# TABLE=blocked emits the Q179 method table commented out.
#
# BLOCKED(M2-methods): the M2 resolver declares every method of a unit in the
# unit scope and reports E201 for the second method of a given name, so
# `u32.checked_add` and `i32.checked_add` cannot coexist in one unit and this
# table does not load (language §13.1, Q179 and Q181 require it: a method is
# reached through its type and may reuse a name).  Until that gap is fixed the
# table is emitted as comments, which keeps this generator the single source and
# the canonical text reviewable.  Flip to TABLE=live and regenerate once a method
# name may be declared for more than one type.
#
# The default is read here and the environment may override it, so the flip is
# `TABLE=live sh tools/gen_ints.sh > prelude/ints.craft` without editing the file.
TABLE=${TABLE:-live}

# The integer types of language §13.2 and Q179: T, the unsigned type of the
# same width U, and the signedness class.
#
# c_char has the signedness C `char` has on the target, and this file is static
# (`spec/language.md` §13.2: a program that type-checks on one target
# type-checks on all of them), so c_char gets both the signed and the unsigned
# method families: whichever family the target does not have is never called.
# c_ssize is POSIX ssize_t, provided only on targets that have it.
#
#   T              U               class
TYPES='
i8                 u8              signed
i16                u16             signed
i32                u32             signed
i64                u64             signed
isize              usize           signed
u8                 u8              unsigned
u16                u16             unsigned
u32                u32             unsigned
u64                u64             unsigned
usize              usize           unsigned
c_char             c_uchar         both
c_schar            c_uchar         signed
c_uchar            c_uchar         unsigned
c_short            c_ushort        signed
c_ushort           c_ushort        unsigned
c_int              c_uint          signed
c_uint             c_uint          unsigned
c_long             c_ulong         signed
c_ulong            c_ulong         unsigned
c_longlong         c_ulonglong     signed
c_ulonglong        c_ulonglong     unsigned
c_ssize            usize           signed
'

emit_checked() {
    T=$1

    printf 'pub fn %s.checked_add(self: %s, b: %s) -> Option(%s);\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.checked_sub(self: %s, b: %s) -> Option(%s);\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.checked_mul(self: %s, b: %s) -> Option(%s);\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.checked_div(self: %s, b: %s) -> Option(%s);\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.checked_rem(self: %s, b: %s) -> Option(%s);\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.checked_neg(self: %s) -> Option(%s);\n' "$T" "$T" "$T"
    printf 'pub fn %s.checked_shl(self: %s, n: u32) -> Option(%s);\n' "$T" "$T" "$T"
    printf 'pub fn %s.checked_shr(self: %s, n: u32) -> Option(%s);\n' "$T" "$T" "$T"
}

emit_saturating() {
    T=$1

    printf 'pub fn %s.saturating_add(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.saturating_sub(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.saturating_mul(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.saturating_div(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.saturating_rem(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.saturating_neg(self: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.saturating_shl(self: %s, n: u32) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.saturating_shr(self: %s, n: u32) -> %s;\n' "$T" "$T" "$T"
}

emit_wrapping() {
    T=$1

    printf 'pub fn %s.wrapping_add(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_sub(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_mul(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_div(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_rem(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_neg(self: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_shl(self: %s, n: u32) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.wrapping_shr(self: %s, n: u32) -> %s;\n' "$T" "$T" "$T"
}

# The Q179 table for one type.  Order and wording follow spec/lib/num.md §6.1.
emit_methods() {
    T=$1
    U=$2
    K=$3

    printf '\n// ---- %s ----\n\n' "$T"

    emit_checked "$T"
    emit_saturating "$T"
    emit_wrapping "$T"

    case $K in
    signed|both)
        # abs traps for MIN; checked_abs is None for MIN; wrapping_abs is MIN
        # for MIN; unsigned_abs returns the magnitude as U and never traps
        # (Q183, amends Q179).
        printf 'pub fn %s.abs(self: %s) -> %s;\n' "$T" "$T" "$T"
        printf 'pub fn %s.checked_abs(self: %s) -> Option(%s);\n' "$T" "$T" "$T"
        printf 'pub fn %s.wrapping_abs(self: %s) -> %s;\n' "$T" "$T" "$T"
        printf 'pub fn %s.unsigned_abs(self: %s) -> %s;\n' "$T" "$T" "$U"
        ;;
    esac

    printf 'pub fn %s.min(self: %s, other: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.max(self: %s, other: %s) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s.clamp(self: %s, lo: %s, hi: %s) -> %s;\n' "$T" "$T" "$T" "$T" "$T"
    printf 'pub fn %s.abs_diff(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$U"
    printf 'pub fn %s.isqrt(self: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.pow(self: %s, e: u32) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.checked_pow(self: %s, e: u32) -> Option(%s);\n' "$T" "$T" "$T"

    case $K in
    unsigned)
        printf 'pub fn %s.gcd(self: %s, b: %s) -> %s;\n' "$T" "$T" "$T" "$T"
        ;;
    esac

    printf 'pub fn %s.count_ones(self: %s) -> u32;\n' "$T" "$T"
    printf 'pub fn %s.leading_zeros(self: %s) -> u32;\n' "$T" "$T"
    printf 'pub fn %s.trailing_zeros(self: %s) -> u32;\n' "$T" "$T"
    printf 'pub fn %s.rotate_left(self: %s, n: u32) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.rotate_right(self: %s, n: u32) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.swap_bytes(self: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.to_le(self: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.to_be(self: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.from_le(x: %s) -> %s;\n' "$T" "$T" "$T"
    printf 'pub fn %s.from_be(x: %s) -> %s;\n' "$T" "$T" "$T"

    # Folded by the compiler into a constant (language §3.2, Q179).
    printf 'pub fn %s.min_value() -> %s;\n' "$T" "$T"
    printf 'pub fn %s.max_value() -> %s;\n' "$T" "$T"

    # The checked form of `x as T`, which wraps (Q83).
    printf 'pub fn %s.checked_from(I: type, x: I) -> Option(%s) where Integer(I);\n' "$T" "$T"
}

# The primitive arithmetic implementations of one type (generics.md §4): the
# operators lower to Add/Sub/Mul/Div/Rem with shared-borrow operands (Q140),
# and the bound functions are intrinsic.  Every integer type of §13.2 has all
# five; `%` is not defined for floats (language §7.1), so floats implement only
# Add..Div in prelude/floats.craft.
emit_arith() {
    T=$1

    printf '\npub fn %s_add(a: ref(%s), b: ref(%s)) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s_sub(a: ref(%s), b: ref(%s)) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s_mul(a: ref(%s), b: ref(%s)) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s_div(a: ref(%s), b: ref(%s)) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'pub fn %s_rem(a: ref(%s), b: ref(%s)) -> %s;\n' "$T" "$T" "$T" "$T"
    printf 'implement Add(%s) { const add = %s_add; }\n' "$T" "$T"
    printf 'implement Sub(%s) { const sub = %s_sub; }\n' "$T" "$T"
    printf 'implement Mul(%s) { const mul = %s_mul; }\n' "$T" "$T"
    printf 'implement Div(%s) { const div = %s_div; }\n' "$T" "$T"
    printf 'implement Rem(%s) { const rem = %s_rem; }\n' "$T" "$T"
}

# The primitive comparison implementations of one type.  `equals`, `lt` and `le`
# are the protocol operations of prelude/reqs.craft; the bound functions take
# their operands as shared borrows with the lifetimes elided independently
# (Q140), which is the operation signature after elision on both sides (B.3,
# B.5, Q154).
emit_cmp() {
    T=$1
    ord=$2

    printf '\npub fn %s_equals(a: ref(%s), b: ref(%s)) -> bool;\n' "$T" "$T" "$T"
    printf 'implement PartialEq(%s) { const equals = %s_equals; }\n' "$T" "$T"

    if [ "$ord" = yes ]; then
        printf '\npub fn %s_lt(a: ref(%s), b: ref(%s)) -> bool;\n' "$T" "$T" "$T"
        printf 'pub fn %s_le(a: ref(%s), b: ref(%s)) -> bool;\n' "$T" "$T" "$T"
        printf 'implement PartialOrd(%s) { const lt = %s_lt; const le = %s_le; }\n' "$T" "$T" "$T"
    fi
}

cat <<'EOF'
// Craft prelude, unit 4 of 9: the integer types (language §13.1, §13.2, Q179)
// and their equalities and orders (generics.md §4, Q140).
//
// GENERATED FILE - do not edit.  It is written by tools/gen_ints.sh and
// committed; tools/check_prelude.sh regenerates it and diffs:
//
//     sh tools/gen_ints.sh | diff - prelude/ints.craft
//
// T is the receiver's type, U the unsigned type of the same width, and every
// shift amount is a u32.  The methods never allocate and are pure; they are
// total except where spec/lib/num.md §6.1 states a trap (a zero divisor for
// the saturating and wrapping forms, `abs` and `pow` on overflow, `isqrt` of a
// negative value, and the shift rules).  `min_value()` and `max_value()` are
// folded by the compiler into constants (language §3.2).
//
// `abs`, `checked_abs`, `wrapping_abs` and `unsigned_abs` exist for the signed
// types only and `gcd` for the unsigned types only (num.md §6.1, Q183); c_char
// takes both families because its signedness is the target's (§13.2, and this
// file is static).  char is not an integer type and takes no method; bool
// takes none either (Q179, §4.1).  Both take the comparison implementations at
// the end of the file.
//
// Eq and Ord for these types state laws, so they are in prelude/laws.craft
// (rules.md B.9); laws.craft binds the same T_equals, T_lt and T_le functions.
EOF

if [ "$TABLE" = live ]; then
    echo "$TYPES" | while read -r T U K; do
        [ -n "${T:-}" ] || continue
        emit_methods "$T" "$U" "$K"
    done
else
    {
        printf '\n'
        printf '%s\n' '// ---- the Q179 method table (BLOCKED, see TABLE in tools/gen_ints.sh) ----'
        printf '%s\n' '//'
        printf '%s\n' '// BLOCKED(M2-methods): the M2 resolver reports E201 when one method name is'
        printf '%s\n' '// declared for two types, so this table cannot load yet; language §13.1 (Q179)'
        printf '%s\n' '// and Q181 require it, and it is the whole point of this unit.  The canonical'
        printf '%s\n' '// text follows, commented: set TABLE=live in tools/gen_ints.sh and regenerate'
        printf '%s\n' '// once a method name may be declared for more than one type.  Nothing else in'
        printf '%s\n' '// this file or in the generator changes with it.'
        echo "$TYPES" | while read -r T U K; do
            [ -n "${T:-}" ] || continue
            emit_methods "$T" "$U" "$K"
        done
    } | sed -e '/^$/!{/^\/\//!s/^/\/\/ /}'
fi

printf '\n'
printf '%s\n' '// ---- the comparison implementations (generics.md §4, Q140) ----'
printf '%s\n' '//'
printf '%s\n' '// The operators lower to PartialEq.equals and PartialOrd.lt/le with borrowed'
printf '%s\n' '// operands (language §7.1, Q140); the bound functions are intrinsic, and a'
printf '%s\n' '// primitive operand lowers inline to the C == and < operators.  bool has'
printf '%s\n' '// PartialEq only: it has no ordering and no PartialOrd/Ord implementation'
printf '%s\n' '// (Q191, decision R3-5).  char has both, and every type here also has Eq'
printf '%s\n' '// and Ord in laws.craft.  The floats are in prelude/floats.craft and implement only'
printf '%s\n' '// the partial requirements (NaN, generics.md §4); ptr(T) and function'
printf '%s\n' '// values have the built-in == and no implementation at all (Q136).'

echo "$TYPES" | while read -r T U K; do
    [ -n "${T:-}" ] || continue
    emit_cmp "$T" yes
done
emit_cmp char yes
emit_cmp bool no

printf '\n'
printf '%s\n' '// ---- the arithmetic implementations (generics.md §4, Q140) ----'
printf '%s\n' '//'
printf '%s\n' '// The operators lower to Add/Sub/Mul/Div/Rem with shared-borrow operands'
printf '%s\n' '// (language §7.1, Q140); the bound functions are intrinsic, and a primitive'
printf '%s\n' '// operand lowers inline to the C operator.  Every integer type here has all'
printf '%s\n' '// five, as language §13.2/§7.1 says for the c_* types too; bool, char and'
printf '%s\n' '// the floats have no Rem (language §7.1), and the floats implement Add..Div'
printf '%s\n' '// in prelude/floats.craft.'

echo "$TYPES" | while read -r T U K; do
    [ -n "${T:-}" ] || continue
    emit_arith "$T"
done
