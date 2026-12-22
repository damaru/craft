// mode: run
// q: Q93
// The qualified requirement operation form `Talk.speak(x)` works (generics.md
// §4, Q93).  ISS-674 fixed the earlier E308 rejection of the requirement path
// as a type used as a value; this fixture now records the accepted form.
requirement Talk(T: type) { fn speak(self: ref(T)) -> i32; }

fn f(T: type, x: T) -> i32 where Talk(T) {
    return Talk.speak(x);
}

fn main() -> i32 {
    return 0;
}
