// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48517.c
// tags: portable c99
// c-note: dg lines (gnu89) are dropped. The compound literal static
// c-note: array becomes a local [1]c_ushort array; the variable
// c-note: named ptr is renamed pv (ptr is a keyword).
extern "C" {
    fn bar(p: ptr const c_ushort) -> void;
}
fn foo() -> void {
    var arr: [1]c_ushort = [0x0D2B as c_ushort];
    var pv: ptr const c_ushort = (&arr[0]) as ptr const c_ushort;
    bar(pv);
}
