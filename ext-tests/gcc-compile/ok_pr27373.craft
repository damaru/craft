// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27373.c
// tags: portable c99
// c-note: the local typedef float ty[1] becomes the type alias
// c-note: ty. The do-while loops run once (i becomes 2); spelled
// c-note: as while(true) with a break test inside unsafe, where
// c-note: (*tt)[i-1] is indexed. The inner block tt/i are renamed
// c-note: tt2/i2. routinep/failure are zero-initialized.
type ty = [1]f32;
struct atype {
    bg: [1]f32,
    cg: [1]f32,
    ant: bool
}
extern "C" {
    fn cp_assert(t: ptr bool, routinep: ptr f32, error: ptr i32, failure: ptr bool) -> void;
}
fn f(rng_stream: ptr ptr atype, error: ptr i32, u: f32) -> void {
    var rs: ptr atype = null;
    unsafe {
        rs = *rng_stream;
    }
    var t: bool = rs != null;
    var routinep: f32 = 0.0;
    var failure: bool = false;
    cp_assert((&t) as ptr bool, (&routinep) as ptr f32, error, (&failure) as ptr bool);
    if (!failure) {
        var i: i32 = 1;
        var tt: ptr ty = null;
        unsafe {
            tt = (&((*rs).bg)) as ptr ty;
            while (true) {
                (*tt)[((i - 1) as usize)] = u;
                i += 1;
                if (!(i > 1)) {
                    break;
                }
            }
        }
        var i2: i32 = 1;
        var tt2: ptr ty = null;
        unsafe {
            tt2 = (&((*rs).cg)) as ptr ty;
            while (true) {
                (*tt2)[((i2 - 1) as usize)] = u;
                i2 += 1;
                if (!(i2 > 1)) {
                    break;
                }
            }
        }
    }
}
