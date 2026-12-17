// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071027-1.c
// tags: portable c89
// c-note: the struct-tag typedefs are spelled as named structs. The
// c-note: uninitialised local key is zero-filled. The field store
// c-note: through ps is inside unsafe.
struct z_key {
    key: i32,
    mask: i32
}
struct picture_size {
    key: z_key
}
fn picture_size_new(ps: ptr picture_size) -> void {
    var key: z_key = z_key { key: 0, mask: 0 };
    unsafe {
        (*ps).key = key;
    }
}
fn picture_sizes_load_default(ps: ptr picture_size) -> void {
    for (var i: i32 = 0; i < 5; i += 1) {
        picture_size_new(ps);
    }
}
