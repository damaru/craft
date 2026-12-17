// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr126501.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attributes are dropped and __builtin_abort becomes
// c-note: abort. The 2-bit bit-fields (all values here are in 0..3 or a
// c-note: sum of two such) become plain i32 fields with & 3 truncation on
// c-note: every store, replicating the C bit-field store truncation; no
// c-note: layout or sizeof is observed. __builtin_memset(&s, 0, sizeof s)
// c-note: becomes a zero struct assignment. Pointer field accesses go
// c-note: through copied pointer parameters inside unsafe.
struct F { f0: i32, f1: i32, f2: i32 }
struct G { g: i32 }
struct S { f: F, g: [6]G }
extern "C" {
    fn abort() -> void;
}
fn trunc2(v: i32) -> i32 {
    return v & 3;
}
fn f(p: ptr S, x: i32) -> i32 {
    var pp: ptr S = p;
    unsafe {
        var f1v: i32 = (*pp).f.f1;
        var a1: i32 = 0;
        if (1 >= f1v) { a1 = 1; }
        (*pp).g[1].g = trunc2(a1);
        var b1: i32 = 0;
        if (x != 0) { b1 = (*pp).f.f0; } else { b1 = (*pp).f.f2; }
        (*pp).g[2].g = trunc2(b1);
        (*pp).g[0].g = trunc2((*pp).g[1].g + (*pp).g[2].g);
        return (*pp).g[0].g;
    }
}
fn ref(p: ptr S, x: i32) -> i32 {
    var pp: ptr S = p;
    var f0v: i32 = 0;
    var f1v: i32 = 0;
    var f2v: i32 = 0;
    unsafe {
        f0v = (*pp).f.f0;
        f1v = (*pp).f.f1;
        f2v = (*pp).f.f2;
    }
    var av: i32 = 0;
    if (1 >= f1v) { av = 1; }
    var bv: i32 = 0;
    if (x != 0) { bv = f0v; } else { bv = f2v; }
    unsafe {
        (*pp).g[1].g = trunc2(av);
        (*pp).g[2].g = trunc2(bv);
        (*pp).g[0].g = trunc2((*pp).g[1].g + (*pp).g[2].g);
        return (*pp).g[0].g;
    }
}
fn opaque(v: i32) -> i32 {
    return v;
}
fn main() -> i32 {
    var s: S = S { f: F { f0: 0, f1: 0, f2: 0 }, g: [G { g: 0 }, ..] };
    for (var i: i32 = 0; i < 4; i += 1) {
        for (var j: i32 = 0; j < 4; j += 1) {
            for (var k: i32 = 0; k < 4; k += 1) {
                for (var xi: i32 = 0; xi < 2; xi += 1) {
                    var x: i32 = opaque(xi);
                    s = S { f: F { f0: 0, f1: 0, f2: 0 }, g: [G { g: 0 }, ..] };
                    s.f.f0 = i;
                    s.f.f1 = j;
                    s.f.f2 = k;
                    var got: i32 = f((&s) as ptr S, x);
                    s = S { f: F { f0: 0, f1: 0, f2: 0 }, g: [G { g: 0 }, ..] };
                    s.f.f0 = i;
                    s.f.f1 = j;
                    s.f.f2 = k;
                    var want: i32 = ref((&s) as ptr S, x);
                    if (got != want) { abort(); }
                }
            }
        }
    }
    return 0;
}
