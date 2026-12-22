// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001101.c
// tags: portable c89 needs-libc
// c-note: the 1-bit bit-field unchanging only holds 0/1, so it becomes a
// c-note: plain i32 field; typedef struc,*rtx becomes struct struc and
// c-note: type rtx = ptr struc. K&R params become typed params; thread and
// c-note: delay_list are var because they are assigned. Integer-to-pointer
// c-note: casts (rtx)7/(rtx)1, pointer tests against 0, pointer compares and
// c-note: the insn->unchanging store become (*insn).unchanging inside unsafe.
struct struc {
    unchanging: i32,
}
type rtx = ptr struc;
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn dummy(var a: ptr i32, var b: ptr ptr struc) -> rtx {
    unsafe {
        *a = 1;
        *b = 7 as ptr struc;
        return 1 as ptr struc;
    }
}
fn bogus(insn: rtx, var thread: rtx, var delay_list: rtx) -> void {
    var new_thread: rtx = null;
    var must_annul: i32 = 0;
    unsafe {
        delay_list = dummy((&must_annul) as ptr i32, (&new_thread) as ptr ptr struc);
        if (delay_list == null && new_thread != null) {
            thread = new_thread;
        }
        if (delay_list != null && must_annul != 0) {
            (*insn).unchanging = 1;
        }
        if (new_thread != thread) {
            abort();
        }
    }
}
fn main() -> i32 {
    var baz: struc = struc { unchanging: 0 };
    unsafe {
        bogus((&baz) as ptr struc, 7 as ptr struc, null);
    }
    exit(0);
    return 0;
}
