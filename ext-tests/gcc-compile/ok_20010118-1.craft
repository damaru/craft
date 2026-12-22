// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010118-1.c
// tags: portable c89 gcc-ext
// c-note: bar's static local i becomes the file-scope var bar_i (read and
// c-note: incremented inside unsafe, post-increment sequenced); the GNU
// c-note: statement expression in foo is sequenced before m = 21.
var bar_i: i32 = 0;
fn bar(h: ptr void, n: c_uint) -> c_uint {
    unsafe {
        var r: c_uint = bar_i as c_uint;
        bar_i += 1;
        return r;
    }
}
fn baz(var x: ptr c_uint) -> void {
    unsafe {
        *x = *x + (1 as c_uint);
    }
}
fn foo(h: ptr void, l: c_uint) -> c_long {
    var n: c_uint = 0;
    var m: c_long = 0;
    n = bar(h, 0);
    n = bar(h, n);
    baz((&n) as ptr c_uint);
    m = 21;
    return m;
}