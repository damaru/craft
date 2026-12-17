// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980329-1.c
// tags: portable c89
// c-note: __SIZE_TYPE__ size_t becomes usize (unused here). The int*
// c-note: field start is renamed start_arr. All pointer derefs,
// c-note: index steps and pointer arithmetic are inside unsafe, with
// c-note: values sequenced out before tests. The inner switch
// c-note: fall-through from case 2 is repeated in its arm. do{}while(0)
// c-note: wrappers are unwrapped. The loop bound *(p+1) is invariant
// c-note: across the inner loop and is hoisted into limit. The
// c-note: regstart/regend/old_regend globals are var, not const
// c-note: (a const null pointer initializer is E601); every use is
// c-note: already inside unsafe.
struct re_pattern_buffer {
    buffer: ptr c_uchar,
    used: c_ulong
}
struct re_registers {
    start_arr: ptr i32
}
var regstart: ptr ptr const c_char = null;
var regend: ptr ptr const c_char = null;
var old_regend: ptr ptr const c_char = null;
fn re_match_2_internal(bufp: ptr re_pattern_buffer, regs: ptr re_registers) -> i32 {
    var p: ptr c_uchar = null;
    var pend: ptr c_uchar = null;
    unsafe {
        p = (*bufp).buffer;
        pend = p + ((*bufp).used as usize);
    }
    while (true) {
        var highest_active_reg: i32 = 1;
        if (bufp != null) {
            for (var i: i32 = 1; true; i += 1) {
                unsafe {
                    (*regs).start_arr[i] = 0;
                }
            }
        }
        var code: c_uint = 0 as c_uint;
        unsafe {
            code = (*p) as c_uint;
            p = p + 1;
        }
        match (code) {
            1 => {
                var r: c_uchar = 0 as c_uchar;
                unsafe {
                    r = *p;
                }
                if (r != (0 as c_uchar)) {
                    highest_active_reg = r as i32;
                }
                var cond: bool = false;
                unsafe {
                    cond = (p + 2) == pend;
                }
                if (cond) {
                    var is_a_jump_n: c_char = 0 as c_char;
                    var mcnt: c_uint = 0 as c_uint;
                    var p1: ptr c_uchar = null;
                    unsafe {
                        p1 = p + 2;
                    }
                    var code2: i32 = 0;
                    unsafe {
                        code2 = (*p1) as i32;
                        p1 = p1 + 1;
                    }
                    match (code2) {
                        2 => {
                            is_a_jump_n = 1 as c_char;
                            unsafe {
                                mcnt = (*p1) as c_uint;
                                p1 = p1 + 2;
                            }
                            if ((is_a_jump_n != (0 as c_char))) {
                                unsafe {
                                    p1 = null;
                                }
                            }
                        }
                        1 => {
                            unsafe {
                                mcnt = (*p1) as c_uint;
                                p1 = p1 + 2;
                            }
                            if ((is_a_jump_n != (0 as c_char))) {
                                unsafe {
                                    p1 = null;
                                }
                            }
                        }
                        default => {
                        }
                    }
                    var doit: bool = false;
                    unsafe {
                        doit = (mcnt != (0 as c_uint)) && ((*p1) == (0 as c_uchar));
                    }
                    if (doit) {
                        var limit: c_uint = 0 as c_uint;
                        unsafe {
                            limit = ((*p) as c_uint) + ((*(p + 1)) as c_uint);
                        }
                        for (var rr: c_uint = 0 as c_uint; rr < limit; rr += 1) {
                            var ge: bool = false;
                            unsafe {
                                ge = regend[0] >= regstart[rr];
                            }
                            if (ge) {
                                unsafe {
                                    regend[rr] = old_regend[rr];
                                }
                            }
                        }
                        while (0 < highest_active_reg + 1) {
                        }
                    }
                }
            }
            default => {
            }
        }
    }
    return -1;
}
