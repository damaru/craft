// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35006.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested functions cl_print/cl_delete are hoisted to file
// c-note: scope as cl_print_inner/cl_delete_inner taking the captured buf
// c-note: and xpos explicitly (xpos steps through its pointer). The VLA
// c-note: char buf[max_len] is concretised to a fixed [256]c_char. The
// c-note: outer-scope prototypes of cl_print/cl_delete are kept as extern
// c-note: declarations (shadowed by the nested ones in C). llen is
// c-note: uninitialised in C and is spelled 0. The nested cl_print second
// c-note: argument is unused in C and is dropped here.
extern "C" {
    fn grub_putchar(c: c_char) -> void;
    fn cl_set_pos() -> void;
    fn grub_memmove() -> void;
    fn cl_print(pos: c_ulong, c: c_char) -> void;
    fn cl_delete(len: c_ulong) -> void;
}
fn cl_print_inner(bufp: ptr c_char, xposp: ptr c_uint, pos: i32) -> void {
    unsafe {
        var p: ptr c_char = bufp + (pos as usize);
        while (true) {
            var cv: c_char = *p;
            if (cv == (0 as c_char)) { break; }
            var oldx: c_uint = *xposp;
            *xposp = oldx + 1;
            if (oldx > 78) { grub_putchar('\n' as c_char); }
            grub_putchar(cv);
            p = p + 1;
        }
    }
}
fn cl_delete_inner(bufp: ptr c_char, xposp: ptr c_uint, lpos: c_ulong, echo_char: i32) -> void {
    cl_set_pos();
    cl_print_inner(bufp, xposp, lpos as i32);
    grub_putchar(' ' as c_char);
    grub_memmove();
    cl_print_inner(bufp, xposp, lpos as i32);
    grub_putchar(echo_char as c_char);
    cl_set_pos();
}
fn grub_cmdline_get(max_len: c_uint, echo_char: i32) -> void {
    var xpos: c_uint = 0;
    var ypos: c_uint = 0;
    var ystart: c_uint = 0;
    var lpos: c_ulong = 0;
    var llen: c_ulong = 0;
    var buf: [256]c_char = [0, ..];
    var bufp: ptr c_char = (&buf[0]) as ptr c_char;
    var xposp: ptr c_uint = null;
    unsafe {
        xposp = (&xpos) as ptr c_uint;
    }
    cl_delete_inner(bufp, xposp, llen, echo_char);
    var n: c_ulong = lpos;
    cl_delete_inner(bufp, xposp, n, echo_char);
}
