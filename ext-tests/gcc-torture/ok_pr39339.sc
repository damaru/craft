// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39339.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the nested struct D bit-fields become plain c_uint
// c-note: fields (struct D_s defined before C_s); -1 initializers
// c-note: are (0 - 1) as c_uint. Only columns and fragment are ever
// c-note: assigned after the copy, and both sides of each check come
// c-note: from the same copied defaults, so the __builtin_memcmp
// c-note: representation comparisons become componentwise equality
// c-note: (eq_D_s); __builtin_memset of the zero-initialized c array
// c-note: is dropped. Pointer field/index accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct D_s {
    columns: c_uint,
    fore: c_uint,
    back: c_uint,
    fragment: c_uint,
    standout: c_uint,
    underline: c_uint,
    strikethrough: c_uint,
    reverse: c_uint,
    blink: c_uint,
    half: c_uint,
    bold: c_uint,
    invisible: c_uint,
    pad: c_uint
}
struct C_s {
    c: c_uint,
    attr: D_s
}
struct A_s {
    data: ptr C_s,
    len: c_uint
}
struct B_s {
    cells: ptr A_s,
    soft_wrapped: c_uint
}
struct E_s {
    row: c_long,
    col: c_long,
    defaults: C_s
}
fn eq_D_s(a: D_s, b: D_s) -> i32 {
    if (a.columns != b.columns) { return 0; }
    if (a.fore != b.fore) { return 0; }
    if (a.back != b.back) { return 0; }
    if (a.fragment != b.fragment) { return 0; }
    if (a.standout != b.standout) { return 0; }
    if (a.underline != b.underline) { return 0; }
    if (a.strikethrough != b.strikethrough) { return 0; }
    if (a.reverse != b.reverse) { return 0; }
    if (a.blink != b.blink) { return 0; }
    if (a.half != b.half) { return 0; }
    if (a.bold != b.bold) { return 0; }
    if (a.invisible != b.invisible) { return 0; }
    if (a.pad != b.pad) { return 0; }
    return 1;
}
fn foo(screen: ptr E_s, c: c_uint, columns: i32, row: ptr B_s) -> void {
    var sp: ptr E_s = screen;
    var rp: ptr B_s = row;
    var attr: D_s = D_s { columns: 0, fore: 0, back: 0, fragment: 0, standout: 0, underline: 0, strikethrough: 0, reverse: 0, blink: 0, half: 0, bold: 0, invisible: 0, pad: 0 };
    var col: c_long = 0;
    unsafe {
        col = (*sp).col;
        attr = (*sp).defaults.attr;
    }
    attr.columns = columns as c_uint;
    unsafe {
        (*((*rp).cells)).data[col] = C_s { c: c, attr: attr };
    }
    col += 1;
    attr.fragment = 1;
    for (var i: i32 = 1; i < columns; i += 1) {
        unsafe {
            (*((*rp).cells)).data[col] = C_s { c: c, attr: attr };
        }
        col += 1;
    }
}
fn main() -> i32 {
    const neg: c_uint = (0 - 1) as c_uint;
    var e: E_s = E_s { row: 5, col: 0, defaults: C_s { c: 6, attr: D_s { columns: neg, fore: neg, back: neg, fragment: 1, standout: 0, underline: 1, strikethrough: 0, reverse: 1, blink: 0, half: 1, bold: 0, invisible: 1, pad: 0 } } };
    var c: [4]C_s = [C_s { c: 0, attr: D_s { columns: 0, fore: 0, back: 0, fragment: 0, standout: 0, underline: 0, strikethrough: 0, reverse: 0, blink: 0, half: 0, bold: 0, invisible: 0, pad: 0 } }, ..];
    var a: A_s = A_s { data: (&c[0]) as ptr C_s, len: 4 };
    var b: B_s = B_s { cells: (&a) as ptr A_s, soft_wrapped: 1 };
    var d: D_s = D_s { columns: 0, fore: 0, back: 0, fragment: 0, standout: 0, underline: 0, strikethrough: 0, reverse: 0, blink: 0, half: 0, bold: 0, invisible: 0, pad: 0 };
    foo((&e) as ptr E_s, 65, 2, (&b) as ptr B_s);
    d = e.defaults.attr;
    d.columns = 2;
    if (eq_D_s(d, c[0].attr) == 0) {
        abort();
    }
    d.fragment = 1;
    if (eq_D_s(d, c[1].attr) == 0) {
        abort();
    }
    return 0;
}
