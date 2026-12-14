// source: refs/zig/test/behavior/defer.zig
// tags: portable zig
// c-note: defer/errdefer inlined at each return/exit point (no SafeC defer); error paths modelled as i32 codes, expect() failures become return 1
var result: [3]c_uchar = [0, 0, 0];
var index: usize = 0;

fn runSomeErrorDefers(x: bool) -> i32 {
    index = 0;
    if (x) {
        result[index] = 99;
        index += 1;
        result[index] = 97;
        index += 1;
        return 0;
    }
    result[index] = 99;
    index += 1;
    result[index] = 98;
    index += 1;
    result[index] = 97;
    index += 1;
    return 1;
}

fn main() -> i32 {
    var e1: i32 = runSomeErrorDefers(true);
    if (e1 != 0) {
        return 1;
    }
    if (result[0] != 99) {
        return 1;
    }
    if (result[1] != 97) {
        return 1;
    }
    var e2: i32 = runSomeErrorDefers(false);
    if (e2 != 1) {
        return 1;
    }
    if (result[0] != 99) {
        return 1;
    }
    if (result[1] != 98) {
        return 1;
    }
    if (result[2] != 97) {
        return 1;
    }
    var i: usize = 0;
    i += 1;
    i += 1;
    var a: c_uint = 5;
    a += 1;
    if (a != 6) {
        return 1;
    }
    return 0;
}
