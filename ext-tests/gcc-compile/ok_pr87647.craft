// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr87647.c
// tags: portable c99
// c-note: the file-scope const ptr b = &(struct A) {} cannot be a const
// c-note: item (address-of in a const initializer), so b becomes the var
// c-note: global b_ptr set from a file-scope A object inside foo. The
// c-note: 32-element initializer (every element { "", b }) is built by a
// c-note: loop, with the string fields pointing at a local empty array.
struct A {
}
struct B_s {
    s: ptr c_char,
    t: ptr A
}
var a_obj: A = A {};
var b_ptr: ptr A = null;
extern "C" {
    fn bar(x: ptr B_s) -> void;
}
fn foo() -> void {
    var arr: [32]B_s = [B_s { s: null, t: null }, ..];
    var empty: [1]c_char = [0 as c_char];
    var bp: ptr A = null;
    unsafe {
        b_ptr = (&a_obj) as ptr A;
        bp = b_ptr;
    }
    for (var idx: i32 = 0; idx < 32; idx += 1) {
        unsafe {
            arr[idx as usize].s = (&empty[0 as usize]) as ptr c_char;
            arr[idx as usize].t = bp;
        }
    }
    bar((&arr[0 as usize]) as ptr B_s);
}
