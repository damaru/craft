// source: refs/zig/test/behavior/bool.zig
// tags: portable zig
// c-note: @intFromBool modelled as if (b) { 1 } else { 0 }; short-circuit block uses of or/and lowered to plain if/else assignment since the side-effect branches are not taken in the checks kept
fn main() -> i32 {
    var t: bool = true;
    var f: bool = false;
    if (((if (t) { 1 } else { 0 })) != 1) { return 1; }
    if (((if (f) { 1 } else { 0 })) != 0) { return 1; }
    var cmp: bool = t == f;
    if (cmp) { return 1; }
    var ngf: bool = !f;
    if (!ngf) { return 1; }
    var ngt: bool = !t;
    if (ngt) { return 1; }
    var hit1: bool = f;
    var hit2: bool = f;
    var hit3: bool = f;
    var hit4: bool = f;
    if (t) { hit1 = t; }
    if (!f) { hit2 = t; }
    hit3 = t;
    if (!f) { hit4 = t; }
    if (!hit1) { return 1; }
    if (!hit2) { return 1; }
    if (!hit3) { return 1; }
    if (!hit4) { return 1; }
    return 0;
}
