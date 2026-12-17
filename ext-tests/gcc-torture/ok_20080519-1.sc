// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080519-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes dropped. HARD_REG_SET spelled [2]c_ulong inline;
// c-note: parameter *this renamed (this_p) and copied to locals; the early
// c-note: return for n_uses < 1 becomes an if (n_uses >= 1) guard. Global array
// c-note: accesses and *p checks are in unsafe.
struct du_chain { next_use: ptr du_chain, cl: i32 }
var reg_class_contents: [2][2]c_ulong = [[0 as c_ulong, 0 as c_ulong], [0 as c_ulong, 0 as c_ulong]];
extern "C" {
    fn abort() -> void;
}
fn merge_overlapping_regs(p: ptr c_ulong) -> void {
    var pp: ptr c_ulong = p;
    unsafe {
        if (pp[0] != (0 as c_ulong - 1 as c_ulong) || pp[1] != (0 as c_ulong - 1 as c_ulong)) {
            abort();
        }
    }
    return;
}
fn regrename_optimize(this_p: ptr du_chain) -> void {
    var this_unavailable: [2]c_ulong = [0 as c_ulong, 0 as c_ulong];
    var last: ptr du_chain = this_p;
    var n_uses: i32 = 0;
    unsafe {
        while ((*last).next_use != null) {
            var cl: i32 = (*last).cl;
            var scan_fp: ptr c_ulong = (&reg_class_contents[cl as usize][0]) as ptr c_ulong;
            n_uses += 1;
            this_unavailable[0] = this_unavailable[0] | ~(scan_fp[0]);
            this_unavailable[1] = this_unavailable[1] | ~(scan_fp[1]);
            last = (*last).next_use;
        }
        if (n_uses >= 1) {
            var cl2: i32 = (*last).cl;
            var scan2: ptr c_ulong = (&reg_class_contents[cl2 as usize][0]) as ptr c_ulong;
            this_unavailable[0] = this_unavailable[0] | ~(scan2[0]);
            this_unavailable[1] = this_unavailable[1] | ~(scan2[1]);
            merge_overlapping_regs((&this_unavailable[0]) as ptr c_ulong);
        }
    }
    return;
}
fn main() -> i32 {
    var du1: du_chain = du_chain { next_use: null, cl: 0 };
    var du0: du_chain = du_chain { next_use: (&du1) as ptr du_chain, cl: 1 };
    unsafe {
        reg_class_contents[0][0] = 0 as c_ulong - 1 as c_ulong;
        reg_class_contents[0][1] = 0 as c_ulong - 1 as c_ulong;
        reg_class_contents[1][0] = 0 as c_ulong;
        reg_class_contents[1][1] = 0 as c_ulong;
    }
    regrename_optimize((&du0) as ptr du_chain);
    return 0;
}
