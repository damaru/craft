// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45047.c
// tags: portable c99
// c-note: tags are c99 for the declarations as written; the loop body
// c-note: reads w[i] and stores the (w[i] == z) comparison result into
// c-note: x[i] as a c_char, all inside unsafe (raw pointer indexing),
// c-note: sequencing the comparison through an i32 temp.
fn foo(w: ptr const c_ushort, x: ptr c_char, y: i32, z: i32) -> void {
    for (var i: i32 = 0; i < y; i += 1) {
        var eqi: i32 = 0;
        unsafe {
            if ((w[i as usize] as i32) == z) {
                eqi = 1;
            }
            x[i as usize] = eqi as c_char;
        }
    }
}
