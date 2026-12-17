// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920428-2.c
// tags: portable c89 gcc-ext needs-libc
// c-note: dg-require-effective-target indirect_calls line dropped;
// c-note: the struct function-pointer call is preserved. The large
// c-note: unused prototype dump (libm/stdio and GS APIs not called
// c-note: by the defined functions) is dropped: SafeC has no forward
// c-note: prototypes (E116), and only the externs actually called are
// c-note: declared. GS types referenced only through pointers get
// c-note: empty placeholder structs. Typedefs byte/floatp/fixed and
// c/u-long GS types become byte_t/floatp_t/fixed_t aliases and the
// c-note: c_ types. The memory_procs field free is renamed free_p
// c-note: (free is a prelude name). Casts between gs_matrix_fixed*
// c-note: and gs_matrix* (same prefix layout in C) are inside unsafe.
// c-note: *(long*)&float zero tests are rewritten as == 0.0 (the
// c-note: bit-reinterpretation test for zero, in gx_matrix_to_fixed_coeff
// c-note: and the itransform axis tests). Comma expressions are
// c-note: sequenced. frexp/ldexp are hand externs (not in the
// c-note: cinclude math table); const on pointer parameters is dropped.

type byte_t = c_uchar;
type floatp_t = f64;
type fixed_t = c_long;
type gx_color_index_t = c_ulong;
type gx_bitmap_id_t = c_ulong;
type gx_color_value_t = c_ushort;
type proc_alloc_t = (c_uint, c_uint, ptr const c_char) -> ptr c_char;
type proc_free_t = (ptr c_char, c_uint, c_uint, ptr const c_char) -> void;
struct gs_point {
    x: floatp_t,
    y: floatp_t,
}
struct gs_int_point {
    x: i32,
    y: i32,
}
struct gs_matrix {
    _xx: c_long,
    xx: f32,
    _xy: c_long,
    xy: f32,
    _yx: c_long,
    yx: f32,
    _yy: c_long,
    yy: f32,
    _tx: c_long,
    tx: f32,
    _ty: c_long,
    ty: f32,
}
struct gs_matrix_fixed {
    _xx: c_long,
    xx: f32,
    _xy: c_long,
    xy: f32,
    _yx: c_long,
    yx: f32,
    _yy: c_long,
    yy: f32,
    _tx: c_long,
    tx: f32,
    _ty: c_long,
    ty: f32,
    tx_fixed: fixed_t,
    ty_fixed: fixed_t,
}
struct fixed_coeff {
    xx: c_long,
    xy: c_long,
    yx: c_long,
    yy: c_long,
    skewed: i32,
    shift: i32,
    max_bits: i32,
    round: fixed_t,
}
struct gx_device_color_info_s {
    num_components: i32,
    depth: i32,
    max_gray: gx_color_value_t,
    max_rgb: gx_color_value_t,
    dither_gray: gx_color_value_t,
    dither_rgb: gx_color_value_t,
}
struct gx_bitmap_s {
    data: ptr byte_t,
    raster: i32,
    size: gs_int_point,
    id: gx_bitmap_id_t,
    rep_width: gx_color_value_t,
    rep_height: gx_color_value_t,
}
struct gs_prop_item_s { }
struct gx_device_procs_s {
    open_device: (ptr gx_device_s) -> i32,
    get_initial_matrix: (ptr gx_device_s, ptr gs_matrix) -> void,
    sync_output: (ptr gx_device_s) -> i32,
    output_page: (ptr gx_device_s, i32, i32) -> i32,
    close_device: (ptr gx_device_s) -> i32,
    map_rgb_color: (ptr gx_device_s, gx_color_value_t, gx_color_value_t, gx_color_value_t) -> gx_color_index_t,
    map_color_rgb: (ptr gx_device_s, gx_color_index_t, ptr gx_color_value_t) -> i32,
    fill_rectangle: (ptr gx_device_s, i32, i32, i32, i32, gx_color_index_t) -> i32,
    tile_rectangle: (ptr gx_device_s, ptr gx_bitmap_s, i32, i32, i32, i32, gx_color_index_t, gx_color_index_t) -> i32,
    copy_mono: (ptr gx_device_s, ptr c_uchar, i32, i32, gx_bitmap_id_t, i32, i32, i32, i32, gx_color_index_t, gx_color_index_t) -> i32,
    copy_color: (ptr gx_device_s, ptr c_uchar, i32, i32, gx_bitmap_id_t, i32, i32, i32, i32, gx_color_index_t) -> i32,
    draw_line: (ptr gx_device_s, i32, i32, i32, i32, gx_color_index_t) -> i32,
    get_bits: (ptr gx_device_s, i32, ptr c_uchar, c_uint, i32) -> i32,
    get_props: (ptr gx_device_s, ptr gs_prop_item_s) -> i32,
    put_props: (ptr gx_device_s, ptr gs_prop_item_s, i32) -> i32,
}
struct gx_device_s {
    params_size: i32,
    procs: ptr gx_device_procs_s,
    dname: ptr const c_char,
    width: i32,
    height: i32,
    x_pixels_per_inch: f32,
    y_pixels_per_inch: f32,
    l_margin: f32,
    b_margin: f32,
    r_margin: f32,
    t_margin: f32,
    color_info: gx_device_color_info_s,
    is_open: i32,
}
struct device_s {
    info: ptr gx_device_s,
    is_band_device: i32,
    white: gx_color_index_t,
    black: gx_color_index_t,
}
struct gx_path_s { }
struct gx_clip_path_s { }
struct line_params_s { }
struct halftone_params_s { }
struct gs_color_s { }
struct gx_device_color_s { }
struct gx_transfer_s { }
struct gs_font_s { }
struct gs_memory_procs_s {
    alloc: proc_alloc_t,
    free_p: proc_free_t,
}
struct gs_state_s {
    saved: ptr gs_state_s,
    memory_procs: gs_memory_procs_s,
    ctm: gs_matrix_fixed,
    ctm_inverse: gs_matrix,
    inverse_valid: i32,
    path: ptr gx_path_s,
    clip_path: ptr gx_clip_path_s,
    clip_rule: i32,
    line_params: ptr line_params_s,
    halftone: ptr halftone_params_s,
    ht_proc: (floatp_t, floatp_t) -> f32,
    ht_phase: gs_int_point,
    phase_mod: gs_int_point,
    color: ptr gs_color_s,
    dev_color: ptr gx_device_color_s,
    transfer: ptr gx_transfer_s,
    font: ptr gs_font_s,
    char_tm: gs_matrix,
    char_tm_valid: i32,
    in_cachedevice: byte_t,
    in_charpath: byte_t,
    level: i32,
    flatness: f32,
    stroke_adjust: i32,
    device: ptr device_s,
    device_is_shared: i32,
}
extern "C" {
    fn gs_matrix_invert(pm: ptr gs_matrix, prm: ptr gs_matrix) -> i32;
    fn gs_matrix_multiply(pm1: ptr gs_matrix, pm2: ptr gs_matrix, prm: ptr gs_matrix) -> i32;
    fn gs_matrix_rotate(pm: ptr gs_matrix, ang: floatp_t, prm: ptr gs_matrix) -> i32;
    fn gs_point_transform(x: floatp_t, y: floatp_t, pm: ptr gs_matrix, pt: ptr gs_point) -> i32;
    fn gs_distance_transform(x: floatp_t, y: floatp_t, pm: ptr gs_matrix, pt: ptr gs_point) -> i32;
    fn gs_point_transform_inverse(x: floatp_t, y: floatp_t, pm: ptr gs_matrix, pt: ptr gs_point) -> i32;
    fn gs_distance_transform_inverse(x: floatp_t, y: floatp_t, pm: ptr gs_matrix, pt: ptr gs_point) -> i32;
    fn frexp(x: f64, eptr: ptr c_int) -> f64;
    fn ldexp(x: f64, e: c_int) -> f64;
}

