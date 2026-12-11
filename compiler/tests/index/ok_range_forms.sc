// q: Q106 Q139
// All four range forms on an array produce []i32; an exclusive context
// produces a mutable slice; a str range produces str.
fn forms(a: [4]i32, lo: i32, hi: i32, s: str) -> void {
    const r1: []i32 = a[lo..hi];
    const r2: []i32 = a[..hi];
    const r3: []i32 = a[lo..];
    const r4: []i32 = a[..];
    var b: [4]i32 = [1, 2, ..];
    var e = ^b[lo..hi];
    e[0] = 1;
    const t: str = s[lo..hi];
    const u: str = s[..];
}
