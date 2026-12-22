// q: Q201
// Parameters get C99 `restrict` from exclusive borrows: `mut(a, T)` becomes
// `T *restrict`, a freeze `ref(a, T)` becomes `const T *restrict`, and a
// freeze slice keeps its struct with a hoisted `T *restrict p_N = s.ptr;`.
// A `ref` whose type contains a `Cell` (interior mutable) gets none, nor does
// a `mut` parameter of a `pragma(no_restrict)` function, and `--restrict=off`
// removes every qualifier.  Both builds must run identically.
// run: 38 5 171 38 9
use io = cinclude("stdio.h");

struct Cell { v: i32 }
struct Pair { x: i32, y: i32 }
struct Holder { c: Cell, y: i32 }

fn bump(m: mut(Pair)) -> i32 { m.x = m.x + 1; return m.x; }
fn read(r: ref(Pair)) -> i32 { return r.y; }
pub fn slice_sum(s: []i32) -> i32 {
    var t: i32 = 0;
    var i: usize = 0;
    while i < s.len {
        t = t + s[i];
        i = i + 1;
    }
    return t;
}
fn hread(r: ref(Holder)) -> i32 { return r.y; }
pragma(no_restrict)
fn nr(m: mut(Pair)) -> i32 { return m.x; }

fn main() -> i32 {
    var p: Pair = Pair { x: 37, y: 5 };
    var h: Holder = Holder { c: Cell { v: 0 }, y: 9 };
    var a: [2]i32 = [100, 71];
    const s: []i32 = a[0..2];
    const r1: i32 = bump(^p);
    const r2: i32 = read(&p);
    const r3: i32 = slice_sum(s);
    const r4: i32 = nr(^p);
    const r5: i32 = hread(&h);
    io.printf("%d %d %d %d %d\n", r1, r2, r3, r4, r5);
    if r1 + r2 + r3 + r4 + r5 != 261 { return 1; }
    return 0;
}
