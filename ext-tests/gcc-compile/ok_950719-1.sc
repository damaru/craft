// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950719-1.c
// tags: portable c89
// c-note: the array decays to &tnode.data[0]; the offset
// c-note: rid * record_length is computed in i32 and converted as
// c-note: usize for the pointer arithmetic inside unsafe. g is an
// c-note: implicit declaration normalised to extern. The local
// c-note: tnode is zero-initialised; the implicit-int return gains 0.
struct t_node {
    Header: i32,
    data: [4092]c_char
}
extern "C" {
    fn g(a: c_ushort, b: ptr c_char) -> i32;
}
fn f(rid: c_ushort, record_length: c_ushort) -> i32 {
    var tnode: t_node = t_node { Header: 0, data: [0, ..] };
    var dp: ptr c_char = null;
    unsafe {
        dp = ((&tnode.data[0]) as ptr c_char) + (((rid as i32) * (record_length as i32)) as usize);
    }
    g(rid, dp);
    return 0;
}
