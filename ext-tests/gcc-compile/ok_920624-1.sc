// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920624-1.c
// tags: portable c89
// c-note: the tentative declarations int B[], Q[] are given size 2, the
// c-note: largest index the loop stores through. Switch fall-through is
// c-note: repeated in each match arm (cases 2/3 also increment Q).
var B: [2]i32 = [0, ..];
var Q: [2]i32 = [0, ..];
fn f() -> void {
    for (var s: i32 = 0; s <= 1; s += 1) {
        match (s) {
            2 | 3 => {
                unsafe {
                    B[s] += 1;
                    Q[s] += 1;
                }
            }
            4 | 5 => {
                unsafe {
                    Q[s] += 1;
                }
            }
            default => { }
        }
    }
}
