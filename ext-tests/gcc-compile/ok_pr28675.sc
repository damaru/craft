// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr28675.c
// tags: portable c89
// c-note: the fb_cmap field start is renamed start_val (reserved
// c-note: name). The extern globals are defined var globals
// c-note: (TI-43); the fb_cmap variable is renamed fb_cmap_g (the
// c-note: struct tag shares the namespace). Lengths and the cmap
// c-note: pointers are read into locals inside unsafe at entry;
// c-note: the stores are inside unsafe with int to unsigned short
// c-note: casts spelled with as. The unused fb_set_cmap decl is
// c-note: dropped.
struct fb_cmap {
    start_val: c_uint,
    len: c_uint,
    red: ptr c_ushort,
    green: ptr c_ushort,
    blue: ptr c_ushort,
    transp: ptr c_ushort
}
struct rgba_t {
    r: i32,
    g: i32,
    b: i32,
    a: i32
}
var cmap_len: c_uint = 0;
var red_len: c_uint = 0;
var green_len: c_uint = 0;
var blue_len: c_uint = 0;
var alpha_len: c_uint = 0;
var fb_cmap_g: fb_cmap = fb_cmap { start_val: 0, len: 0, red: null, green: null, blue: null, transp: null };
var clut: ptr rgba_t = null;
fn directcolor_update_cmap() -> void {
    var n: c_uint = 0;
    var rl: c_uint = 0;
    var gl: c_uint = 0;
    var bl: c_uint = 0;
    var al: c_uint = 0;
    var redp: ptr c_ushort = null;
    var greenp: ptr c_ushort = null;
    var bluep: ptr c_ushort = null;
    var transp: ptr c_ushort = null;
    unsafe {
        n = cmap_len;
        rl = red_len;
        gl = green_len;
        bl = blue_len;
        al = alpha_len;
        redp = fb_cmap_g.red;
        greenp = fb_cmap_g.green;
        bluep = fb_cmap_g.blue;
        transp = fb_cmap_g.transp;
    }
    var i: c_uint = 0;
    while (i < n) {
        var idx: usize = i as usize;
        unsafe {
            var ce: rgba_t = clut[idx];
            if (i < rl) {
                redp[idx] = ce.r as c_ushort;
            }
            if (i < gl) {
                greenp[idx] = ce.g as c_ushort;
            }
            if (i < bl) {
                bluep[idx] = ce.b as c_ushort;
            }
            if ((transp != null) && (i < al)) {
                transp[idx] = ce.a as c_ushort;
            }
        }
        i = i + (1 as c_uint);
    }
}
