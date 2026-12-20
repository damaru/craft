// mode: run
// exit: 10
// q: Q106
// Arrays take an integer key of any integer type (language §4.3, §7.1):
// `a[i]` reads a copy, `&a[i]` borrows, `^a[i]` borrows exclusively,
// `a[i] = e` writes (prelude/index.sc).
fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    const i: i32 = 1;
    const k: usize = 2;
    const n: u8 = 0;
    const x: i32 = a[i];
    const y: i32 = a[k];
    const p: ref(i32) = &a[i];
    const px: i32 = *p;
    var m = ^a[k];
    const mx: i32 = *m;
    a[n] = 9;
    return x + y + px + mx;
}
