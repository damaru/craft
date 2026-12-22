// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001018-1.c
// tags: portable c89
// c-note: extern char i[10] becomes the file-scope i_arr [10]c_char.
// c-note: The inner-scope extern char i[] (incomplete type) and the
// c-note: sizeof(i) == 10 ? 1 : -1 length trick are concretized to the
// c-note: size-1 branch that applies to the [10] declaration.
var i_arr: [10]c_char = [0, ..];
fn foo() -> void {
    var x: [1]c_char = [0];
}
