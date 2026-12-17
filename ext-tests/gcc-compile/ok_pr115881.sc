// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr115881.c
// tags: portable c89
// c-note: typedef unsigned u32 is written as c_uint (u32 is a prelude
// c-note: alias name, E209). K&R declarations become named extern "C"
// c-note: declarations. sizeof(hdr) is sizeof(i32); *_data++ and
// c-note: _size-- are sequenced explicitly.
extern "C" {
    fn list_is_head() -> i32;
    fn tu102_acr_wpr_build_acr_0_0_0(p0: i32, p1: c_long, p2: c_uint) -> void;
}
fn tu102_acr_wpr_build() -> void {
    var offset: c_uint = 0;
    while (true) {
        var lh: i32 = list_is_head();
        if (lh == 0) {
            break;
        }
        var hdr: i32 = 0;
        var addr: c_uint = offset;
        var sz: c_uint = (sizeof(i32) as c_uint);
        var datap: ptr i32 = (&hdr) as ptr i32;
        while (true) {
            var cur: c_uint = sz;
            sz -= 1;
            if (cur == 0) {
                break;
            }
            var dv: i32 = 0;
            unsafe {
                dv = *datap;
                datap = datap + 1;
            }
            tu102_acr_wpr_build_acr_0_0_0(0, addr as c_long, dv as c_uint);
            addr += 4;
        }
        offset += (sizeof(i32) as c_uint);
    }
    tu102_acr_wpr_build_acr_0_0_0(0, offset as c_long, 0);
}
