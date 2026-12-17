// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55851.c
// tags: portable c99 gcc-ext
// c-note: the C identifier var is renamed var_v (reserved in
// c-note: SafeC); the anonymous enum is named anon_e and B is
// c-note: spelled 0 - 1 (the C -1UL value is not an enum value
// c-note: here). The VLA is concretised to [1][1] because var_v
// c-note: is A (1), the only size used. The foo prototype becomes
// c-note: an extern "C" declaration.
enum anon_e { A = 1, B = 0 - 1 }
var var_v: anon_e = anon_e.A;
extern "C" {
    fn foo(p: ptr c_char) -> void;
}
fn test_fn() -> void {
    var vla: [1][1]c_char = [[0]];
    vla[0][0] = 1;
    foo((&vla[0][0]) as ptr c_char);
}
