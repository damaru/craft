// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080910-1.c
// tags: portable c99 needs-libc
// c-note: the dg -fpermissive line is dropped (a harness option).
// c-note: register is dropped. The read-only scanner tables yy_ec/
// c-note: yy_accept/yy_base/yy_def/yy_chk are const globals. The
// c-note: extern yytext pointer and the other globals are var globals
// c-note: given storage; accesses to them are inside unsafe.
// c-note: addlit/yy_fatal_error/yy_get_previous_state/_IO_getc are
// c-note: implicit declarations in C and are declared extern "C" by
// c-note: their uses. The do-while is rewritten as while (true) with
// c-note: a break on yy_current_state == 154. goto yy_find_action is
// c-note: rewritten as continue in an inner dispatch while loop; the
// c-note: switch fall-through 24/25 -> 26 -> 53 and 26 -> 53 is
// c-note: repeated in each match arm (addlit twice then fatal for
// c-note: 24/25, once then fatal for 26). ++yy_c_buf_p is sequenced
// c-note: inside unsafe.
struct yy_buffer_state {
    yy_is_interactive: i32
}
const yy_ec: [256]i32 = [0, ..];
const yy_accept: [155]c_short = [0, ..];
const yy_base: [193]c_short = [0, ..];
const yy_def: [193]c_short = [0, ..];
const yy_chk: [738]c_short = [0, ..];
var yy_buffer_stack: ptr ptr yy_buffer_state = null;
var yy_n_chars: i32 = 0;
var orafce_sql_yyleng: i32 = 0;
var yy_c_buf_p: ptr c_uchar = null;
var orafce_sql_yytext: ptr c_char = null;
var yy_last_accepting_cpos: ptr c_uchar = null;
extern "C" {
    fn addlit(s: ptr c_char, n: i32) -> void;
    fn yy_fatal_error(s: ptr const c_char) -> void;
    fn yy_get_previous_state() -> i32;
    fn _IO_getc() -> i32;
}
fn orafce_sql_yylex(a: i32) -> i32 {
    var yy_current_state: i32 = 0;
    var yy_cp: ptr c_uchar = null;
    var yy_bp: ptr c_uchar = null;
    var yy_act: i32 = 0;
    var yy_c: c_char = 0;
    while (true) {
        while (true) {
            var cpv: c_uchar = 0;
            unsafe {
                cpv = *yy_cp;
            }
            yy_c = yy_ec[cpv as usize] as c_char;
            if (yy_accept[yy_current_state as usize] != (0 as c_short)) {
                unsafe {
                    yy_last_accepting_cpos = yy_cp;
                }
            }
            while (yy_chk[((yy_base[yy_current_state as usize] as i32) + (yy_c as i32)) as usize] != (yy_current_state as c_short)) {
                yy_current_state = yy_def[yy_current_state as usize] as i32;
            }
            if (yy_current_state == 154) {
                break;
            }
        }
        while (true) {
            yy_act = yy_accept[yy_current_state as usize] as i32;
            unsafe {
                *yy_cp = (0 as c_uchar);
            }
            match (yy_act) {
                2 => {
                    unsafe {
                        *yy_cp = (1 as c_uchar);
                    }
                    return 265;
                }
                24 | 25 => {
                    var txt: ptr c_char = null;
                    var leng: i32 = 0;
                    unsafe {
                        txt = orafce_sql_yytext;
                        leng = orafce_sql_yyleng;
                    }
                    addlit(txt, leng);
                    addlit(txt, leng);
                    yy_fatal_error("flex scanner jammed");
                }
                26 => {
                    var txt: ptr c_char = null;
                    var leng: i32 = 0;
                    unsafe {
                        txt = orafce_sql_yytext;
                        leng = orafce_sql_yyleng;
                    }
                    addlit(txt, leng);
                    yy_fatal_error("flex scanner jammed");
                }
                53 => {
                    yy_fatal_error("flex scanner jammed");
                }
                54 => {
                    var n: c_ulong = 0;
                    var inter: bool = false;
                    unsafe {
                        yy_c_buf_p = yy_c_buf_p + 1;
                        yy_cp = yy_c_buf_p;
                        inter = ((*yy_buffer_stack[0 as usize]).yy_is_interactive != 0);
                    }
                    if (inter) {
                        while (_IO_getc() != (0 - 1)) {
                            unsafe {
                                yy_n_chars = n as i32;
                            }
                            n += 1;
                        }
                    }
                    if (a == 0) {
                        yy_current_state = yy_get_previous_state();
                        continue;
                    }
                }
                default => {
                }
            }
            break;
        }
    }
}
