// mode: run
// exit: 4
// q: Q106
// A shared slice takes an integer key of any integer type: `s[i]` (Index) and
// `&s[i]` (IndexRef) only; it has no IndexMut or IndexSet.
fn main() -> i32 {
    const a: [4]i32 = [1, 2, 3, 4];
    const s: []i32 = a[0..4];
    const i: usize = 1;
    const x: i32 = s[i];
    const p: ref(i32) = &s[i];
    return x + *p;
}
