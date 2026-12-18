// q: Q84 Q122
// expect: E001 line 10
// §10.6/Q84: an exclusive stack closure captures written places by Mut loan
// with the closure's lifetime; while the closure is live, reading or writing
// the captured variable is a conflicting access (E001), and the closure can
// be neither aliased nor called re-entrantly.
fn alias_read() -> i32 {
    var x: i32 = 1;
    const f: mut((i32) -> i32) = (a: i32) use [^x] -> i32 => { x = x + a; x };
    const g: i32 = x;
    return f(g);
}
fn main() -> i32 { return 0; }
