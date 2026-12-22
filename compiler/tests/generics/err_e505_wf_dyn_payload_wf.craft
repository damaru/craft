// expect: E505 line 9
// q: Q156
// A trait object's payload type is a written type and is well formed: the
// `where Copy(T)` of `Cell(T)` applies to the payload written in a `dyn_ref`.
requirement Talk(T: type) { fn speak(self: ref(T)) -> i32; }

struct Cell(T: type) where Copy(T) { v: T }

fn bad(a: lifetime, d: dyn_ref(a, Talk(Cell(own(i32))))) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
