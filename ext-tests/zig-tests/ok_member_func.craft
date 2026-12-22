// source: refs/zig/test/behavior/member_func.zig
// tags: portable zig
// c-note: member functions modelled as free functions taking struct by ptr/value; function-pointer field calls kept as (c_uint)->c_uint fn ptr field; expect failures become return 1
struct HasFuncs {
    state: c_uint,
    func_field: (c_uint) -> c_uint,
}

fn inc(self: ptr HasFuncs) -> void {
    var s: ptr HasFuncs = self;
    (*s).state = (*s).state + 1;
}

fn get(self: HasFuncs) -> c_uint {
    return self.state;
}

fn one(x: c_uint) -> c_uint {
    var unused: c_uint = x;
    return 1;
}

fn two(x: c_uint) -> c_uint {
    var unused: c_uint = x;
    return 2;
}

fn main() -> i32 {
    if (one(0) != 1) {
        return 1;
    }
    if (two(0) != 2) {
        return 1;
    }
    var v: HasFuncs = HasFuncs { state: 0, func_field: one };
    if (get(v) != 0) {
        return 1;
    }
    var pv: ptr HasFuncs = (&v) as ptr HasFuncs;
    inc(pv);
    if (v.state != 1) {
        return 1;
    }
    if (get(v) != 1) {
        return 1;
    }
    v.func_field = one;
    if (v.func_field(0) != 1) {
        return 1;
    }
    v.func_field = two;
    if (v.func_field(0) != 2) {
        return 1;
    }
    return 0;
}