fn ctm_set_inverse(pgs: ptr gs_state_s) -> i32 {
    var prm: ptr gs_matrix = null;
    unsafe {
        prm = (&(*pgs).ctm_inverse) as ptr gs_matrix;
    }
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    var code: i32 = gs_matrix_invert(ctmp, prm);
    if (code < 0) {
        return code;
    }
    unsafe {
        (*pgs).inverse_valid = 1;
    }
    return 0;
}

fn gs_update_matrix_fixed(pmat: ptr gs_matrix_fixed) -> void {
    unsafe {
        var txv: f32 = (*pmat).tx;
        var tfix: fixed_t = (txv * (4096 as f32)) as fixed_t;
        (*pmat).tx_fixed = tfix;
        (*pmat).tx = (tfix as f32) * ((1.0 as f32) / (4096 as f32));
        var tyv: f32 = (*pmat).ty;
        var tfix2: fixed_t = (tyv * (4096 as f32)) as fixed_t;
        (*pmat).ty_fixed = tfix2;
        (*pmat).ty = (tfix2 as f32) * ((1.0 as f32) / (4096 as f32));
    }
}

fn gs_initmatrix(pgs: ptr gs_state_s) -> i32 {
    var dev: ptr gx_device_s = null;
    var gim: (ptr gx_device_s, ptr gs_matrix) -> void = null;
    unsafe {
        dev = (*(*pgs).device).info;
        gim = (*(*dev).procs).get_initial_matrix;
    }
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    gim(dev, ctmp);
    unsafe {
        var txv: f32 = (*pgs).ctm.tx;
        var tfix: fixed_t = (txv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.tx_fixed = tfix;
        (*pgs).ctm.tx = (tfix as f32) * ((1.0 as f32) / (4096 as f32));
        var tyv: f32 = (*pgs).ctm.ty;
        var tfix2: fixed_t = (tyv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.ty_fixed = tfix2;
        (*pgs).ctm.ty = (tfix2 as f32) * ((1.0 as f32) / (4096 as f32));
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 0;
    }
    return 0;
}

fn gs_defaultmatrix(pgs: ptr gs_state_s, pmat: ptr gs_matrix) -> i32 {
    var dev: ptr gx_device_s = null;
    var gim: (ptr gx_device_s, ptr gs_matrix) -> void = null;
    unsafe {
        dev = (*(*pgs).device).info;
        gim = (*(*dev).procs).get_initial_matrix;
    }
    gim(dev, pmat);
    return 0;
}

fn gs_currentmatrix(pgs: ptr gs_state_s, pmat: ptr gs_matrix) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    var src: gs_matrix = gs_matrix { _xx: 0, xx: 0.0, _xy: 0, xy: 0.0, _yx: 0, yx: 0.0, _yy: 0, yy: 0.0, _tx: 0, tx: 0.0, _ty: 0, ty: 0.0 };
    unsafe {
        src = *ctmp;
        (*pmat) = src;
    }
    return 0;
}

fn gs_setmatrix(pgs: ptr gs_state_s, pmat: ptr gs_matrix) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    unsafe {
        *ctmp = *pmat;
    }
    unsafe {
        var txv: f32 = (*pgs).ctm.tx;
        var tfix: fixed_t = (txv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.tx_fixed = tfix;
        (*pgs).ctm.tx = (tfix as f32) * ((1.0 as f32) / (4096 as f32));
        var tyv: f32 = (*pgs).ctm.ty;
        var tfix2: fixed_t = (tyv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.ty_fixed = tfix2;
        (*pgs).ctm.ty = (tfix2 as f32) * ((1.0 as f32) / (4096 as f32));
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 0;
    }
    return 0;
}

fn gs_translate(pgs: ptr gs_state_s, dx: floatp_t, dy: floatp_t) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    var pt: gs_point = gs_point { x: 0.0, y: 0.0 };
    var code: i32 = gs_distance_transform(dx, dy, ctmp, (&pt) as ptr gs_point);
    if (code < 0) {
        return code;
    }
    unsafe {
        (*pgs).ctm.tx = (*pgs).ctm.tx + (pt.x as f32);
        (*pgs).ctm.ty = (*pgs).ctm.ty + (pt.y as f32);
    }
    unsafe {
        var txv: f32 = (*pgs).ctm.tx;
        var tfix: fixed_t = (txv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.tx_fixed = tfix;
        (*pgs).ctm.tx = (tfix as f32) * ((1.0 as f32) / (4096 as f32));
        var tyv: f32 = (*pgs).ctm.ty;
        var tfix2: fixed_t = (tyv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.ty_fixed = tfix2;
        (*pgs).ctm.ty = (tfix2 as f32) * ((1.0 as f32) / (4096 as f32));
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 0;
    }
    return 0;
}

fn gs_scale(pgs: ptr gs_state_s, sx: floatp_t, sy: floatp_t) -> i32 {
    unsafe {
        (*pgs).ctm.xx = (*pgs).ctm.xx * (sx as f32);
        (*pgs).ctm.xy = (*pgs).ctm.xy * (sx as f32);
        (*pgs).ctm.yx = (*pgs).ctm.yx * (sy as f32);
        (*pgs).ctm.yy = (*pgs).ctm.yy * (sy as f32);
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 0;
    }
    return 0;
}

fn gs_rotate(pgs: ptr gs_state_s, ang: floatp_t) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    var code: i32 = gs_matrix_rotate(ctmp, ang, ctmp);
    unsafe {
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 0;
    }
    return code;
}

fn gs_concat(pgs: ptr gs_state_s, pmat: ptr gs_matrix) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    var code: i32 = gs_matrix_multiply(pmat, ctmp, ctmp);
    unsafe {
        var txv: f32 = (*pgs).ctm.tx;
        var tfix: fixed_t = (txv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.tx_fixed = tfix;
        (*pgs).ctm.tx = (tfix as f32) * ((1.0 as f32) / (4096 as f32));
        var tyv: f32 = (*pgs).ctm.ty;
        var tfix2: fixed_t = (tyv * (4096 as f32)) as fixed_t;
        (*pgs).ctm.ty_fixed = tfix2;
        (*pgs).ctm.ty = (tfix2 as f32) * ((1.0 as f32) / (4096 as f32));
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 0;
    }
    return code;
}

fn gs_transform(pgs: ptr gs_state_s, x: floatp_t, y: floatp_t, pt: ptr gs_point) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    return gs_point_transform(x, y, ctmp, pt);
}

fn gs_dtransform(pgs: ptr gs_state_s, x: floatp_t, y: floatp_t, pt: ptr gs_point) -> i32 {
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    return gs_distance_transform(x, y, ctmp, pt);
}

fn gs_itransform(pgs: ptr gs_state_s, x: floatp_t, y: floatp_t, pt: ptr gs_point) -> i32 {
    var isaxis: bool = false;
    unsafe {
        isaxis = ((*pgs).ctm.xy == (0.0 as f32)) && ((*pgs).ctm.yx == (0.0 as f32));
    }
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    if (isaxis) {
        return gs_point_transform_inverse(x, y, ctmp, pt);
    }
    var valid: i32 = 0;
    unsafe {
        valid = (*pgs).inverse_valid;
    }
    if (valid == 0) {
        var code: i32 = ctm_set_inverse(pgs);
        if (code < 0) {
            return code;
        }
    }
    var prm: ptr gs_matrix = null;
    unsafe {
        prm = (&(*pgs).ctm_inverse) as ptr gs_matrix;
    }
    return gs_point_transform(x, y, prm, pt);
}

fn gs_idtransform(pgs: ptr gs_state_s, x: floatp_t, y: floatp_t, pt: ptr gs_point) -> i32 {
    var isaxis: bool = false;
    unsafe {
        isaxis = ((*pgs).ctm.xy == (0.0 as f32)) && ((*pgs).ctm.yx == (0.0 as f32));
    }
    var ctmp: ptr gs_matrix = null;
    unsafe {
        ctmp = ((&(*pgs).ctm) as ptr gs_matrix_fixed) as ptr gs_matrix;
    }
    if (isaxis) {
        return gs_distance_transform_inverse(x, y, ctmp, pt);
    }
    var valid: i32 = 0;
    unsafe {
        valid = (*pgs).inverse_valid;
    }
    if (valid == 0) {
        var code: i32 = ctm_set_inverse(pgs);
        if (code < 0) {
            return code;
        }
    }
    var prm: ptr gs_matrix = null;
    unsafe {
        prm = (&(*pgs).ctm_inverse) as ptr gs_matrix;
    }
    return gs_distance_transform(x, y, prm, pt);
}

fn gs_translate_to_fixed(pgs: ptr gs_state_s, px: fixed_t, py: fixed_t) -> i32 {
    unsafe {
        (*pgs).ctm.tx_fixed = px;
        (*pgs).ctm.tx = (px as f32) * ((1.0 as f32) / (4096 as f32));
        (*pgs).ctm.ty_fixed = py;
        (*pgs).ctm.ty = (py as f32) * ((1.0 as f32) / (4096 as f32));
        (*pgs).inverse_valid = 0;
        (*pgs).char_tm_valid = 1;
    }
    return 0;
}

fn gx_matrix_to_fixed_coeff(pmat: ptr gs_matrix, pfc: ptr fixed_coeff, max_bits: i32) -> i32 {
    var ctm: gs_matrix = gs_matrix { _xx: 0, xx: 0.0, _xy: 0, xy: 0.0, _yx: 0, yx: 0.0, _yy: 0, yy: 0.0, _tx: 0, tx: 0.0, _ty: 0, ty: 0.0 };
    unsafe {
        ctm = *pmat;
    }
    var scale: c_int = (0 - 10000) as c_int;
    var expt: c_int = 0;
    var shift: c_int = 0;
    unsafe {
        (*pfc).skewed = 0;
    }
    if (ctm.xx != (0.0 as f32)) {
        frexp(ctm.xx as f64, (&scale) as ptr c_int);
    }
    if (ctm.xy != (0.0 as f32)) {
        frexp(ctm.xy as f64, (&expt) as ptr c_int);
        if (expt > scale) {
            scale = expt;
        }
        unsafe {
            (*pfc).skewed = 1;
        }
    }
    if (ctm.yx != (0.0 as f32)) {
        frexp(ctm.yx as f64, (&expt) as ptr c_int);
        if (expt > scale) {
            scale = expt;
        }
        unsafe {
            (*pfc).skewed = 1;
        }
    }
    if (ctm.yy != (0.0 as f32)) {
        frexp(ctm.yy as f64, (&expt) as ptr c_int);
        if (expt > scale) {
            scale = expt;
        }
    }
    var sz: c_int = sizeof(c_long) as c_int;
    scale = sz * 8 - 1 - (max_bits as c_int) - scale;
    shift = scale - 12;
    if (shift > 0) {
        unsafe {
            (*pfc).shift = shift as i32;
            (*pfc).round = (1 as c_long) << ((shift - 1) as c_long);
        }
    } else {
        unsafe {
            (*pfc).shift = 0;
            (*pfc).round = 0;
        }
        scale = scale - shift;
    }
    if (ctm.xx == (0.0 as f32)) {
        unsafe {
            (*pfc).xx = 0;
        }
    } else {
        unsafe {
            (*pfc).xx = ldexp(ctm.xx as f64, scale) as c_long;
        }
    }
    if (ctm.yy == (0.0 as f32)) {
        unsafe {
            (*pfc).yy = 0;
        }
    } else {
        unsafe {
            (*pfc).yy = ldexp(ctm.yy as f64, scale) as c_long;
        }
    }
    var sk: i32 = 0;
    unsafe {
        sk = (*pfc).skewed;
    }
    if (sk != 0) {
        if (ctm.xy == (0.0 as f32)) {
            unsafe {
                (*pfc).xy = 0;
            }
        } else {
            unsafe {
                (*pfc).xy = ldexp(ctm.xy as f64, scale) as c_long;
            }
        }
        if (ctm.yx == (0.0 as f32)) {
            unsafe {
                (*pfc).yx = 0;
            }
        } else {
            unsafe {
                (*pfc).yx = ldexp(ctm.yx as f64, scale) as c_long;
            }
        }
    } else {
        unsafe {
            (*pfc).xy = 0;
            (*pfc).yx = 0;
        }
    }
    unsafe {
        (*pfc).max_bits = max_bits;
    }
    return 0;
}
