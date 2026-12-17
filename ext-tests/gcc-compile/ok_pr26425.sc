// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26425.c
// tags: portable c89
// c-note: struct key is incomplete in C (only pointers used); given
// c-note: a dummy field. The [0]-length keys member is widened to
// c-note: [1] (indexing a [0] member is E300). loop = a - 1 widens a to
// c-note: i32. keyring->keys[loop] is read inside unsafe.
struct key {
    x: i32
}
struct keyring_list {
    keys: [1]ptr key
}
extern "C" {
    fn key_put(k: ptr key) -> void;
}
fn keyring_destroy(keyring: ptr keyring_list, a: c_ushort) -> void {
    var loop: i32 = (a as i32) - 1;
    while (loop >= 0) {
        var kp: ptr key = null;
        unsafe {
            kp = (*keyring).keys[loop];
        }
        key_put(kp);
        loop -= 1;
    }
}
