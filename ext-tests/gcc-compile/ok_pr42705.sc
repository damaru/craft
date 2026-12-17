// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42705.c
// tags: portable c99
// c-note: the local named ptr is renamed ptr_v and the radeon_bo
// c-note: field ptr is renamed base (ptr is a SafeC type keyword).
// c-note: Uninitialised locals are zero-initialised; the switch with
// c-note: a single case becomes a match. Reads through rrb/bo and the
// c-note: final pointer arithmetic are inside unsafe.
type GLint = i32;
type GLubyte = c_uchar;
type uint32_t = c_uint;
struct radeon_bo {
    base: ptr void,
    flags: c_uint
}
struct radeon_renderbuffer {
    bo: ptr radeon_bo,
    cpp: c_uint,
    has_surface: i32
}
fn r600_1d_tile_helper(rrb: ptr const radeon_renderbuffer, x: GLint, y: GLint, is_depth: GLint, is_stencil: GLint) -> GLint {
    var element_bytes: GLint = 0;
    var num_samples: GLint = 1;
    var tile_width: GLint = 8;
    var tile_height: GLint = 8;
    var tile_thickness: GLint = 1;
    var tile_bytes: GLint = 0;
    var tiles_per_row: GLint = 0;
    var slice_offset: GLint = 0;
    var tile_row_index: GLint = 0;
    var tile_column_index: GLint = 0;
    var tile_offset: GLint = 0;
    var pixel_number: GLint = 0;
    var element_offset: GLint = 0;
    var offset: GLint = 0;
    unsafe {
        element_bytes = ((*rrb).cpp) as GLint;
    }
    tile_bytes = tile_width * tile_height * tile_thickness * element_bytes * num_samples;
    tile_column_index = x / tile_width;
    tile_offset = ((tile_row_index * tiles_per_row) + tile_column_index) * tile_bytes;
    if (is_depth != 0) {
    } else {
        var sample_offset: GLint = 0;
        match (element_bytes) {
            1 => {
                pixel_number = pixel_number | ((((x >> 0) & 1) << 0));
            }
            default => {
            }
        }
        element_offset = sample_offset + (pixel_number * element_bytes);
    }
    offset = slice_offset + tile_offset + element_offset;
    return offset;
}
fn r600_ptr_color(rrb: ptr const radeon_renderbuffer, x: GLint, y: GLint) -> ptr GLubyte {
    var ptr_v: ptr GLubyte = null;
    var hs: i32 = 0;
    var fl: c_uint = 0;
    unsafe {
        var bv: ptr void = (*((*rrb).bo)).base;
        ptr_v = bv as ptr GLubyte;
        hs = (*rrb).has_surface;
        fl = (*((*rrb).bo)).flags;
    }
    var mask: uint32_t = 3 as c_uint;
    var offset: GLint = 0;
    var cond: bool = (hs != 0) || ((fl & mask) == (0 as c_uint));
    if (cond) {
        offset = r600_1d_tile_helper(rrb, x, y, 0, 0);
    }
    unsafe {
        return ptr_v + (offset as usize);
    }
    return null;
}
