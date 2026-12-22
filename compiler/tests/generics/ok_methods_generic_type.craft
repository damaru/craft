// mode: run
// M4b B22: a method declared on a generic type, called on a concrete
// `Box(i32)` parameter (spec/generics.md §1).
struct Box(T: type) { v: T }

fn Box(T: type).get(self: ref(Box(T))) -> T where Copy(T) {
    return self.v;
}

fn fetch(b: ref(Box(i32))) -> i32 {
    return b.get();
}

fn main() -> i32 {
    return 0;
}
