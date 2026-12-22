// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58775.c
// tags: portable c89
// c-note: _Bool becomes bool; | and & on the _Bool locals become
// c-note: || and && (their operands are the pure comparisons
// c-note: already sequenced above each use). *x is read inside
// c-note: unsafe. The bar prototype becomes an extern "C"
// c-note: declaration.
extern "C" {
    fn bar() -> void;
}
fn foo(x: ptr c_char) -> void {
    var a: c_char = 0;
    unsafe {
        a = *x;
    }
    var b: bool = a == (100 as c_char);
    var c: bool = a == (105 as c_char);
    var d: bool = b || c;
    var e: bool = a != (111 as c_char);
    var f: bool = !d;
    var g: bool = e && f;
    var h: bool = a != (117 as c_char);
    var i: bool = g && h;
    var j: bool = a != (120 as c_char);
    var k: bool = i && j;
    var l: bool = a != (88 as c_char);
    var m: bool = k && l;
    if (!m) {
        bar();
    }
}
