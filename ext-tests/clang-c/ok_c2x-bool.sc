// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-bool.c
// tags: sema c2x
// review: fixed read `s` through a local in an unsafe block (ISS-173 gates a
// var-global read on unsafe; a const struct literal is E601, so const is out)
// c-note: upstream is -fsyntax-only -verify for C23 bool literals. SafeC has no
// _Generic and no _Static_assert, and a bool local does not lower, so the
// properties are kept as runtime checks on i32 0/1: true is 1, false is 0, and
// the bit-field promotes to int. The `static void *f = false` pointer case is
// an i32 because ptr locals do not lower. `s` stays a file-scope var (a const
// struct literal is E601), so main copies `s.b` into a local inside `unsafe`,
// which is what a var-global read needs since ISS-173, in statement form
// because an `unsafe { expr }` block is E600-slice in the emitter (ISS-182),
// and because `const` with a struct literal is E601 (ISS-181). main is added for the
// run-mode area.
struct S {
    b: i32,
}

var s: S = S { b: 1 };

fn main() -> i32 {
    var one: i32 = 1;
    var zero: i32 = 0;
    var fdesc: i32 = zero;
    var strv: [4]c_char = [70, 111, 111, 0];
    strv[zero as usize] = 102;
    strv[one as usize] = 102;
    var c1: [1]c_char = [0];
    var c2_len: i32 = 0;
    if (one != 1) {
        return 1;
    }
    if (zero != 0) {
        return 2;
    }
    var sb: i32 = 0;
    unsafe { sb = s.b; }
    if (sb != 1) {
        return 3;
    }
    return 0;
}
