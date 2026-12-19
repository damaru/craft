// q: Q205
// `Held(a, T)` fields have no storage: omitted from the C struct, the layout
// checks pass, `sizeof` equals the struct without them, and a struct whose
// only field is `Held` is the one-byte Q68 struct.
// xfail: Held omission is implemented in the SIR emitter (lower/ctype_agg.c) but the build runner still emits through the native emitter, which keeps a Held member
struct View {
    held: Held(_, i32),
    x: i32,
}
struct OnlyHeld {
    held: Held(_, i32),
}
struct Was {
    x: i32,
}

fn main() -> i32 {
    var v: View = View { held: Held {}, x: 7 };
    if v.x != 7 { return 1; }
    if (sizeof(View) as i32) != (sizeof(Was) as i32) { return 2; }
    if (sizeof(OnlyHeld) as i32) != 1 { return 3; }
    return 0;
}
