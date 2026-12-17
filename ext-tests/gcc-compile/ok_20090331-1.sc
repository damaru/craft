// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090331-1.c
// tags: portable c89
// c-note: pointer differences are computed through usize casts inside
// c-note: unsafe (pointer subtraction is not defined). The *--pto and
// c-note: *--pfrom steps are sequenced explicitly.
struct re_pattern_buffer {
    buffer: ptr c_uchar,
    allocated: c_ulong
}
fn byte_regex_compile(bufp: ptr re_pattern_buffer, begalt: ptr c_uchar, var b: ptr c_uchar) -> void {
    var pfrom: ptr c_uchar = null;
    var pto: ptr c_uchar = null;
    while (true) {
        var diff: c_ulong = 0;
        var alloc: c_ulong = 0;
        unsafe {
            diff = (((b as usize) - ((*bufp).buffer as usize) + 3) as c_ulong);
            alloc = (*bufp).allocated;
        }
        if (!(diff > alloc)) {
            break;
        }
        var old_buffer: ptr c_uchar = null;
        unsafe {
            old_buffer = (*bufp).buffer;
            (*bufp).allocated = (*bufp).allocated << (1 as c_ulong);
        }
        var curbuf: ptr c_uchar = null;
        unsafe {
            curbuf = (*bufp).buffer;
        }
        if (old_buffer != curbuf) {
            var incr: i32 = 0;
            unsafe {
                incr = ((((curbuf as usize) - (old_buffer as usize)) as isize) as i32);
            }
            unsafe {
                b = ((((b as usize) as isize) + (incr as isize)) as usize) as ptr c_uchar;
            }
        }
    }
    pfrom = b;
    unsafe {
        pto = b + 3;
    }
    while (pfrom != begalt) {
        unsafe {
            pto = pto - 1;
            pfrom = pfrom - 1;
            *pto = *pfrom;
        }
    }
}
