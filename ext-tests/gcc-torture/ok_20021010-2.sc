// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021010-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: read-only struct globals become const; global_vramPtr is a var
// c-note: set to the C address 0xa000 via an integer-to-pointer cast made
// c-note: inside unsafe in main; pointer addition is inside unsafe; short
// c-note: fields convert to i32 explicitly.
use libc = cinclude("stdlib.h");
struct IOGBounds { minx: c_short, maxx: c_short, miny: c_short, maxy: c_short }
const expectedwidth: i32 = 50;
var global_vramPtr: ptr c_uint = null;
const global_bounds: IOGBounds = IOGBounds {
    minx: 100 as c_short,
    maxx: 150 as c_short,
    miny: 100 as c_short,
    maxy: 150 as c_short,
};
const global_saveRect: IOGBounds = IOGBounds {
    minx: 75 as c_short,
    maxx: 175 as c_short,
    miny: 75 as c_short,
    maxy: 175 as c_short,
};
fn main() -> i32 {
    var vramPtr: ptr c_uint = null;
    var width: i32 = 0;
    var saveRect: IOGBounds = global_saveRect;
    var bounds: IOGBounds = global_bounds;
    if (saveRect.minx < bounds.minx) {
        saveRect.minx = bounds.minx;
    }
    if (saveRect.maxx > bounds.maxx) {
        saveRect.maxx = bounds.maxx;
    }
    unsafe {
        global_vramPtr = 0xa000 as ptr c_uint;
        var off: isize = ((saveRect.miny as i32) - (bounds.miny as i32)) as isize;
        vramPtr = global_vramPtr + off;
    }
    width = (saveRect.maxx as i32) - (saveRect.minx as i32);
    if (width != expectedwidth) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
