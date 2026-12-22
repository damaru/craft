// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010518-1.c
// tags: portable c89
// c-note: the forward struct rtx_def declaration is dropped (defined
// c-note: below, before use); the other incomplete C structs referenced
// c-note: only through pointers get a placeholder dummy field. Bit-fields
// c-note: become plain c_uint fields and the unnamed padding field is
// c-note: dropped. The rtx typedef-to-pointer uses ptr rtx_def directly,
// c-note: and fld is widened from [1] to [3]rtunion_def because fld[1]
// c-note: and fld[2] are read. HARD_REG_SET's size ((77+63)/64) is 2.
// c-note: Extern globals become zero-initialised var globals and the
// c-note: array sizes (2*10*3) are spelled 60. reload fields in/out are
// c-note: renamed in_p/out_p (in is reserved). The out ternary and the
// c-note: the unused secondary_*_icode fields are i32 (insn_code has no
// c-note: zero member, so reload is not Zeroable for the repeat init).
// c-note: post-decrement loop conditions are sequenced explicitly; all
// c-note: pointer dereferences and var-global accesses are in unsafe.
enum insn_code {
    CODE_FOR_extendqidi2 = 3,
    CODE_FOR_nothing = 870,
}
enum machine_mode {
    VOIDmode,
    MAX_MACHINE_MODE,
}
enum rtx_code {
    UNKNOWN,
    NIL,
    REG,
    LAST_AND_UNUSED_RTX_CODE = 256,
}
enum reload_type {
    RELOAD_FOR_INPUT,
    RELOAD_FOR_OUTPUT,
    RELOAD_FOR_INSN,
    RELOAD_FOR_INPUT_ADDRESS,
    RELOAD_FOR_INPADDR_ADDRESS,
    RELOAD_FOR_OUTPUT_ADDRESS,
    RELOAD_FOR_OUTADDR_ADDRESS,
    RELOAD_FOR_OPERAND_ADDRESS,
    RELOAD_FOR_OPADDR_ADDR,
    RELOAD_OTHER,
    RELOAD_FOR_OTHER_ADDRESS,
}
struct addr_diff_vec_flags {
    min_align: c_uint,
    base_after_vec: c_uint,
    min_after_vec: c_uint,
    max_after_vec: c_uint,
    min_after_base: c_uint,
    max_after_base: c_uint,
    offset_unsigned: c_uint,
    scale: c_uint,
}
struct rtvec_def {
    dummy_field: i32,
}
struct cselib_val_struct {
    dummy_field: i32,
}
struct bitmap_head_def {
    dummy_field: i32,
}
struct tree_node {
    dummy_field: i32,
}
struct basic_block_def {
    dummy_field: i32,
}
union rtunion_def {
    rtwint: c_longlong,
    rtint: i32,
    rtuint: c_uint,
    rtstr: ptr const c_char,
    rtx: ptr rtx_def,
    rtvec: ptr rtvec_def,
    rttype: machine_mode,
    rt_addr_diff_vec_flags: addr_diff_vec_flags,
    rt_cselib: ptr cselib_val_struct,
    rtbit: ptr bitmap_head_def,
    rttree: ptr tree_node,
    bb: ptr basic_block_def,
}
struct rtx_def {
    code: rtx_code,
    mode: machine_mode,
    jump: c_uint,
    call: c_uint,
    unchanging: c_uint,
    volatil: c_uint,
    in_struct: c_uint,
    used: c_uint,
    integrated: c_uint,
    frame_related: c_uint,
    fld: [3]rtunion_def,
}
struct reload {
    in_p: ptr rtx_def,
    out_p: ptr rtx_def,
    inmode: machine_mode,
    outmode: machine_mode,
    mode: machine_mode,
    nregs: c_uint,
    inc: i32,
    in_reg: ptr rtx_def,
    out_reg: ptr rtx_def,
    regno: i32,
    reg_rtx: ptr rtx_def,
    opnum: i32,
    secondary_in_reload: i32,
    secondary_out_reload: i32,
    secondary_in_icode: i32,
    secondary_out_icode: i32,
    when_needed: reload_type,
    optional: c_uint,
    nocombine: c_uint,
    secondary_p: c_uint,
    nongroup: c_uint,
}
struct insn_chain {
    insn: ptr rtx_def,
}
var n_reloads: i32 = 0;
var reload_order: [60]c_short = [0, ..];
var reload_spill_index: [60]i32 = [0, ..];
var rld: [60]reload = [reload { in_p: null }, ..];
var reg_last_reload_reg: ptr ptr rtx_def = null;
var reg_reloaded_valid: [2]c_ulonglong = [0, ..];
var reg_reloaded_dead: [2]c_ulonglong = [0, ..];
var reg_reloaded_died: [2]c_ulonglong = [0, ..];
var reg_is_output_reload: [2]c_ulonglong = [0, ..];
var mode_size: ptr c_uint = null;
var target_flags: i32 = 0;
fn emit_reload_insns(chain: ptr insn_chain) -> void {
    var insn: ptr rtx_def = null;
    unsafe {
        insn = (*chain).insn;
    }
    var following_insn: ptr rtx_def = null;
    var before_insn: ptr rtx_def = null;
    unsafe {
        following_insn = (*insn).fld[2].rtx;
        before_insn = (*insn).fld[1].rtx;
    }
    var j: i32 = 0;
    while true {
        var count: i32 = 0;
        unsafe {
            count = n_reloads;
        }
        if (!(j < count)) {
            break;
        }
        var r: i32 = 0;
        var spill: i32 = 0;
        unsafe {
            r = reload_order[j as usize] as i32;
            spill = reload_spill_index[r as usize];
        }
        var out_p: ptr rtx_def = null;
        unsafe {
            out_p = rld[r as usize].out_p;
            if ((*out_p).code != rtx_code.REG) {
                out_p = rld[r as usize].out_reg;
            }
        }
        var nregno: c_uint = 0;
        unsafe {
            nregno = (*out_p).fld[0].rtuint;
        }
        if (nregno >= (77 as c_uint)) {
            var src_reg: ptr rtx_def = null;
            var store_insn: ptr rtx_def = null;
            unsafe {
                var llr: ptr ptr rtx_def = reg_last_reload_reg;
                llr[nregno as usize] = null;
            }
            var src_ok: bool = false;
            unsafe {
                if (src_reg != null) {
                    if ((*src_reg).code == rtx_code.REG) {
                        src_ok = (*src_reg).fld[0].rtuint < (77 as c_uint);
                    }
                }
            }
            if (src_ok) {
                var src_regno: c_uint = 0;
                unsafe {
                    src_regno = (*src_reg).fld[0].rtuint;
                }
                var mode_idx: usize = 0;
                var tf: i32 = 0;
                unsafe {
                    mode_idx = (rld[r as usize].mode as i32) as usize;
                    tf = target_flags;
                }
                var nr: i32 = 0;
                if (src_regno >= (32 as c_uint) && src_regno <= (63 as c_uint)) {
                    var msz: c_uint = 0;
                    unsafe {
                        var msarr: ptr c_uint = mode_size;
                        msz = msarr[mode_idx];
                    }
                    nr = ((msz + 8 - 1) / 8) as i32;
                } else {
                    var msz2: c_uint = 0;
                    unsafe {
                        var msarr2: ptr c_uint = mode_size;
                        msz2 = msarr2[mode_idx];
                    }
                    var addv: c_uint = 4;
                    if ((tf & 32) != 0) {
                        addv = 8;
                    }
                    nr = ((msz2 + addv - 1) / addv) as i32;
                }
                var note_p: ptr rtx_def = null;
                while (nr > 0) {
                    nr -= 1;
                    var pos: c_uint = src_regno + (nr as c_uint);
                    var idx: usize = (pos / (64 as c_uint)) as usize;
                    var didx: usize = (src_regno / (64 as c_uint)) as usize;
                    var bit: c_ulonglong = (1 as c_ulonglong) << (pos % (64 as c_uint)) as c_ulonglong;
                    unsafe {
                        reg_reloaded_dead[idx] = reg_reloaded_dead[idx] & ~bit;
                        reg_reloaded_valid[idx] = reg_reloaded_valid[idx] | bit;
                        reg_is_output_reload[idx] = reg_is_output_reload[idx] | bit;
                        if (note_p != null) {
                            reg_reloaded_died[didx] = reg_reloaded_died[didx] | bit;
                        } else {
                            reg_reloaded_died[didx] = reg_reloaded_died[didx] & ~bit;
                        }
                    }
                }
                unsafe {
                    var llr2: ptr ptr rtx_def = reg_last_reload_reg;
                    llr2[nregno as usize] = src_reg;
                }
            }
        } else {
            var num_regs: i32 = 0;
            var omode_idx: usize = 0;
            var tf2: i32 = 0;
            unsafe {
                omode_idx = (((*rld[r as usize].out_p).mode) as i32) as usize;
                tf2 = target_flags;
            }
            if (nregno >= (32 as c_uint) && nregno <= (63 as c_uint)) {
                var msz3: c_uint = 0;
                unsafe {
                    var msarr3: ptr c_uint = mode_size;
                    msz3 = msarr3[omode_idx];
                }
                num_regs = ((msz3 + 8 - 1) / 8) as i32;
            } else {
                var msz4: c_uint = 0;
                unsafe {
                    var msarr4: ptr c_uint = mode_size;
                    msz4 = msarr4[omode_idx];
                }
                var addv2: c_uint = 4;
                if ((tf2 & 32) != 0) {
                    addv2 = 8;
                }
                num_regs = ((msz4 + addv2 - 1) / addv2) as i32;
            }
            while (num_regs > 0) {
                num_regs -= 1;
                unsafe {
                    var llr3: ptr ptr rtx_def = reg_last_reload_reg;
                    llr3[(nregno + (num_regs as c_uint)) as usize] = null;
                }
            }
        }
        j += 1;
    }
}