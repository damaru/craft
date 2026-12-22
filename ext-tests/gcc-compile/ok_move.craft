// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/move.c
// tags: portable c89
// c-note: typedef char type becomes chtype (type is reserved).
// c-note: The untyped b and the return are implicit int; there is
// c-note: no return statement, so foo returns void. The a < b
// c-note: comparison promotes a to i32 (c_char has no i32 compare).
type chtype = c_char;
fn foo(b: i32) -> void {
    for (var a: chtype = 10 as c_char; (a as i32) < b; a = ((a as i32) + 1) as chtype) {
    }
}
