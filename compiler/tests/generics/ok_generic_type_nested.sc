// mode: run
// M4b B22: nested generic type arguments, `Box(Box(i32))`.
struct Box(T: type) { v: T }

fn inner(t: ref(Box(Box(i32)))) -> i32 {
    return t.v.v;
}

fn main() -> i32 {
    return 0;
}
