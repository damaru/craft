// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr111435-1.c
// tags: portable c89
// c-note: K&R declarations find_slot_with_hash/len/address become named
// c-note: extern "C" declarations. Raw dereferences are inside unsafe.
extern "C" {
    fn find_slot_with_hash(k: ptr const i32) -> void;
    fn len() -> c_uint;
    fn address() -> ptr i32;
}
fn put(k: ptr const i32, v2: ptr const i32) -> void {
    find_slot_with_hash(k);
}
fn h(header: i32, bounds: ptr ptr i32) -> void {
    var p0: ptr i32 = null;
    unsafe {
        p0 = *bounds;
    }
    if (p0 == null) {
        return;
    }
    var t: c_uint = 0;
    if (p0 != null) {
        t = len();
    }
    var queue_index: i32 = t as i32;
    var ap: ptr i32 = address();
    unsafe {
        ap[(queue_index as usize)] = 0;
    }
    put((&header) as ptr const i32, (&queue_index) as ptr const i32);
}
