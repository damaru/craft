// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050826-1.c
// tags: portable c89 needs-libc
// c-note: sizeof(x->a4) becomes the literal 2041 (2048 - 7) and the
// c-note: string-literal sizes become sizeof of the named arrays;
// c-note: the byte literal in memcmp becomes a local c_char array.
// c-note: size_t is usize. All accesses to the global a (ga) and the
// c-note: casts to ptr void are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
struct A { a1: [1]c_char, a2: [5]c_char, a3: [1]c_char, a4: [2041]c_char }
var ga: A = A { a1: [0 as c_char], a2: [0 as c_char, ..], a3: [0 as c_char], a4: [0 as c_char, ..] };
fn bar(x: ptr A) -> void {
    var expb: [8]c_char = [1 as c_char, 'H' as c_char, 'E' as c_char, 'L' as c_char, 'L' as c_char, 'O' as c_char, 1 as c_char, 0 as c_char];
    var i: usize = 0;
    unsafe {
        if (memcmp(x as ptr const void, (&expb[0]) as ptr const void, sizeof([8]c_char)) != 0) {
            abort();
        }
        while (i < (2041 as usize)) {
            if ((*x).a4[i] != (0 as c_char)) {
                abort();
            }
            i += 1;
        }
    }
}
fn foo() -> i32 {
    var hello: [6]c_char = ['H' as c_char, 'E' as c_char, 'L' as c_char, 'L' as c_char, 'O' as c_char, 0 as c_char];
    var pa: ptr A = null;
    unsafe {
        memset((&ga) as ptr void, 0 as c_int, sizeof(A));
        ga.a1[0] = 1 as c_char;
        memcpy((&ga.a2[0]) as ptr void, (&hello[0]) as ptr const void, sizeof([6]c_char));
        ga.a3[0] = 1 as c_char;
        pa = (&ga) as ptr A;
    }
    bar(pa);
    return 0;
}
fn main() -> i32 {
    var _r: i32 = foo();
    return 0;
}
