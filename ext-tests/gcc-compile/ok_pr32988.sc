// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32988.c
// tags: portable c89
// c-note: MAX_NR_ZONES is 3, so the global arrays are spelled [3]c_ulong.
// c-note: The enum loop counter becomes an i32 compared against qualified
// c-note: enum members cast to i32. Global and pointer accesses are in
// c-note: unsafe.
enum zone_type { ZONE_DMA, ZONE_NORMAL, ZONE_MOVABLE, MAX_NR_ZONES }
var arch_zone_lowest_possible_pfn: [3]c_ulong = [0, ..];
var arch_zone_highest_possible_pfn: [3]c_ulong = [0, ..];
fn free_area_init_nodes(max_zone_pfn: ptr c_ulong) -> void {
    for (var i: i32 = 1; i < (zone_type.MAX_NR_ZONES as i32); i += 1) {
        if (i == (zone_type.ZONE_MOVABLE as i32)) { continue; }
        unsafe {
            var x: c_ulong = max_zone_pfn[i as usize];
            var y: c_ulong = arch_zone_lowest_possible_pfn[i as usize];
            arch_zone_highest_possible_pfn[i as usize] = if (x > y) { x } else { y };
        }
    }
}
