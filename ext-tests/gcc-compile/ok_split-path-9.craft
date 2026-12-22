// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-9.c
// tags: portable c89
// c-note: PR77366 dg comment dropped. Pointer indexing is
// c-note: inside unsafe; the xor-assign is spelled explicitly.
fn foo(size: c_uint, state: ptr c_uint) -> void {
    for (var i: c_uint = 0; i < size; i += 1) {
        unsafe {
            if ((state[i as usize] & (1 as c_uint)) != (0 as c_uint)) {
                state[i as usize] = (state[i as usize] ^ (1 as c_uint));
            }
        }
    }
}