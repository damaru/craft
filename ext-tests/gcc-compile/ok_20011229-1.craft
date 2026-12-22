// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011229-1.c
// tags: portable c89 gcc-ext
// c-note: the prototype of image_render_color is dropped in favor of
// c-note: the definition. The nested mc_/dd_ structs become mc_s/dd_s.
// c-note: __builtin_memset (&v, 0, sizeof (v)) is dropped (v is already
// c-note: zero-initialised). The conditional map_4 selection, the
// c-note: pic_next/psrc pointer arithmetic and all field reads through
// c-note: penum/pcs/pic_next are inside unsafe. The field named test
// c-note: is renamed test_v (test is reserved). NULL arguments to
// c-note: init_color go through a typed ptr void local.
struct s0 {
    init_color: (ptr void, ptr void) -> void
}
struct s1 {
    map_cmyk: (c_short, ptr void, ptr ptr void, ptr void) -> void,
    map_rgb_alpha: (c_short, ptr void, ptr ptr void, ptr void) -> void
}
struct s5 {
    fill1: c_long,
    fill2: i32,
    fill3: c_long,
    fill4: c_uint,
    fill5: c_uint
}
struct s2 {
    x: s5,
    y: s5
}
struct s3 {
    dev_color: c_long,
    key: c_uint
}
struct mc_s {
    values: [14]c_uint,
    mask: c_uint,
    test_v: c_uint,
    exact: i32
}
struct dd_s {
    row: [2]s2,
    pixel0: s2
}
struct s4 {
    spp: c_uchar,
    alpha: i32,
    mask_color: mc_s,
    pis: ptr ptr void,
    pcs: ptr s0,
    dda: dd_s,
    clues: [256]s3
}
extern "C" {
    fn get_cmap_procs(pis: ptr ptr void, dev: ptr void) -> ptr s1;
}
fn image_render_color(penum: ptr s4, buffer: ptr c_uchar, data_x: i32, dev: ptr void) -> i32 {
    var clues: ptr s3 = null;
    var pis: ptr ptr void = null;
    var pnext: s2 = s2 {};
    var pcs: ptr s0 = null;
    var map_4: (c_short, ptr void, ptr ptr void, ptr void) -> void = null;
    var mask: c_uint = 0;
    var test_v: c_uint = 0;
    var pic_next: ptr s3 = null;
    var spp: i32 = 0;
    var exact_v: i32 = 0;
    unsafe {
        clues = (&(*penum).clues[0]) as ptr s3;
        pis = (*penum).pis;
        pnext = (*penum).dda.pixel0;
        pcs = (*penum).pcs;
        mask = (*penum).mask_color.mask;
        test_v = (*penum).mask_color.test_v;
        exact_v = (*penum).mask_color.exact;
        spp = (*penum).spp as i32;
        pic_next = clues + 1;
    }
    var cmap_procs: ptr s1 = get_cmap_procs(pis, dev);
    var alpha_v: i32 = 0;
    unsafe {
        alpha_v = (*penum).alpha;
        if (alpha_v != 0) {
            map_4 = (*cmap_procs).map_rgb_alpha;
        } else {
            map_4 = (*cmap_procs).map_cmyk;
        }
    }
    var psrc: ptr c_uchar = null;
    unsafe {
        psrc = buffer + ((data_x * spp) as usize);
    }
    var v: [6]c_uchar = [0, ..];
    var nullp: ptr void = null;
    var initfn: (ptr void, ptr void) -> void = null;
    unsafe {
        initfn = (*pcs).init_color;
    }
    initfn(nullp, nullp);
    if (spp == 4) {
        var b0: c_uint = 0;
        unsafe {
            v[0] = psrc[0];
            v[1] = psrc[1];
            b0 = buffer[0] as c_uint;
        }
        if (((b0 & mask) == test_v) && (exact_v != 0)) {
            unsafe {
                (*pic_next).dev_color = 0;
            }
        }
        var devp: ptr void = null;
        unsafe {
            devp = (&(*pic_next).dev_color) as ptr void;
        }
        map_4(v[0] as c_short, devp, pis, dev);
    }
    return 0;
}
