// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32482.c
// tags: portable c89 gcc-ext
// c-note: always_inline is dropped. The nodemask bit count
// c-note: ((((1 << 0)) + 32 - 1) / 32) folds to 1. node_online_map
// c-note: is a defined var global (TI-43); its address is taken
// c-note: once inside unsafe into mp and reused for both calls.
// c-note: The mask ternary is sequenced; ~0UL is ~(0 as c_ulong).
struct nodemask_t {
    bits: [1]c_ulong
}
var node_online_map: nodemask_t = nodemask_t { bits: [0] };
extern "C" {
    fn drain_array() -> void;
}
fn bitmap_empty(src: ptr const c_ulong, nbits: i32) -> i32 {
    var mask: c_ulong = 0;
    var rem: i32 = nbits % 32;
    if (rem != 0) {
        mask = ((1 as c_ulong) << (rem as c_ulong)) - (1 as c_ulong);
    } else {
        mask = ~(0 as c_ulong);
    }
    var sv: c_ulong = 0;
    unsafe {
        sv = *src;
    }
    if ((sv & mask) == (0 as c_ulong)) {
        return 1;
    }
    return 0;
}
fn __nodes_empty(srcp: ptr nodemask_t, nbits: i32) -> i32 {
    var bp: ptr const c_ulong = null;
    unsafe {
        bp = (&((*srcp).bits[0])) as ptr const c_ulong;
    }
    return bitmap_empty(bp, nbits);
}
fn drain_cpu_caches() -> void {
    var node: i32 = 0;
    var mp: ptr nodemask_t = null;
    unsafe {
        mp = (&node_online_map) as ptr nodemask_t;
    }
    if (__nodes_empty(mp, 1) == 0) {
        while (node < 1) {
            node += 1;
        }
    }
    if (__nodes_empty(mp, 1) == 0) {
        drain_array();
    }
}
