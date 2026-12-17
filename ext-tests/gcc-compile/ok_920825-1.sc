// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920825-1.c
// tags: portable c89 gcc-ext
// c-note: #pragma pack(1) and the 5/6-bit bit-fields are not preserved
// c-note: as layout: f1 and f2 become plain c_ushort fields and the
// c-note: store is masked to 6 bits. The anonymous struct is named.
struct packed_s {
    f1: c_ushort,
    f2: c_ushort
}
var x: packed_s = packed_s { f1: 0, f2: 0 };
fn f() -> void {
    unsafe {
        x.f2 = (1 as c_ushort) & (63 as c_ushort);
    }
}
