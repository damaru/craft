// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35432.c
// tags: portable c89 gcc-ext
// c-note: the zero-length array member c[0] is widened to [1]c_char
// c-note: (indexing a [0] member is rejected). The (a = a).c read is
// c-note: sequenced as the self-assignment then a read into sink; a is a
// c-note: var parameter.
struct A { c: [1]c_char }
fn foo(var a: A) -> void {
    var sink: c_char = 0;
    a = a;
    sink = a.c[0 as usize];
}
