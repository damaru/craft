// source: refs/zig/test/behavior/globals.zig
// tags: portable zig
// c-note: file-scope float array kept as var; global array store/check kept, vector limbs dropped (no SafeC spelling), self-referential/indirect globals modelled with plain vars and explicit pointer aliasing via locals, expect() failures become return 1
var pos: [2]f32 = [0.0, 0.0];

struct ByRef {
    a: c_uint,
}

var global_ptr: ptr ByRef = null;

fn set_global() -> void {
    var v: ByRef = ByRef { a: 42 };
    *global_ptr = v;
}

fn main() -> i32 {
    var zf: f32 = 0.0;
    if (pos[1] != zf) {
        return 1;
    }
    var onef: f32 = 1.0;
    pos[1] = onef;
    if (pos[1] != onef) {
        return 1;
    }
    var x: ByRef = ByRef { a: 1 };
    var y: ByRef = ByRef { a: 0 };
    y = x;
    global_ptr = (&x) as ptr ByRef;
    set_global();
    var e1: c_uint = 1;
    if (y.a != e1) {
        return 1;
    }
    return 0;
}
