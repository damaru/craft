// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45535.c
// tags: portable c99
// c-note: dg option -fpermissive dropped. extern inline pmd_bad has an
// c-note: empty C body (falls off the end); a return 0 is added.
// c-note: __pgd_val is implicit in C and is declared here. The index
// c-note: term (((0) >> 21) & (512 - 1)) is 0 and is dropped. The
// c-note: do-while in clear_page_tables is rewritten as while(true)
// c-note: with the --nr test at the tail.
struct pmd_t {
    pmd0: c_ulong,
    pmd1: c_ulong
}
type pgd_t = c_uint;
struct mm_struct {
    pgd: ptr pgd_t
}
extern "C" {
    fn __pgd_val(dir: ptr pgd_t) -> c_ulong;
}
fn pmd_bad(pmd: pmd_t) -> c_int {
    return 0;
}
fn pmd_clear(pmdp: ptr pmd_t) -> void {
    unsafe {
        (*pmdp).pmd0 = 32;
        (*pmdp).pmd1 = 32;
    }
}
fn free_one_pmd(dir: ptr pmd_t) -> void {
    var dv: pmd_t = pmd_t { };
    unsafe {
        dv = *dir;
    }
    if (pmd_bad(dv) != 0) {
        pmd_clear(dir);
    }
}
fn free_one_pgd(dir: ptr pgd_t) -> void {
    var mask: c_ulong = ~(((1 as c_ulong) << 12) - (1 as c_ulong));
    var base_ul: c_ulong = __pgd_val(dir) & mask;
    var pmd: ptr pmd_t = null;
    unsafe {
        pmd = (base_ul as ptr void) as ptr pmd_t;
    }
    for (var j: i32 = 0; j < 512; j += 1) {
        var pj: ptr pmd_t = null;
        unsafe {
            pj = pmd + (j as usize);
        }
        free_one_pmd(pj);
    }
}
fn clear_page_tables(mm: ptr mm_struct, first: c_ulong, var nr: i32) -> void {
    var page_dir: ptr pgd_t = null;
    unsafe {
        page_dir = (*mm).pgd;
    }
    while (true) {
        free_one_pgd(page_dir);
        nr -= 1;
        if (nr == 0) {
            break;
        }
    }
}
