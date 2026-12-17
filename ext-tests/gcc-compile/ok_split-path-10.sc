// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-10.c
// tags: portable c89 needs-cpp
// c-note: PR tree-optimization/79389 comment dropped. Random is
// c-note: a ptr alias for Random_struct; the three Random_*
// c-note: prototypes are a single extern "C" block (a bodiless
// c-note: prototype form is rejected). under_curve++ is += 1.
struct Random_struct {
    m: [17]i32,
    seed: i32,
    i: i32,
    j: i32,
    haveRange: i32,
    left: f64,
    right: f64,
    width: f64
}
type Random = ptr Random_struct;
const SEED: i32 = 113;
extern "C" {
    fn new_Random_seed(seed: i32) -> Random;
    fn Random_nextDouble(r: Random) -> f64;
    fn Random_delete(r: Random) -> void;
}
fn MonteCarlo_integrate(Num_samples: i32) -> f64 {
    var rr: Random = new_Random_seed(SEED);
    var under_curve: i32 = 0;
    for (var count: i32 = 0; count < Num_samples; count += 1) {
        var x: f64 = Random_nextDouble(rr);
        var y: f64 = Random_nextDouble(rr);
        if ((x * x + y * y) <= 1.0) {
            under_curve += 1;
        }
    }
    Random_delete(rr);
    return (((under_curve as f64) / (Num_samples as f64)) * 4.0);
}