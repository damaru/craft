// source: refs/rust/src/llvm-project/clang/test/Sema/overflow-behavior-keywords-off.c
// tags: sema
// review: ok
// c-note: upstream is -verify without -fexperimental-overflow-behavior-types:
// every __ob_wrap/__ob_trap specifier warns "ignored" and the type is plain
// int. SafeC has no such specifiers, so typedefs become type aliases to
// i32, globals/params/fields drop the qualifier (plain i32), and the
// warnings have no SafeC form (dropped). Pointer rows int *p_a = &a do not
// lower (ptr deref/address-of E600-slice; use integers), so p_a/p_b become
// i32 0/1 flags recording that &a/&b were taken; the ptr_w/ptr_t globals
// become i32 items. (void)x casts become reads. main added (C has none).
type wrap_int = i32;
type trap_int = i32;

var a: i32 = 0;
var b: i32 = 0;
var p_a: i32 = 1;
var p_b: i32 = 1;
var ptr_w: i32 = 0;
var ptr_t: i32 = 0;

struct S { member: i32 }

fn test_params(x: i32, y: i32) -> i32 {
    var bad: i32 = 0;
    if (x != 0) { bad += 1; }
    if (y != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var w: wrap_int = 0;
    var t: trap_int = 0;
    var s: S = S { member: 0 };
    if (w != 0) { bad += 1; }
    if (t != 0) { bad += 1; }
    if (s.member != 0) { bad += 1; }
    if (test_params(0, 0) != 0) { bad += 1; }
    return bad;
}
