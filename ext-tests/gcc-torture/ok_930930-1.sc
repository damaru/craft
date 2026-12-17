// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930930-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __extension__ typedef __PTRDIFF_TYPE__ ptr_t becomes type
// c-note: ptr_t = isize; int-to-pointer casts, pointer arithmetic and
// c-note: ordering, and the *--mr_TR store (sequenced as decrement then
// c-note: store) are inside unsafe; goto out becomes break out of the
// c-note: infinite loop; the unused wm_* globals are kept as null vars.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type ptr_t = isize;
var wm_TR: ptr ptr_t = null;
var wm_HB: ptr ptr_t = null;
var wm_SPB: ptr ptr_t = null;
var mem: [100]ptr_t = [0, ..];
fn f(mr_TRp: ptr ptr_t, mr_SPBp: ptr ptr_t, mr_HBp: ptr ptr_t, reg1p: ptr ptr_t, reg2p: ptr ptr_t) -> void {
    var mr_TR: ptr ptr_t = mr_TRp;
    var mr_SPB: ptr ptr_t = mr_SPBp;
    var mr_HB: ptr ptr_t = mr_HBp;
    var reg1: ptr ptr_t = reg1p;
    var reg2: ptr ptr_t = reg2p;
    var x: ptr ptr_t = mr_TR;
    unsafe {
        while (true) {
            if (reg1 < reg2) {
                break;
            }
            var cur: ptr_t = *reg1;
            var curp: ptr ptr_t = cur as ptr ptr_t;
            if (curp < mr_HB && curp >= mr_SPB) {
                mr_TR = mr_TR - 1;
                *mr_TR = cur;
            }
            reg1 = reg1 - 1;
        }
        if (x != mr_TR) {
            abort();
        }
    }
}
fn main() -> i32 {
    unsafe {
        var base: ptr ptr_t = (&mem[0]) as ptr ptr_t;
        mem[99] = base as ptr_t;
        f(base + 100, base + 6, base + 8, base + 99, base + 99);
    }
    exit(0);
    return 0;
}
