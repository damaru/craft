// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39886.c
// tags: portable c89
// c-note: foo/func are declared in an extern block. volatile on g is
// c-note: dropped. The comma expression is sequenced: foo is called,
// c-note: its result discarded, then func(1). The 0xE1 char constant
// c-note: is built through an i32 local to avoid a literal range error.
extern "C" {
    fn foo(x: i32) -> i32;
    fn func(x: i32) -> void;
}
var g: c_uchar = 0;
fn bar(p: i32) -> void {
    var lv: i32 = 225;
    var l: c_char = lv as c_char;
    var gv: i32 = 0;
    unsafe {
        gv = g as i32;
    }
    var cmp: i32 = if (((p & gv) <= (l as i32))) { 1 } else { 0 };
    var fv: i32 = foo(cmp);
    func(1);
}
