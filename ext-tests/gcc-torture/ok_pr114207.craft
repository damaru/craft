// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr114207.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct S becomes swap_s (tag/variable namespace); the compound
// c-note: literal becomes a local; field reads and the whole-struct store
// c-note: through the ptr parameter copy are in unsafe; noinline dropped.
extern "C" {
    fn abort() -> void;
}
struct swap_s { a: i32, b: i32 }
fn foo(sp: ptr swap_s) -> void {
    var bp: ptr swap_s = sp;
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = (*bp).b;
        bv = (*bp).a;
    }
    var ss: swap_s = swap_s { a: av, b: bv };
    unsafe {
        *bp = ss;
    }
}
fn main() -> i32 {
    var sv: swap_s = swap_s { a: 6, b: 12 };
    foo((&sv) as ptr swap_s);
    if (sv.a != 12 || sv.b != 6) {
        abort();
    }
    return 0;
}
