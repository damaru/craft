// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57130.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped. The static
// c-note: counter in foo becomes file-scope gcnt. __builtin_memcmp
// c-note: over the struct bytes becomes a fieldwise comparison, and
// c-note: s[cnt++] is sequenced read-then-increment. Global s reads
// c-note: are inside unsafe.
struct S_s { a: i32, b: i32, c: i32, d: i32 }
var gs: [2]S_s = [S_s { a: 6, b: 8, c: -8, d: -5 }, S_s { a: 0, b: 2, c: -1, d: 2 }];
var gcnt: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(r: S_s) -> void {
    var idx: i32 = 0;
    var ev: S_s = S_s { a: 0, b: 0, c: 0, d: 0 };
    unsafe {
        idx = gcnt;
        gcnt = gcnt + 1;
        ev = gs[idx as usize];
    }
    if (r.a != ev.a || r.b != ev.b || r.c != ev.c || r.d != ev.d) {
        abort();
    }
}
fn main() -> i32 {
    var r: S_s = S_s { a: 6, b: 8, c: -8, d: -5 };
    foo(r);
    r = S_s { a: 0, b: 2, c: -1, d: 2 };
    foo(r);
    return 0;
}
