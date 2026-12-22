// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35492.c
// tags: portable c89
// c-note: the do-while becomes while(true) with a break on done (repeated
// c-note: tail). Field reads through sk are sequenced through temps; the
// c-note: (1 << skc_state) & ~12 test is done in i32. wait is spelled
// c-note: waitv (uninitialised in C, only its address is taken).
extern "C" {
    fn prepare_to_wait(p: ptr void, q: ptr void, mode: i32) -> void;
    fn finish_wait(p: ptr void, q: ptr void) -> void;
    fn schedule_timeout(t: c_long) -> c_long;
}
struct sock { skc_state: c_uchar, sk_sleep: ptr void, sk_err: i32 }
fn sk_stream_wait_connect(sk: ptr sock, timeo_p: ptr c_long) -> void {
    var done: i32 = 0;
    var waitv: i32 = 0;
    while (true) {
        var state: i32 = 0;
        unsafe {
            state = (*sk).skc_state as i32;
        }
        if (((1 << state) & ~12) != 0) { return; }
        var sleepp: ptr void = null;
        unsafe {
            sleepp = (*sk).sk_sleep;
        }
        prepare_to_wait(sleepp, (&waitv) as ptr void, 1);
        var to: c_long = schedule_timeout(0);
        unsafe {
            *timeo_p = to;
        }
        var errv: i32 = 0;
        unsafe {
            errv = (*sk).sk_err;
        }
        done = if (errv == 0) { 1 } else { 0 };
        finish_wait(sleepp, (&waitv) as ptr void);
        if (done != 0) { break; }
    }
}
