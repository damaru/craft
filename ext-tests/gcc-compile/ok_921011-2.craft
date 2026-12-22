// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921011-2.c
// tags: portable c89 needs-libc
// c-note: K&R parameters are typed; register locals drop register.
// c-note: uninitialized locals are zero/null-initialized. The for
// c-note: header with comma init/step is sequenced as a while loop.
// c-note: foobar1 is an extern C declaration; foobar falls off the
// c-note: end in C, so a return 0 is added. All pointer field
// c-note: accesses and steps are inside unsafe.
struct frotz {
    colormap: c_ulong,
    red_max: c_ulong,
    red_mult: c_ulong,
    green_max: c_ulong,
    green_mult: c_ulong,
    blue_max: c_ulong,
    blue_mult: c_ulong,
    base_pixel: c_ulong,
    visualid: c_ulong,
    killid: c_ulong
}
extern "C" {
    fn foobar1(p: ptr ptr frotz) -> c_int;
}
fn foobar(stdcmap: ptr ptr frotz, count: ptr i32) -> i32 {
    var data: ptr frotz = null;
    var nitems: c_ulong = 0;
    var ncmaps: i32 = 0;
    var old_style: i32 = 0;
    var def_visual: c_ulong = 0;
    var cmaps: ptr frotz = null;
    if (foobar1((&data) as ptr ptr frotz) != 0) {
        return 0;
    }
    if (nitems < (10 as c_ulong)) {
        ncmaps = 1;
        if (nitems < (9 as c_ulong)) {
        }
    } else {
        ncmaps = (nitems / (10 as c_ulong)) as i32;
    }
    var map: ptr frotz = cmaps;
    var prop: ptr frotz = data;
    var i: i32 = ncmaps;
    while (i > 0) {
        unsafe {
            (*map).colormap = (*prop).colormap;
            (*map).red_max = (*prop).red_max;
            (*map).red_mult = (*prop).red_mult;
            (*map).green_max = (*prop).green_max;
            (*map).green_mult = (*prop).green_mult;
            (*map).blue_max = (*prop).blue_max;
            (*map).blue_mult = (*prop).blue_mult;
            (*map).base_pixel = (*prop).base_pixel;
            (*map).visualid = if (def_visual != (0 as c_ulong)) { def_visual } else { (*prop).visualid };
            (*map).killid = if (old_style != 0) { 0 } else { (*prop).killid };
            map = map + 1;
            prop = prop + 1;
            i -= 1;
        }
    }
    unsafe {
        *stdcmap = cmaps;
        *count = ncmaps;
    }
    return 0;
}
