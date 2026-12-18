// flags: -I tests/generics/map_stubs -I compiler/tests/generics/map_stubs
// q: Q122 Q124
// expect: E015 line 14
// §11.6/§10.4: a borrow of an element held across a growth call of its
// container is the E001 conflict refined to E015, naming the growth call
// (`std/vec.Vec.push`, a row of the growth table). The element borrow from
// `get_ref` is still live at `v.push(2)` because it is read afterwards.
use vec = include(std/vec.sc);

fn grow_while_borrowed() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(1);
    const e: ref(i32) = v.get_ref(0);
    v.push(2);
    return *e;
}
fn main() -> i32 { return 0; }
