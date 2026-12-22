// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950607-1.c
// tags: portable c89
// c-note: field access through cinfo/compptr/err is sequenced into
// c-note: locals inside unsafe; the for loop becomes a while loop
// c-note: whose condition (against num_components) is recomputed in
// c-note: unsafe each iteration. Pointer-to-later-type fields are
// c-note: kept in C declaration order.
struct jpeg_component_info {
    component_id: i32,
    component_index: i32,
    h_samp_factor: i32,
    v_samp_factor: i32
}
struct jpeg_common_struct {
    err: ptr jpeg_error_mgr
}
type j_common_ptr = ptr jpeg_common_struct;
type j_compress_ptr = ptr jpeg_compress_struct;
struct jpeg_compress_struct {
    err: ptr jpeg_error_mgr,
    num_components: i32,
    comp_info: ptr jpeg_component_info,
    max_h_samp_factor: i32,
    max_v_samp_factor: i32
}
struct jpeg_error_mgr {
    msg_code: i32
}
fn jinit_downsampler(cinfo: j_compress_ptr) -> void {
    var ci: i32 = 0;
    var compptr: ptr jpeg_component_info = null;
    unsafe {
        compptr = (*cinfo).comp_info;
    }
    while (true) {
        var cont: bool = false;
        unsafe {
            cont = ci < (*cinfo).num_components;
        }
        if (!cont) {
            break;
        }
        var hs: i32 = 0;
        var vs: i32 = 0;
        var maxh: i32 = 0;
        var maxv: i32 = 0;
        unsafe {
            hs = (*compptr).h_samp_factor;
            vs = (*compptr).v_samp_factor;
            maxh = (*cinfo).max_h_samp_factor;
            maxv = (*cinfo).max_v_samp_factor;
        }
        if ((hs == maxh) && (vs == maxv)) {
        } else if (((maxh % hs) == 0) && ((maxv % vs) == 0)) {
        } else {
            unsafe {
                (*((*cinfo).err)).msg_code = 0;
            }
        }
        ci += 1;
        unsafe {
            compptr = compptr + 1;
        }
    }
}
