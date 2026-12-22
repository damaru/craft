// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34091.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the dg lines are dropped. The forward struct gl_texture_image
// c-note: is ordered so the image struct carries the FetchTexelc function
// c-note: pointer (spelled inline in the field). Two-dimensional array
// c-note: parameters (texcoords[][4], rgba[][4], lambda[]) decay to flat
// c-note: ptr const GLfloat / ptr GLchan and rows are base + i*4. The
// c-note: implicit-int lerp_2d returns i32 (its float result truncated as
// c-note: in C). Uninitialised locals are spelled 0. The Duff-device
// c-note: case labels inside the nested if in sample_lambda_2d are
// c-note: flattened into explicit match arms for 0x2600 (with the repeat
// c-note: test), MESA_FORMAT_RGB and MESA_FORMAT_RGBA. The fall-off-the-
// c-note: end return of _swrast_choose_texture_sample_func is null.
type GLenum = c_uint;
type GLboolean = c_uchar;
type GLint = i32;
type GLushort = c_ushort;
type GLuint = c_uint;
type GLfloat = f32;
type GLchan = c_ushort;
struct gl_texture_image_s { _BaseFormat: GLenum, _IsPowerOfTwo: GLboolean, FetchTexelc: (ptr gl_texture_image_s, GLint, GLint, GLint, ptr GLchan) -> void }
struct gl_texture_format { }
struct gl_texture_object_s { Target: GLenum, WrapS: GLenum, MinFilter: GLenum, MagFilter: GLenum, BaseLevel: GLint, _MaxLevel: GLint, Image: [6][12]ptr gl_texture_image_s }
struct gl_texture_context_s { }
type GLcontext = gl_texture_context_s;
enum _format { MESA_FORMAT_RGBA_DXT3, MESA_FORMAT_RGBA_DXT5, MESA_FORMAT_RGBA, MESA_FORMAT_RGB, MESA_FORMAT_ALPHA, MESA_FORMAT_LUMINANCE }
type texture_sample_func = (ptr GLcontext, ptr const gl_texture_object_s, GLuint, ptr const GLfloat, ptr const GLfloat, ptr GLchan) -> void;
extern "C" {
    fn linear_mipmap_level(tobj: ptr const gl_texture_object_s, lam: GLfloat) -> GLint;
    fn ifloor(x: GLfloat) -> GLint;
    fn sample_2d_nearest(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, img: ptr const gl_texture_image_s, texcoord: ptr const GLfloat, rgba: ptr GLchan) -> void;
    fn compute_min_mag_ranges(tobj: ptr const gl_texture_object_s, n: GLuint, lam: ptr const GLfloat, min_start: ptr GLuint, min_end: ptr GLuint, mag_start: ptr GLuint, mag_end: ptr GLuint) -> void;
    fn opt_sample_rgb_2d(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, m: GLuint, texcoords: ptr const GLfloat, p0: ptr void, rgba: ptr GLchan) -> void;
    fn opt_sample_rgba_2d(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, m: GLuint, texcoords: ptr const GLfloat, p0: ptr void, rgba: ptr GLchan) -> void;
    fn sample_nearest_2d(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, m: GLuint, texcoords: ptr const GLfloat, p0: ptr void, rgba: ptr GLchan) -> void;
}
fn lerp_2d(a: GLfloat, b: GLfloat, v00: GLfloat, v10: GLfloat, v01: GLfloat, v11: GLfloat) -> i32 {
    const temp0: GLfloat = v00 + a * (v10 - v00);
    const temp1: GLfloat = v01 + a * (v11 - v01);
    return (temp0 + b * (temp1 - temp0)) as i32;
}
fn lerp_rgba(result: ptr GLchan, t: GLfloat, a: ptr const GLchan, b: ptr const GLchan) -> void {
    unsafe {
        result[0 as usize] = (((a[0 as usize] as GLfloat) + (t * ((b[0 as usize] as GLfloat) - (a[0 as usize] as GLfloat)))) + 0.5) as GLchan;
        result[1 as usize] = (((a[1 as usize] as GLfloat) + (t * ((b[1 as usize] as GLfloat) - (a[1 as usize] as GLfloat)))) + 0.5) as GLchan;
        result[2 as usize] = (((a[2 as usize] as GLfloat) + (t * ((b[2 as usize] as GLfloat) - (a[2 as usize] as GLfloat)))) + 0.5) as GLchan;
    }
}
fn lerp_rgba_2d(result: ptr GLchan, a: GLfloat, b: GLfloat, t00: ptr const GLchan, t10: ptr const GLchan, t01: ptr const GLchan, t11: ptr const GLchan) -> void {
    unsafe {
        result[0 as usize] = ((lerp_2d(a, b, t00[0 as usize] as GLfloat, t10[0 as usize] as GLfloat, t01[0 as usize] as GLfloat, t11[0 as usize] as GLfloat) as GLfloat) + 0.5) as GLchan;
        result[1 as usize] = ((lerp_2d(a, b, t00[1 as usize] as GLfloat, t10[1 as usize] as GLfloat, t01[1 as usize] as GLfloat, t11[1 as usize] as GLfloat) as GLfloat) + 0.5) as GLchan;
        result[2 as usize] = ((lerp_2d(a, b, t00[2 as usize] as GLfloat, t10[2 as usize] as GLfloat, t01[2 as usize] as GLfloat, t11[2 as usize] as GLfloat) as GLfloat) + 0.5) as GLchan;
    }
}
fn sample_2d_linear_repeat(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, img: ptr const gl_texture_image_s, texcoord: ptr const GLfloat, rgba: ptr GLchan) -> void {
    var i0: GLint = 0;
    var j0: GLint = 0;
    var i1: GLint = 0;
    var j1: GLint = 0;
    var a: GLfloat = 0.0;
    var b: GLfloat = 0.0;
    var t00: [4]GLchan = [0, ..];
    var t10: [4]GLchan = [0, ..];
    var t01: [4]GLchan = [0, ..];
    var t11: [4]GLchan = [0, ..];
    unsafe {
        var fp: (ptr gl_texture_image_s, GLint, GLint, GLint, ptr GLchan) -> void = (*img).FetchTexelc;
        fp(img as ptr gl_texture_image_s, i1, j1, 0, (&t11[0]) as ptr GLchan);
    }
    lerp_rgba_2d(rgba, a, b, (&t00[0]) as ptr const GLchan, (&t10[0]) as ptr const GLchan, (&t01[0]) as ptr const GLchan, (&t11[0]) as ptr const GLchan);
}
fn sample_2d_nearest_mipmap_linear(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, n: GLuint, texcoord: ptr const GLfloat, lam: ptr const GLfloat, rgba: ptr GLchan) -> void {
    var i: GLuint = 0;
    var lam_i: GLfloat = 0.0;
    var lvl: GLint = 0;
    var t0: [4]GLchan = [0, ..];
    var t1: [4]GLchan = [0, ..];
    unsafe {
        lam_i = lam[i as usize];
    }
    lvl = linear_mipmap_level(tobj, lam_i);
    unsafe {
        var imgx: ptr const gl_texture_image_s = (*tobj).Image[0 as usize][(*tobj)._MaxLevel as usize];
        var tc_row: ptr const GLfloat = texcoord + (i as usize) * 4;
        var rgba_row: ptr GLchan = rgba + (i as usize) * 4;
        sample_2d_nearest(ctx, tobj, imgx, tc_row, rgba_row);
        var img0: ptr const gl_texture_image_s = (*tobj).Image[0 as usize][lvl as usize];
        var lvl1: GLint = lvl + 1;
        var img1: ptr const gl_texture_image_s = (*tobj).Image[0 as usize][lvl1 as usize];
        sample_2d_nearest(ctx, tobj, img0, tc_row, (&t0[0]) as ptr GLchan);
        sample_2d_nearest(ctx, tobj, img1, tc_row, (&t1[0]) as ptr GLchan);
    }
}
fn sample_2d_linear_mipmap_linear_repeat(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, n: GLuint, texcoord: ptr const GLfloat, lam: ptr const GLfloat, rgba: ptr GLchan) -> void {
    for (var i: GLuint = 0; i < n; i += 1) {
        var lam_i: GLfloat = 0.0;
        var lvl: GLint = 0;
        var maxlvl: GLint = 0;
        unsafe {
            lam_i = lam[i as usize];
            maxlvl = (*tobj)._MaxLevel;
        }
        lvl = linear_mipmap_level(tobj, lam_i);
        if (lvl >= maxlvl) {
            var t0: [4]GLchan = [0, ..];
            var t1: [4]GLchan = [0, ..];
            var floori: GLint = ifloor(lam_i);
            var f: GLfloat = lam_i - (floori as GLfloat);
            unsafe {
                var img0: ptr const gl_texture_image_s = (*tobj).Image[0 as usize][lvl as usize];
                var lvl1: GLint = lvl + 1;
                var img1: ptr const gl_texture_image_s = (*tobj).Image[0 as usize][lvl1 as usize];
                var tc_row: ptr const GLfloat = texcoord + (i as usize) * 4;
                sample_2d_linear_repeat(ctx, tobj, img0, tc_row, (&t0[0]) as ptr GLchan);
                sample_2d_linear_repeat(ctx, tobj, img1, tc_row, (&t1[0]) as ptr GLchan);
            }
            var rgba_row: ptr GLchan = null;
            unsafe {
                rgba_row = rgba + (i as usize) * 4;
            }
            lerp_rgba(rgba_row, f, (&t0[0]) as ptr const GLchan, (&t1[0]) as ptr const GLchan);
        }
    }
}
fn sample_lambda_2d(ctx: ptr GLcontext, tobj: ptr const gl_texture_object_s, n: GLuint, texcoords: ptr const GLfloat, lam: ptr const GLfloat, rgba: ptr GLchan) -> void {
    var timg: ptr const gl_texture_image_s = null;
    var repeat_pot: bool = false;
    var min_filter: GLenum = 0;
    var mag_filter: GLenum = 0;
    var min_start: GLuint = 0;
    var min_end: GLuint = 0;
    var mag_start: GLuint = 0;
    var mag_end: GLuint = 0;
    unsafe {
        timg = (*tobj).Image[0 as usize][(*tobj).BaseLevel as usize];
        repeat_pot = ((*tobj).WrapS == 0x2901) && (((*timg)._BaseFormat != 0x1900) && ((*timg)._IsPowerOfTwo != 0));
        min_filter = (*tobj).MinFilter;
        mag_filter = (*tobj).MagFilter;
    }
    compute_min_mag_ranges(tobj, n, lam, (&min_start) as ptr GLuint, (&min_end) as ptr GLuint, (&mag_start) as ptr GLuint, (&mag_end) as ptr GLuint);
    if (min_start < min_end) {
        var mm: GLuint = min_end - min_start;
        var tc_min: ptr const GLfloat = null;
        var rgba_min: ptr GLchan = null;
        var lam_min: ptr const GLfloat = null;
        var tc_mag: ptr const GLfloat = null;
        var rgba_mag: ptr GLchan = null;
        unsafe {
            tc_min = texcoords + (min_start as usize) * 4;
            rgba_min = rgba + (min_start as usize) * 4;
            lam_min = lam + (min_start as usize);
            tc_mag = texcoords + (mag_start as usize) * 4;
            rgba_mag = rgba + (mag_start as usize) * 4;
        }
        match (min_filter) {
            0x2600 => {
                if (repeat_pot) {
                    opt_sample_rgb_2d(ctx, tobj, mm, tc_min, null, rgba_min);
                    opt_sample_rgba_2d(ctx, tobj, mm, tc_min, null, rgba_min);
                }
                sample_nearest_2d(ctx, tobj, mm, tc_min, null, rgba_min);
            }
            3 => {
                opt_sample_rgb_2d(ctx, tobj, mm, tc_min, null, rgba_min);
                opt_sample_rgba_2d(ctx, tobj, mm, tc_min, null, rgba_min);
                sample_nearest_2d(ctx, tobj, mm, tc_min, null, rgba_min);
            }
            2 => {
                opt_sample_rgba_2d(ctx, tobj, mm, tc_min, null, rgba_min);
                sample_nearest_2d(ctx, tobj, mm, tc_min, null, rgba_min);
            }
            0x2703 => {
                if (repeat_pot) {
                    sample_2d_linear_mipmap_linear_repeat(ctx, tobj, mm, tc_min, lam_min, rgba_min);
                }
            }
            default => { }
        }
        match (mag_filter) {
            3 => {
                opt_sample_rgb_2d(ctx, tobj, mm, tc_mag, null, rgba_mag);
                opt_sample_rgba_2d(ctx, tobj, mm, tc_mag, null, rgba_mag);
                sample_nearest_2d(ctx, tobj, mm, tc_mag, null, rgba_mag);
            }
            default => { }
        }
    }
}
fn _swrast_choose_texture_sample_func(t: ptr const gl_texture_object_s) -> texture_sample_func {
    var target: GLenum = 0;
    unsafe {
        target = (*t).Target;
    }
    match (target) {
        0x0DE0 => { return sample_lambda_2d; }
        default => { }
    }
    return null;
}
