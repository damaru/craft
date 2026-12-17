// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33855.c
// tags: portable c99 gcc-ext
// c-note: _Complex long double is spelled as a (re, im) pair of f64
// c-note: (long double maps to f64, and the complex pair is the batch-08
// c-note: representation). The constants t*1.0fj and 0.0fj become the
// c-note: pairs (0, t) and (0, 0). cabsl takes and the pair by value.
struct cld_pair { re: f64, im: f64 }
struct vsorc_s { nsant: i32, nvqd: i32, vqd: ptr cld_pair }
type vsorc_t = vsorc_s;
var vsorc: vsorc_t = vsorc_s { nsant: 0, nvqd: 0, vqd: null };
extern "C" {
    fn cabsl(z: cld_pair) -> f64;
}
fn foo(next_job: i32, ain_num: i32, var iped: i32, t: c_long) -> void {
    var zpnorm: f64 = 0.0;
    while (next_job == 0) {
        if (ain_num != 0) {
            if (iped == 1) { zpnorm = 0.0; }
            var indx: i32 = 0;
            var av: f64 = 0.0;
            unsafe {
                indx = vsorc.nvqd - 1;
                vsorc.vqd[indx as usize] = cld_pair { re: 0.0, im: t as f64 };
                av = cabsl(vsorc.vqd[indx as usize]);
            }
            if (av < 0.00000000000000000001) {
                unsafe {
                    vsorc.vqd[indx as usize] = cld_pair { re: 0.0, im: 0.0 };
                }
            }
            zpnorm = t as f64;
            if (zpnorm > 0.0) {
                unsafe {
                    iped = vsorc.nsant;
                }
            }
        }
    }
}
