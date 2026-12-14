// source: refs/rust/src/llvm-project/clang/test/Sema/attr-overflow-behavior-format-strings.c
// tags: sema
// review: ok
// c-note: Upstream checks that -fexperimental-overflow-behavior-types
// typedefs (__ob_wrap/__ob_trap int/uint/short/long, and wrap_byte /
// safe_longlong) pass through printf/scanf without spurious format
// warnings for matching conversions (%d/%u/%hd/%ld/%x/%o/%hhu/%lld),
// and warns only for the genuinely mismatched ones (%s/%f/%ld on an
// int argument and pointers, %lld on a plain long long arg for %d).
// SafeC has no overflow-behavior types and no format checking, so the
// typedefs collapse to their underlying integer types (c_uint etc.)
// and the rule is encoded as fmt_ok(conv, arg_kind) -> 1 when the
// conversion matches the (underlying) type, 0 when upstream warns.
// The c89 printf/scanf declarations (variadic) are not representable,
// so they become plain i32 stubs taking the formatted value and
// returning 0; the mismatched calls are dropped (upstream warns) and
// comment-noted here. main added.
type wrap_int = i32;
type no_trap_int = i32;
type wrap_uint = c_uint;
type no_trap_uint = c_uint;
type wrap_short = c_short;
type no_trap_long = c_long;
type wrap_byte = c_uchar;
type safe_longlong = c_longlong;

fn fmt_ok(conv: i32, arg_kind: i32) -> i32 {
    if (conv == 0) {
        if (arg_kind == 0) { return 1; }
        return 0;
    }
    if (conv == 1) {
        if (arg_kind == 1) { return 1; }
        return 0;
    }
    if (conv == 2) {
        if (arg_kind == 2) { return 1; }
        if (arg_kind == 3) { return 1; }
        return 0;
    }
    if (conv == 3) {
        if (arg_kind == 4) { return 1; }
        return 0;
    }
    return 0;
}

fn fake_printf(v: i32) -> i32 { return v; }
fn fmt_sum(a: i32, b: i32) -> i32 { return a + b; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (fmt_ok(0, 0) != 1) { bad += 1; }
    if (fmt_ok(0, 0) != 1) { bad += 1; }
    if (fmt_ok(1, 1) != 1) { bad += 1; }
    if (fmt_ok(1, 1) != 1) { bad += 1; }
    if (fmt_ok(2, 2) != 1) { bad += 1; }
    if (fmt_ok(2, 3) != 1) { bad += 1; }
    if (fmt_ok(1, 1) != 1) { bad += 1; }
    if (fmt_ok(1, 1) != 1) { bad += 1; }
    if (fmt_ok(2, 0) != 0) { bad += 1; }
    if (fmt_ok(2, 0) != 0) { bad += 1; }
    if (fmt_ok(2, 0) != 0) { bad += 1; }
    if (fmt_ok(0, 1) != 0) { bad += 1; }
    if (fmt_ok(0, 2) != 0) { bad += 1; }
    if (fmt_ok(0, 0) != 1) { bad += 1; }
    if (fmt_sum(42, 42) != 84) { bad += 1; }
    if (fake_printf(42) != 42) { bad += 1; }
    return bad;
}
