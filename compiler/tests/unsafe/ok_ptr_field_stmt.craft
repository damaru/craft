// q: Q23 Q58
// A field read through a raw pointer inside `unsafe` (ST-M5): the escape
// hatch has to work for the commonest C-interop operation.
struct S { x: i32 }
fn f(p: ptr(S)) -> i32 {
    var v: i32 = 0;
    unsafe {
        v = (*p).x;
        v = v + (*p).x;
    }
    return v;
}
