// source: refs/zig/test/behavior/ir_block_deps.zig
// tags: portable zig
// c-note: error union foo modelled as i32 return code plus out-param via ptr; getErrInt returns 0 code; expect failures become return 1
fn getErrInt(v: ptr i32) -> i32 {
    var w: ptr i32 = v;
    *w = 0;
    return 0;
}

fn foo(id: c_ulonglong) -> i32 {
    var v: i32 = 0;
    var pv: ptr i32 = (&v) as ptr i32;
    if (id == 1) {
        var rc: i32 = getErrInt(pv);
        if (rc != 0) {
            return rc;
        }
        return v;
    }
    if (id == 2) {
        var rc: i32 = getErrInt(pv);
        if (rc != 0) {
            return rc;
        }
        var size: i32 = v;
        var unused: i32 = size;
        rc = getErrInt(pv);
        if (rc != 0) {
            return rc;
        }
        return v;
    }
    return 1;
}

fn main() -> i32 {
    if (foo(1) != 0) {
        return 1;
    }
    if (foo(2) != 0) {
        return 1;
    }
    return 0;
}
