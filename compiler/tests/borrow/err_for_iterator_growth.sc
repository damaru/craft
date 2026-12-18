// flags: -I tests/generics/map_stubs -I compiler/tests/generics/map_stubs
// q: Q85 Q137
// A `for` loop over a view of a `Vec` yields an element borrow that is live
// for the whole loop; growing the vector (`push`, a growth call of
// std/vec.Vec, e20) inside the body is E015 (Q81/E001 refined by the growth
// table).  The M4 std/vec stub provides the type and methods.
// expect: E015 line 15 col 15
use vec = include(std/vec.sc);

fn f() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    vec.Vec(i32).push(^v, 1);
    var total: i32 = 0;
    for x in v.as_slice() {
        v.push(x);
        total += x;
    }
    return total;
}

fn main() -> i32 {
    return f();
}
