// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39614-1.c
// tags: portable c89
// c-note: the struct tag page is renamed page_s (it collides with the
// c-note: page parameter). The mask ~(~0UL << 56) is folded to
// c-note: (1UL << 56) - 1. zone_num is unused as written.
struct page_s {
    flags: c_ulong
}
type mem_map_t = page_s;
fn set_page_zone(page: ptr page_s, zone_num: c_ulong) -> void {
    var mask: c_ulong = ((1 as c_ulong) << (56 as c_ulong)) - (1 as c_ulong);
    unsafe {
        (*page).flags = (*page).flags & mask;
    }
}
