// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010102-1.c
// tags: portable c89 needs-cpp needs-libc gcc-ext
// c-note: K&R definition normalised to typed parameters; the prototype
// c-note: is dropped (definition only). PTR_INT_TYPE is isize. The 1-bit
// c-note: fields become plain c_uint fields. DEFAULT_ALIGNMENT evaluates
// c-note: to the offset of d in struct fooalign, 8, and COPYING_UNIT is
// c-note: i32 (sizeof 4 in the copy arithmetic). CALL_CHUNKFUN and
// c-note: CALL_FREEFUN are expanded: the alternate-signature calls cast
// c-note: a function pointer to another function type (E314), so the
// c-note: pointer bytes are copied with memcpy. Pointer differences go
// c-note: through usize casts; all field access through h/new_chunk/
// c-note: old_chunk pointers and the casts are inside unsafe.
struct _obstack_chunk {
    limit: ptr c_char,
    prev: ptr _obstack_chunk,
    contents: [4]c_char,
}
struct obstack {
    chunk_size: c_long,
    chunk: ptr _obstack_chunk,
    object_base: ptr c_char,
    next_free: ptr c_char,
    chunk_limit: ptr c_char,
    temp: isize,
    alignment_mask: i32,
    chunkfun: (ptr void, c_long) -> ptr _obstack_chunk,
    freefun: (ptr void, ptr _obstack_chunk) -> void,
    extra_arg: ptr void,
    use_extra_arg: c_uint,
    maybe_empty_object: c_uint,
    alloc_failed: c_uint,
}
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn _obstack_newchunk(h: ptr obstack, length: i32) -> void {
    var old_chunk: ptr _obstack_chunk = null;
    var new_chunk: ptr _obstack_chunk = null;
    var new_size: c_long = 0;
    var obj_size: c_long = 0;
    var already: c_long = 0;
    unsafe {
        old_chunk = (*h).chunk;
        obj_size = ((*h).next_free as usize - (*h).object_base as usize) as c_long;
    }
    new_size = (obj_size + (length as c_long)) + (obj_size >> 3) + 100;
    var chunk_size_v: c_long = 0;
    unsafe {
        chunk_size_v = (*h).chunk_size;
    }
    if (new_size < chunk_size_v) {
        new_size = chunk_size_v;
    }
    var use_x: c_uint = 0;
    var fun2: (ptr void, c_long) -> ptr _obstack_chunk = null;
    var ex: ptr void = null;
    unsafe {
        use_x = (*h).use_extra_arg;
        fun2 = (*h).chunkfun;
        ex = (*h).extra_arg;
    }
    if (use_x != (0 as c_uint)) {
        new_chunk = fun2(ex, new_size);
    } else {
        var fun1: (c_long) -> ptr _obstack_chunk = null;
        unsafe {
            memcpy((&fun1) as ptr void, (&fun2) as ptr const void, sizeof((c_long) -> ptr _obstack_chunk));
        }
        new_chunk = fun1(new_size);
    }
    unsafe {
        (*h).chunk = new_chunk;
        (*new_chunk).prev = old_chunk;
        var base: ptr c_char = new_chunk as ptr c_char;
        var lim: ptr c_char = base + (new_size as usize);
        (*new_chunk).limit = lim;
        (*h).chunk_limit = lim;
    }
    var am: i32 = 0;
    unsafe {
        am = (*h).alignment_mask;
    }
    if (am + 1 >= 8) {
        var i: c_long = (obj_size / 4) - 1;
        while (i >= 0) {
            unsafe {
                var obase: ptr c_char = (*h).object_base;
                var cont: ptr c_char = (&((*new_chunk).contents)[0]) as ptr c_char;
                var dst: ptr i32 = cont as ptr i32;
                var srcp: ptr i32 = obase as ptr i32;
                dst[i as usize] = srcp[i as usize];
            }
            i -= 1;
        }
        already = (obj_size / 4) * 4;
    } else {
        already = 0;
    }
    for (var k: c_long = already; k < obj_size; k += 1) {
        unsafe {
            var obase2: ptr c_char = (*h).object_base;
            var cont2: ptr c_char = (&((*new_chunk).contents)[0]) as ptr c_char;
            cont2[k as usize] = obase2[k as usize];
        }
    }
    var moe: c_uint = 0;
    var obase3: ptr c_char = null;
    var do_free: bool = false;
    unsafe {
        moe = (*h).maybe_empty_object;
        obase3 = (*h).object_base;
        var cont3: ptr c_char = (&((*old_chunk).contents)[0]) as ptr c_char;
        do_free = (obase3 == cont3) && (moe == (0 as c_uint));
        if (do_free) {
            (*new_chunk).prev = (*old_chunk).prev;
        }
    }
    if (do_free) {
        var use_x2: c_uint = 0;
        var free2: (ptr void, ptr _obstack_chunk) -> void = null;
        var ex2: ptr void = null;
        unsafe {
            use_x2 = (*h).use_extra_arg;
            free2 = (*h).freefun;
            ex2 = (*h).extra_arg;
        }
        if (use_x2 != (0 as c_uint)) {
            free2(ex2, old_chunk);
        } else {
            var free1: (ptr _obstack_chunk) -> void = null;
            unsafe {
                memcpy((&free1) as ptr void, (&free2) as ptr const void, sizeof((ptr _obstack_chunk) -> void));
            }
            free1(old_chunk);
        }
    }
    unsafe {
        (*h).object_base = (&((*new_chunk).contents)[0]) as ptr c_char;
        var ob4: ptr c_char = (*h).object_base;
        (*h).next_free = ob4 + (obj_size as usize);
        (*h).maybe_empty_object = 0 as c_uint;
    }
}