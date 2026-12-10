// q: Q5 Q118
// A `when` condition is evaluated during M2's expansion (pass 1). Naming a
// constant there demands that constant's item type before the unit walk
// reaches it; the selected branch's const is spliced into the declaration.
const N: i32 = 3;
when (N > 0) {
    const C: i32 = N + 1;
} else {
    const C: i32 = N - 1;
}
fn f() -> i32 { return C; }
