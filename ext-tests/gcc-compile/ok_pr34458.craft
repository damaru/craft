// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34458.c
// tags: portable c89 needs-cpp
// c-note: the dg-require-stack-size line is dropped. The live index
// c-note: computations index + ammount/32 (+1) are sequenced through i32
// c-note: temps inside unsafe; the shift amount is the i32 array element.
struct Lint { data: [1024]i32 }
fn lint_operate(a: Lint, ammount: c_longlong) -> Lint {
    var ret: Lint = Lint { data: [0, ..] };
    for (var index: i32 = 0; index < 24; index += 1) {
        unsafe {
            var base: i32 = (ammount / 32) as i32;
            var idx1: i32 = index + base + 1;
            var idx2: i32 = index + base;
            ret.data[index as usize] = a.data[idx1 as usize] << a.data[idx2 as usize];
        }
    }
    return ret;
}
