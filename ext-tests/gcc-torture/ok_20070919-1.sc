// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070919-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the local struct S and the VLA struct S { char w[y] } both
// c-note: resolve to the concrete file-scope S8 with w[8] (foo is only
// c-note: called with y = 8); the GNU statement expression that copies
// c-note: p[2] into p[3] and yields it is sequenced into statements;
// c-note: __attribute__((noinline)) is dropped; string literals passed
// c-note: to memcmp become c_char arrays; memcmp is declared in an
// c-note: extern "C" block (not in c99.sc).
struct S8 {
    w: [8]c_char,
}
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn bar(x: ptr void, y: ptr void) -> void {
    var lz: [8]c_char = ['z' as c_char, 'y' as c_char, 'x' as c_char, 'w' as c_char, 'v' as c_char, 'u' as c_char, 't' as c_char, 0 as c_char];
    var la: [8]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 0 as c_char];
    var lA: [8]c_char = ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 0 as c_char];
    unsafe {
        var p: ptr S8 = x as ptr S8;
        var q: ptr S8 = y as ptr S8;
        if (memcmp((&((*p).w[0])) as ptr const void, (&lz[0]) as ptr const void, 8 as usize) != 0) {
            abort();
        }
        if (memcmp((&(q[0].w[0])) as ptr const void, (&la[0]) as ptr const void, 8 as usize) != 0) {
            abort();
        }
        if (memcmp((&(q[1].w[0])) as ptr const void, (&lA[0]) as ptr const void, 8 as usize) != 0) {
            abort();
        }
        if (memcmp((&(q[2].w[0])) as ptr const void, (&lz[0]) as ptr const void, 8 as usize) != 0) {
            abort();
        }
        if (memcmp((&(q[3].w[0])) as ptr const void, (&lz[0]) as ptr const void, 8 as usize) != 0) {
            abort();
        }
    }
}
fn foo(x: ptr void, y: i32) -> void {
    var a: S8 = S8 { w: [0 as c_char, ..] };
    unsafe {
        var p: ptr S8 = x as ptr S8;
        var tmp: S8 = p[2];
        p[3] = tmp;
        a = tmp;
    }
    bar((&a) as ptr void, x);
}
fn main() -> i32 {
    var p: [4]S8 = [
        S8 { w: ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 0 as c_char] },
        S8 { w: ['A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 'G' as c_char, 0 as c_char] },
        S8 { w: ['z' as c_char, 'y' as c_char, 'x' as c_char, 'w' as c_char, 'v' as c_char, 'u' as c_char, 't' as c_char, 0 as c_char] },
        S8 { w: ['Z' as c_char, 'Y' as c_char, 'X' as c_char, 'W' as c_char, 'V' as c_char, 'U' as c_char, 'T' as c_char, 0 as c_char] },
    ];
    foo((&p[0]) as ptr void, 8);
    return 0;
}
