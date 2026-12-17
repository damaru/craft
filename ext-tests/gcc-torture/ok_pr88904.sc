// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr88904.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: noipa dropped; the empty asm constraints in bar are
// c-note: dropped; the 1-bit fields M2/M3 (and the zero-width field)
// c-note: become plain c_uint fields since only their values 0 and 1
// c-note: are tested; volatile on v is dropped and its read is in
// c-note: unsafe; the my_assert macro becomes direct tests calling
// c-note: bar with local c_char arrays for #e and __FILE__.
extern "C" {
    fn abort() -> void;
}
struct S { M1: c_uint, M2: c_uint, M3: c_uint }
var v: i32 = 0;
fn bar(x: ptr const c_char, y: ptr const c_char, z: i32) -> void {
    var vv: i32 = 0;
    unsafe {
        vv = v;
    }
    if (vv == 0) {
        abort();
    }
}
fn foo() -> S {
    return S { M1: 0 as c_uint, M2: 0 as c_uint, M3: 1 as c_uint };
}
fn main() -> i32 {
    var ret: S = foo();
    var e1: [12]c_char = ['r' as c_char, 'e' as c_char, 't' as c_char, '.' as c_char, 'M' as c_char, '2' as c_char, ' ' as c_char, '=' as c_char, '=' as c_char, ' ' as c_char, '0' as c_char, 0];
    var e2: [12]c_char = ['r' as c_char, 'e' as c_char, 't' as c_char, '.' as c_char, 'M' as c_char, '3' as c_char, ' ' as c_char, '=' as c_char, '=' as c_char, ' ' as c_char, '1' as c_char, 0];
    var filearr: [10]c_char = ['p' as c_char, 'r' as c_char, '8' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, '4' as c_char, '.' as c_char, 'c' as c_char, 0];
    if (ret.M2 == (0 as c_uint)) {
    } else {
        bar((&e1[0]) as ptr const c_char, (&filearr[0]) as ptr const c_char, 34);
    }
    if (ret.M3 == (1 as c_uint)) {
    } else {
        bar((&e2[0]) as ptr const c_char, (&filearr[0]) as ptr const c_char, 35);
    }
    return 0;
}
