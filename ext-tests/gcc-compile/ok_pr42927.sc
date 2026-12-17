// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42927.c
// tags: portable c89 gcc-ext
// c-note: __mode__(__QI__/__SI__) typedefs become c_uchar/c_uint.
// c-note: Reads through new_extent/elements and writes to the var
// c-note: global buf are sequenced inside unsafe; shift/mask work is
// c-note: done in i32 with explicit as casts.
enum scsires_access_mode {
    READ_SHARED = 0,
    WRITE_EXCLUSIVE = 1,
    READ_EXCLUSIVE = 2,
    EXCLUSIVE_ACCESS = 3
}
struct scsires_extent_elem {
    mode: scsires_access_mode,
    relative_address: c_uint,
    first_block: c_uint,
    length: c_uint
}
type scsires_extent_elem_t = scsires_extent_elem;
struct scsires_extent {
    num_elements: c_uchar,
    elements: ptr scsires_extent_elem_t
}
type scsires_extent_t = scsires_extent;
var buf: [512]c_uchar = [0, ..];
fn scsires_issue_reservation(new_extent: ptr scsires_extent_t) -> void {
    var i: i32 = 0;
    while (true) {
        var ne: i32 = 0;
        unsafe {
            ne = ((*new_extent).num_elements) as i32;
        }
        if (!(i < ne)) {
            break;
        }
        var modev: i32 = 0;
        var lenv: i32 = 0;
        var firstv: i32 = 0;
        unsafe {
            var ep: ptr scsires_extent_elem_t = (*new_extent).elements;
            modev = (*(ep + (i as usize))).mode as i32;
            lenv = (*(ep + (i as usize))).length as i32;
            firstv = (*(ep + (i as usize))).first_block as i32;
        }
        var base: i32 = i * 8;
        unsafe {
            buf[base as usize] = modev as c_uchar;
            buf[(base + 1) as usize] = ((lenv >> 16) & 255) as c_uchar;
            buf[(base + 2) as usize] = ((lenv >> 8) & 255) as c_uchar;
            buf[(base + 3) as usize] = (lenv & 255) as c_uchar;
            buf[(base + 4) as usize] = ((firstv >> 24) & 255) as c_uchar;
            buf[(base + 5) as usize] = ((firstv >> 16) & 255) as c_uchar;
            buf[(base + 6) as usize] = ((firstv >> 8) & 255) as c_uchar;
            buf[(base + 7) as usize] = (firstv & 255) as c_uchar;
        }
        i += 1;
    }
}
