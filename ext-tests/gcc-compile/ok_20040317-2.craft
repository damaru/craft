// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040317-2.c
// tags: portable c89
// c-note: typedef chains spelled as struct/alias items; ScaleWidget
// c-note: is ptr ScaleRec. Field chains through pointers spelled
// c-note: (*sw).scale.table... inside unsafe; indexed loads sequenced
// c-note: into temps. Missing return at end of FindPixel added as
// c-note: return 0.
struct Table {
    x: ptr c_short,
    width: ptr c_ushort
}
struct ScalePart {
    table: Table
}
struct ScaleRec {
    scale: ScalePart
}
type ScaleWidget = ptr ScaleRec;
fn FindPixel(sw: ScaleWidget, x: c_short, y: c_short, img_x: ptr c_short, img_y: ptr c_short, img_pixel: ptr c_ulong) -> i32 {
    var ix: i32 = 0;
    var xp: ptr c_short = null;
    var xv: c_short = 0 as c_short;
    var wp: ptr c_ushort = null;
    var wv: c_ushort = 0 as c_ushort;
    unsafe {
        ix = (*img_x) as i32;
        xp = (*sw).scale.table.x;
        xv = *(xp + (ix as usize));
        wp = (*sw).scale.table.width;
        wv = *(wp + (ix as usize));
    }
    if (((xv as i32) + (wv as i32)) < (x as i32)) {
        unsafe {
            *img_x = (((*img_x) as i32) + 1) as c_short;
        }
        return FindPixel(sw, x, y, img_x, img_y, img_pixel);
    }
    return 0;
}
