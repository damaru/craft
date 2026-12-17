// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030902-1.c
// tags: portable c99
// c-note: __SIZE_TYPE__ size_t becomes usize and reg_syntax_t a
// c-note: c_ulong alias; the K&R parameter is normalised; the
// c-note: switch fall-through and the goto to the jump case are
// c-note: rewritten as a state loop; the do{}while(0) body is
// c-note: unwrapped; the octal mask 0377 is 255; the enum cast of
// c-note: *p++ is sequenced as a read then a step and matched on
// c-note: i32 codes; the missing return becomes return 0.
type reg_syntax_t = c_ulong;
struct re_pattern_buffer {
    buffer: ptr c_uchar
}
enum re_opcode { jump, jump_n }
fn foo(bufp: ptr re_pattern_buffer) -> i32 {
    var mcnt: i32 = 0;
    var p: ptr c_uchar = null;
    unsafe {
        p = (*bufp).buffer;
    }
    var opcode: i32 = 0;
    unsafe {
        opcode = (*p) as i32;
        p = p + 1;
    }
    var state: i32 = opcode;
    while (true) {
        if (state == 0) {
            unsafe {
                mcnt = ((*p) & (255 as c_uchar)) as i32;
                p = p + 2;
                p = p + (mcnt as usize);
            }
            unsafe {
                mcnt = ((*(p + 2)) & (255 as c_uchar)) as i32;
            }
            if (mcnt == 0) {
                break;
            }
            state = 0;
        } else if (state == 1) {
            unsafe {
                mcnt = ((*(p + 2)) & (255 as c_uchar)) as i32;
            }
            if (mcnt == 0) {
                break;
            }
            state = 0;
        } else {
            break;
        }
    }
    return 0;
}
