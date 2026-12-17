// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060202-1.c
// tags: portable c89 gcc-ext
// c-note: size_t becomes usize and sidx an alias to it; SEL/Class
// c-note: become pointer aliases; the unused id typedef becomes
// c-note: objc_id. The bit-fields boffset/eoffset (half of
// c-note: sizeof(size_t)*8 bits each) are widened to plain c_uint
// c-note: fields, and soffset_decode computes the two masked
// c-note: halves directly from indx instead of reading them back
// c-note: through the union. __inline__ becomes plain fn.
// c-note: sarray_get_safe and get_imp fall off the end in C; a
// c-note: null/res return is added. get_imp's parameter class is
// c-note: renamed cls (keyword).
struct sarray { capacity: usize }
struct objc_selector { sel_id: ptr void }
type SEL = ptr objc_selector;
struct objc_object { }
type objc_id = ptr objc_object;
type sidx = usize;
struct soffset {
    boffset: c_uint,
    eoffset: c_uint
}
union sofftype {
    off: soffset,
    idx: sidx
}
struct objc_class { dtable: ptr sarray }
type Class = ptr objc_class;
extern "C" {
    fn sarray_get(array: ptr sarray, indx: sidx) -> ptr void;
}
fn soffset_decode(indx: sidx) -> c_uint {
    var mask: usize = ((1 as usize) << 32) - (1 as usize);
    var boff: usize = indx & mask;
    var eoff: usize = indx >> 32;
    return (eoff as c_uint) + ((boff as c_uint) * (32 as c_uint));
}
fn sarray_get_safe(array: ptr sarray, indx: sidx) -> ptr void {
    var cap: usize = 0;
    unsafe {
        cap = (*array).capacity;
    }
    if ((soffset_decode(indx) as usize) < cap) {
        return sarray_get(array, indx);
    }
    return null;
}
fn get_imp(cls: Class, sel: SEL) -> ptr void {
    var selid: usize = 0;
    var dt: ptr sarray = null;
    unsafe {
        selid = (*sel).sel_id as usize;
        dt = (*cls).dtable;
    }
    var res: ptr void = sarray_get_safe(dt, selid);
    if (res == null) {
        res = get_imp(cls, sel);
    }
    return res;
}
