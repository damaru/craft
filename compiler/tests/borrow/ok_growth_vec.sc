// flags: -I tests/generics/map_stubs -I compiler/tests/generics/map_stubs
// q: Q122 Q124
// §11.6/§10.4: a growth call is accepted once the element borrow's last use
// has passed (NLL), so reading `*e` before `v.push(2)` is fine.
use vec = include(std/vec.sc);

fn borrow_dies_before_growth() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(1);
    const e: ref(i32) = v.get_ref(0);
    const x: i32 = *e;
    v.push(2);
    return x;
}
fn main() -> i32 { return 0; }
