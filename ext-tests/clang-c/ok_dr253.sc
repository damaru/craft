// source: refs/rust/src/llvm-project/clang/test/C/drs/dr253.c
// tags: dr c89 c99 c11 c17 c2x
// review: fixed the c-note claimed c_char fields need an undefined emitter helper; that gap is closed
// c-note: upstream is -ast-dump FileCheck-only: in
// struct fred y[] = { { { "abc" }, 1 }, [0] = { .s[0] = 'q' } } the
// designated [0] override reinitializes y[0] as if by { 'q' }, so
// s[0]=='q' and the rest zero-fills (s[1..]=='\0', n==0). SafeC:
// the char[6] member becomes flattened i32 fields s0..s5 (observed:
// an array-typed struct field is E600-slice; c_char fields
// would only add casts, so the fields are
// i32 and 'q' is 'q' as i32), the initializer is applied then
// overridden by the [0] assignment in sequence (the "abc"/1 side of
// the first initializer is dropped, matching the override), and the
// result is checked field by field. main added (C has none).
struct fred { s0: i32, s1: i32, s2: i32, s3: i32, s4: i32, s5: i32, n: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    var y: fred = fred { s0: 0, s1: 0, s2: 0, s3: 0, s4: 0, s5: 0, n: 0 };
    y.s0 = 'a' as i32;
    y.s1 = 'b' as i32;
    y.s2 = 'c' as i32;
    y.n = 1;
    y.s0 = 'q' as i32;
    y.s1 = 0;
    y.s2 = 0;
    y.s3 = 0;
    y.s4 = 0;
    y.s5 = 0;
    y.n = 0;
    if (y.s0 != 113) { bad += 1; }
    if (y.s1 != 0) { bad += 1; }
    if (y.s2 != 0) { bad += 1; }
    if (y.s3 != 0) { bad += 1; }
    if (y.s4 != 0) { bad += 1; }
    if (y.s5 != 0) { bad += 1; }
    if (y.n != 0) { bad += 1; }
    return bad;
}
