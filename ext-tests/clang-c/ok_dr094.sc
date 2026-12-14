// source: refs/rust/src/llvm-project/clang/test/C/drs/dr094.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream FileCheck: float->int conversion on assignment from a
// call (`i = func();` fptosi) must look the same as from a variable
// (`i = f;`). SafeC integers/floats: conversions are never implicit and
// mixed int arithmetic is E300, so each conversion is explicit `as i32`
// (cast explicitly) for both the call result and the local float; 1.0f
// keeps f32 spelling collapsed to f32 local. main added (C has none).
fn func() -> f32 { return 1.0; }

fn main() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 0;
    var f: f32 = 2.0;
    i = func() as i32;
    if (i != 1) { bad += 1; }
    i = f as i32;
    if (i != 2) { bad += 1; }
    return bad;
}
