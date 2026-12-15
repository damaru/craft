// The deprecated `law` spelling stays accepted, at top level and inside
// requirement and satisfy blocks, and a law may share its name with its
// comptime fn proof def (ISS-219 Decision 3).
law f(x: u8) -> prop by proof;

comptime fn f(x: u8) -> prop { return x; }

requirement R(T: type) {
    law refl(a: ref(T)) -> prop;
}

satisfy R(u8) {
    law refl by test(all());
}

fn main() -> i32 { return 0; }
