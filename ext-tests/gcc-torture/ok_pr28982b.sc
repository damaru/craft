// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr28982b.c
// tags: portable c89 needs-libc gcc-ext
// c-note: like pr28982a: the MULTI macro unrolling 20 named
// c-note: variables is rewritten as loops over [20] arrays.
// c-note: Pointer dereferences and arithmetic are in unsafe; the
// c-note: var global arrays are accessed in unsafe. The struct big
// c-note: spill-slot argument and bar() are dropped: bar only adds
// c-note: b.i[0] (0 from the {} initialiser) to
// c-note: incs[0], which has no observable effect on the results.
var ptrs: [20]ptr f32 = [null, ..];
var results: [20]f32 = [0.0, ..];
var incs: [20]i32 = [0, ..];
var input: [80]f32 = [0.0, ..];
fn foo(n: i32) -> void {
    var inc_l: [20]i32 = [0, ..];
    var ptr_l: [20]ptr f32 = [null, ..];
    var res_l: [20]f32 = [0.0, ..];
    var nn: i32 = n;
    unsafe {
        for (var i: i32 = 0; i < 20; i += 1) {
            inc_l[i as usize] = incs[i as usize];
            ptr_l[i as usize] = ptrs[i as usize];
        }
        while (nn != 0) {
            nn -= 1;
            for (var ii: i32 = 0; ii < 20; ii += 1) {
                res_l[ii as usize] += *ptr_l[ii as usize];
                ptr_l[ii as usize] = ptr_l[ii as usize] + (inc_l[ii as usize] as isize);
            }
        }
        for (var j: i32 = 0; j < 20; j += 1) {
            results[j as usize] = res_l[j as usize];
        }
    }
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 20; i += 1) {
            ptrs[i as usize] = ((&input[0]) as ptr f32) + (i as isize);
            incs[i as usize] = i;
        }
        for (var ii: i32 = 0; ii < 80; ii += 1) {
            input[ii as usize] = ii as f32;
        }
        foo(4);
        for (var j: i32 = 0; j < 20; j += 1) {
            if (results[j as usize] != (((j * 4 * 5) / 2) as f32)) {
                return 1;
            }
        }
    }
    return 0;
}
