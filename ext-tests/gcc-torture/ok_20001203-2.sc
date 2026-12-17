// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001203-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: prototypes are dropped by defining helpers before
// c-note: create_array_type. Nested structs/unions become item types
// c-note: _obstack_chunk, field_location, typ, field; C struct type is renamed
// c-note: typ because type is reserved, and typ/field reference each other
// c-note: through pointers resolved by name. The incomplete _obstack_chunk is
// c-note: an empty struct. The two GNU statement expressions in the ?: are
// c-note: flattened to if/else statements; pointer differences and the align
// c-note: arithmetic go through usize casts because ptr - ptr is undefined.
// c-note: sizeof(struct field) is sizeof(field), cast to c_uint for xmalloc and
// c-note: i32 for __len. main memsets become zero struct literals. Pointer
// c-note: derefs, field stores and pointer casts are inside unsafe.
struct _obstack_chunk { }
struct obstack {
    chunk_size: c_long,
    chunk: ptr _obstack_chunk,
    object_base: ptr c_char,
    next_free: ptr c_char,
    chunk_limit: ptr c_char,
    alignment_mask: i32,
    maybe_empty_object: c_uint,
}
struct objfile {
    next: ptr objfile,
    type_obstack: obstack,
}
union field_location {
    bitpos: i32,
    physaddr: c_ulong,
    physname: ptr c_char,
}
struct typ {
    length: c_uint,
    objfile: ptr objfile,
    nfields: c_short,
    fields: ptr field,
}
struct field {
    loc: field_location,
    bitsize: i32,
    type_: ptr typ,
    name: ptr c_char,
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn alloc_type() -> ptr typ {
    abort();
    return null;
}
fn xmalloc(z: c_uint) -> ptr void {
    return null;
}
fn _obstack_newchunk(o: ptr obstack, i: i32) -> void {
    abort();
}
fn get_discrete_bounds(lowp: ptr c_longlong, highp: ptr c_longlong) -> void {
    unsafe {
        *lowp = 0;
        *highp = 2;
    }
}
fn create_array_type(var result_type: ptr typ, element_type: ptr typ) -> ptr typ {
    var low_bound: c_longlong = 0;
    var high_bound: c_longlong = 0;
    unsafe {
        if (result_type == null) {
            result_type = alloc_type();
        }
        get_discrete_bounds((&low_bound) as ptr c_longlong, (&high_bound) as ptr c_longlong);
        var len64: c_longlong = ((*element_type).length as c_longlong) * (high_bound - low_bound + 1);
        (*result_type).length = len64 as c_uint;
        (*result_type).nfields = 1 as c_short;
        if ((*result_type).objfile != null) {
            var obj: ptr objfile = (*result_type).objfile;
            var __h: ptr obstack = (&((*obj).type_obstack)) as ptr obstack;
            var __o: ptr obstack = __h;
            var __len: i32 = sizeof(field) as i32;
            if ((((*__o).chunk_limit as usize) - ((*__o).next_free as usize)) < (__len as usize)) {
                _obstack_newchunk(__o, __len);
            }
            (*__o).next_free = (*__o).next_free + (__len as usize);
            var __o1: ptr obstack = __h;
            var value: ptr void = null;
            value = (*__o1).object_base as ptr void;
            if (((*__o1).next_free as usize) == (value as usize)) {
                (*__o1).maybe_empty_object = 1 as c_uint;
            }
            var nf: usize = ((((*__o1).next_free as usize) + ((*__o1).alignment_mask as usize))
                & ~((*__o1).alignment_mask as usize));
            (*__o1).next_free = nf as ptr c_char;
            var diff1: usize = ((*__o1).next_free as usize) - ((*__o1).chunk as usize);
            var diff2: usize = ((*__o1).chunk_limit as usize) - ((*__o1).chunk as usize);
            if (diff1 > diff2) {
                (*__o1).next_free = (*__o1).chunk_limit;
            }
            (*__o1).object_base = (*__o1).next_free;
            (*result_type).fields = value as ptr field;
        } else {
            (*result_type).fields = xmalloc(sizeof(field) as c_uint) as ptr field;
        }
    }
    return result_type;
}
fn main() -> i32 {
    var element_type: typ = typ { length: 0, objfile: null, nfields: 0, fields: null };
    var result_type: typ = typ { length: 0, objfile: null, nfields: 0, fields: null };
    element_type.length = 4 as c_uint;
    unsafe {
        var _r: ptr typ = create_array_type((&result_type) as ptr typ, (&element_type) as ptr typ);
    }
    if (result_type.length != (12 as c_uint)) {
        abort();
    }
    exit(0);
    return 0;
}
