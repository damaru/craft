// mode: run
// M4b B22: a transparent type alias to an instantiation of a generic type
// (spec/generics.md §3).
struct Box(T: type) { v: T }
type IntBox = Box(i32);

fn get(t: ref(IntBox)) -> i32 { return t.v; }
fn main() -> i32 {
    var b: IntBox;
    return 0;
}
