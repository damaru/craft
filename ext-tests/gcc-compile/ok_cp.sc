// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cp.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters. The
// c-note: alignment expression ((char *) &((struct fooalign *) 0)->d
// c-note: - (char *) 0) is the offset of d in fooalign, 8, spelled
// c-note: sizeof(fooalign) - sizeof(f64). The chunk local is unused,
// c-note: as in C. Function-pointer fields use the SafeC fn types.
struct _obstack_chunk {
    limit: ptr c_char,
    prev: ptr _obstack_chunk,
    contents: [4]c_char
}
struct obstack {
    chunk_size: c_long,
    chunk: ptr _obstack_chunk,
    object_base: ptr c_char,
    next_free: ptr c_char,
    chunk_limit: ptr c_char,
    temp: i32,
    alignment_mask: i32,
    chunkfun: () -> ptr _obstack_chunk,
    freefun: () -> void
}
struct fooalign {
    x: c_char,
    d: f64
}
union fooround {
    x: c_long,
    d: f64
}
fn _obstack_begin(h: ptr obstack, size: i32, var alignment: i32, chunkfun: () -> ptr _obstack_chunk, freefun: () -> void) -> void {
    var chunk: ptr _obstack_chunk = null;
    if (alignment == 0) {
        alignment = (sizeof(fooalign) - sizeof(f64)) as i32;
    }
    if (size == 0) {
        var extra: i32 = 4;
        if ((extra as usize) < sizeof(fooround)) {
            extra = sizeof(fooround) as i32;
        }
    }
}
