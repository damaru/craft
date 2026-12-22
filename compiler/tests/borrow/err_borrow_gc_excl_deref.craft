// q: Q122
// §10.4: forming `^g` on a gc(T) is E001 and "only `&g` is permitted", so the
// pointee of a gc is not an exclusive place either: `^*g` in safe code is the
// same E001 unsafe-gate rule as `^g`, not an immutable-place E003 (ISS-210).
// expect: E001 line 7
fn f(g: gc(i32)) -> i32 {
    const m: mut(i32) = ^*g;
    return *m;
}
fn main() -> i32 { return 0; }
