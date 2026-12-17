// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071018-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_malloc becomes malloc from cinclude <stdlib.h>;
// c-note: __attribute__((noinline, noclone)) is dropped; struct foo is
// c-note: renamed FooS because SafeC shares one namespace and there is
// c-note: also a function foo; all pointer work is inside unsafe.
use libc = cinclude("stdlib.h");
struct FooS {
    rank: i32,
    name: ptr c_char,
}
struct Mem {
    x: [4]ptr FooS,
}
extern "C" {
    fn abort() -> void;
}
fn bar(var f: ptr ptr FooS) -> void {
    unsafe {
        *f = libc.malloc(sizeof(FooS)) as ptr FooS;
    }
}
fn foo(rank: i32) -> ptr FooS {
    var asv: ptr Mem = null;
    var upper: ptr ptr FooS = null;
    unsafe {
        asv = libc.malloc(sizeof(Mem)) as ptr Mem;
        upper = (&((*asv).x[(rank * 8 - 5) as usize])) as ptr ptr FooS;
        *upper = null;
    }
    bar(upper);
    unsafe {
        return *upper;
    }
}
fn main() -> i32 {
    if (foo(1) == null) {
        abort();
    }
    return 0;
}
