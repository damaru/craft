// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr126994.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline/noclone attributes are dropped and
// c-note: __builtin_abort becomes abort. The do-while becomes a
// c-note: while(true) loop with a trailing break test. File-scope var
// c-note: accesses a/b are inside unsafe; long c is c_long.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
fn foo() -> void {
    var c: c_long = 0;
    var d: i32 = 0;
    var av: i32 = 0;
    unsafe { av = a; }
    while (av < 2) {
        while (true) {
            d += 1;
            c = c ^ (3 as c_long);
            if (!(d < 2)) { break; }
        }
        unsafe { a += 1; }
        unsafe { av = a; }
    }
    unsafe { b = c as i32; }
}
fn main() -> i32 {
    foo();
    var bv: i32 = 0;
    unsafe { bv = b; }
    if (bv != 3) { abort(); }
    return 0;
}
