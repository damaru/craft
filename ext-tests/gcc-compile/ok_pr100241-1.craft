// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr100241-1.c
// tags: portable c99 gcc-ext
// c-note: the dg visibility/PIC options are dropped (harness
// c-note: options). The extern char globals are given storage as
// c-note: var globals (extern data declarations are E114); every
// c-note: access to them and to the accumulate global is sequenced
// c-note: inside unsafe, and the visitor function pointer is read
// c-note: into a local before the call. The prototypes are dropped
// c-note: and the three functions are reordered foreach, encode,
// c-note: first so each callee is defined before its caller
// c-note: (forward declarations are E116/E201). The visitor
// c-note: typedef void f() (unspecified parameters in C) becomes
// c-note: (ptr void) -> void, matching its call with arg. The
// c-note: chained += on
// c-note: the accumulate fields is sequenced (the sr_coded_error
// c-note: update happens before coded_error adds it).
type visitor_t = (ptr void) -> void;
struct FIRSTPASS_DATA {
    coded_error: c_long,
    sr_coded_error: c_long,
    frame_noise_energy: c_long,
    intra_error: c_long
}
struct TileDataEnc {
    fp_data: FIRSTPASS_DATA
}
var num_4x4_blocks_high_lookup: c_char = 0;
var num_4x4_blocks_wide_lookup: c_char = 0;
var vp9_foreach_transformed_block_in_plane_xd_0_0_0: c_char = 0;
var vp9_first_pass_encode_tile_mb_row_cpi_0: i32 = 0;
var vp9_first_pass_encode_tile_mb_row_tile_data_0_0: i32 = 0;
var vp9_encode_sby_pass1_x: i32 = 0;
var vp9_foreach_transformed_block_in_plane_visit: visitor_t = null;
var accumulate_fp_mb_row_stat_this_tile: TileDataEnc = TileDataEnc { fp_data: FIRSTPASS_DATA { coded_error: 0, sr_coded_error: 0, frame_noise_energy: 0, intra_error: 0 } };
fn vp9_foreach_transformed_block_in_plane(arg: ptr void) -> void {
    var max_blocks_wide: i32 = 0;
    unsafe {
        max_blocks_wide = num_4x4_blocks_wide_lookup as i32;
    }
    while (true) {
        var hv: c_char = 0;
        unsafe {
            hv = num_4x4_blocks_high_lookup;
        }
        if (hv == (0 as c_char)) {
            break;
        }
        var c: i32 = 0;
        while (c < max_blocks_wide) {
            var vis: visitor_t = null;
            unsafe {
                vis = vp9_foreach_transformed_block_in_plane_visit;
            }
            vis(arg);
            var xdv: i32 = 0;
            unsafe {
                xdv = vp9_foreach_transformed_block_in_plane_xd_0_0_0 as i32;
            }
            c += xdv;
        }
    }
}
fn vp9_encode_sby_pass1() -> void {
    var xp: ptr void = null;
    unsafe {
        xp = (&vp9_encode_sby_pass1_x) as ptr void;
    }
    vp9_foreach_transformed_block_in_plane(xp);
}
fn vp9_first_pass_encode_tile_mb_row(fp_acc_data: ptr FIRSTPASS_DATA) -> void {
    var mb_col_end: i32 = 0;
    unsafe {
        mb_col_end = vp9_first_pass_encode_tile_mb_row_tile_data_0_0;
    }
    while (mb_col_end != 0) {
        vp9_encode_sby_pass1();
        var cpiv: i32 = 0;
        unsafe {
            cpiv = vp9_first_pass_encode_tile_mb_row_cpi_0;
        }
        if (cpiv != 0) {
            var __trans_tmp_1: FIRSTPASS_DATA = FIRSTPASS_DATA { coded_error: 0, sr_coded_error: 0, frame_noise_energy: 0, intra_error: 0 };
            unsafe {
                __trans_tmp_1 = *fp_acc_data;
                accumulate_fp_mb_row_stat_this_tile.fp_data.sr_coded_error = accumulate_fp_mb_row_stat_this_tile.fp_data.sr_coded_error + __trans_tmp_1.sr_coded_error;
                accumulate_fp_mb_row_stat_this_tile.fp_data.coded_error = accumulate_fp_mb_row_stat_this_tile.fp_data.coded_error + accumulate_fp_mb_row_stat_this_tile.fp_data.sr_coded_error;
                accumulate_fp_mb_row_stat_this_tile.fp_data.frame_noise_energy = accumulate_fp_mb_row_stat_this_tile.fp_data.frame_noise_energy + __trans_tmp_1.frame_noise_energy;
                accumulate_fp_mb_row_stat_this_tile.fp_data.intra_error = accumulate_fp_mb_row_stat_this_tile.fp_data.intra_error + __trans_tmp_1.intra_error;
            }
        }
    }
}
