// expect: E308 line 9
// q: Q93
// The qualified requirement operation form `Talk.speak(x)` must work
// (generics.md §4, Q93); the compiler rejects it as a type used as a value
// (E308).  This fixture records the current rejection.
requirement Talk(T: type) { fn speak(self: ref(T)) -> i32; }

fn f(T: type, x: T) -> i32 where Talk(T) {
    return Talk.speak(x);
}

fn main() -> i32 {
    return 0;
}
