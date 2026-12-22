// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42164.c
// tags: portable c89
// c-note: swp_offset and __BUG_ON are declaration-only extern "C" fns.
// c-note: Compound literals become named struct literals. The shift
// c-note: is done in c_ulonglong (offset << 40 exceeds c_uint width).
struct pte_t {
    pte: c_ulonglong
}
struct swp_entry_t {
    val: c_ulong
}
extern "C" {
    fn swp_offset(entry: swp_entry_t) -> c_ulong;
    fn __BUG_ON(v: c_ulong) -> void;
}
fn mk_swap_pte(offset: c_ulong) -> pte_t {
    var pte: pte_t = pte_t { pte: 0 };
    pte.pte = ((offset as c_ulonglong) << (40 as c_ulonglong));
    return pte;
}
fn pte_file(pte: pte_t) -> i32 {
    var r: c_ulonglong = pte.pte & (16 as c_ulonglong);
    return r as i32;
}
fn swp_entry_to_pte(entry: swp_entry_t) -> pte_t {
    var arch_entry: swp_entry_t = swp_entry_t { val: mk_swap_pte(swp_offset(entry)).pte as c_ulong };
    var tmp: pte_t = pte_t { pte: arch_entry.val as c_ulonglong };
    var fv: i32 = pte_file(tmp);
    __BUG_ON(fv as c_ulong);
    var outv: pte_t = pte_t { pte: arch_entry.val as c_ulonglong };
    return outv;
}
