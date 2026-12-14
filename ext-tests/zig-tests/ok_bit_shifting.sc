// source: refs/zig/test/behavior/bit_shifting.zig
// tags: portable zig
// c-note: sharded table modelled with plain arrays; shift semantics kept, generic-mask and u0/u1 exotic limbs dropped, expect() failures become return 1
struct Node {
    key: c_uint,
    val: c_uint,
    has_next: bool,
    next_idx: usize,
}

fn main() -> i32 {
    var shards: [16]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var nodes: [8]Node = [Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }, Node { key: 0, val: 0, has_next: false, next_idx: 0 }];
    var key_big: c_ulonglong = 305419896;
    var key: c_uint = key_big as c_uint;
    var f15: c_uint = 15;
    var shardkey: c_uint = (key >> 28) & f15;
    var e16: usize = 16;
    var shard: usize = shardkey as usize;
    if (shard > e16) {
        return 1;
    }
    var e7: c_uint = 7;
    nodes[0] = Node { key: 7, val: 70, has_next: false, next_idx: 0 };
    var f15b: c_uint = 15;
    var idx: usize = ((e7 >> 0) & f15b) as usize;
    shards[idx] = 1;
    var found: bool = false;
    if (nodes[0].key == e7) {
        found = true;
    }
    if (!found) {
        return 1;
    }
    var one: c_uint = 1;
    var e16u: c_uint = 16;
    if ((one << 4) != e16u) {
        return 1;
    }
    var v256: c_uint = 256;
    if ((v256 >> 4) != e16u) {
        return 1;
    }
    return 0;
}
