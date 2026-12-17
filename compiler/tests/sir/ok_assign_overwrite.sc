// dump: sir
// q: Q43 Q140
// Overwriting a needs-drop destination evaluates the new value first, drops
// the old value (`DROP_OVERWRITE`) and then stores the new one (Q43).
fn overwrite_own() -> i32 {
    var p: own(i32) = box(1);
    p = box(2);
    return *p;
}

struct Holder { p: own(i32), n: i32 }

fn overwrite_field() -> i32 {
    var h: Holder = Holder { p: box(1), n: 0 };
    h.p = box(2);
    return *h.p + h.n;
}

fn overwrite_temp_arg() -> i32 {
    var p: own(i32) = box(1);
    p = box(overwrite_own());
    return *p;
}

fn main() -> i32 {
    return overwrite_own() + overwrite_field() + overwrite_temp_arg();
}
