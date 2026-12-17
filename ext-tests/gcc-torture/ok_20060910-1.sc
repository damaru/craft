// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060910-1.c
// tags: portable c89 needs-libc
// c-note: all pointer field and buffer work is inside unsafe; the
// c-note: ternary with the post-incremented dereference is sequenced as
// c-note: read, advance the field by one, then test the read value;
// c-note: sizeof b becomes sizeof([6]c_uchar).
struct input_ty {
    buffer_position: ptr c_uchar,
    buffer_end: ptr c_uchar,
}
var s: input_ty = input_ty { buffer_position: null, buffer_end: null };
var b: [6]c_uchar = [0, ..];
extern "C" {
    fn abort() -> void;
}
fn input_getc_complicated(x: ptr input_ty) -> i32 {
    return 0;
}
fn check_header(deeper: ptr input_ty) -> i32 {
    var len: c_uint = 0 as c_uint;
    unsafe {
        while (len < (6 as c_uint)) {
            var v: i32 = 0;
            var pos: ptr c_uchar = (*deeper).buffer_position;
            var endp: ptr c_uchar = (*deeper).buffer_end;
            if (pos < endp) {
                v = (*pos) as i32;
                (*deeper).buffer_position = pos + (1 as usize);
            } else {
                v = input_getc_complicated(deeper);
            }
            if (v < 0) {
                return 0;
            }
            len += 1 as c_uint;
        }
    }
    return 1;
}
fn main() -> i32 {
    unsafe {
        s.buffer_position = (&b[0]) as ptr c_uchar;
        s.buffer_end = ((&b[0]) as ptr c_uchar) + sizeof([6]c_uchar);
        if (check_header((&s) as ptr input_ty) == 0) {
            abort();
        }
        if (s.buffer_position != s.buffer_end) {
            abort();
        }
    }
    return 0;
}
