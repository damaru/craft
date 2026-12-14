// source: refs/zig/test/behavior/const_slice_child.zig
// tags: portable zig
// c-note: const slice children modelled as str values in fixed array; strlen/streql kept as loops, expect() failures become return 1
fn strlen(s: str) -> usize {
    var n: usize = 0;
    var i: usize = 0;
    while (i < 16) {
        if (s[i] == 0) {
            return n;
        }
        n += 1;
        i += 1;
    }
    return n;
}

fn streql(a: str, b: str) -> bool {
    var la: usize = strlen(a);
    var lb: usize = strlen(b);
    if (la != lb) {
        return false;
    }
    var i: usize = 0;
    while (i < la) {
        if (a[i] != b[i]) {
            return false;
        }
        i += 1;
    }
    return true;
}

fn main() -> i32 {
    var strs0: str = "one";
    var strs1: str = "two";
    var strs2: str = "three";
    var args: [3]str = [strs0, strs1, strs2];
    var len0: usize = strlen(args[0]);
    if (len0 != 3) {
        return 1;
    }
    if (!streql(args[0], strs0)) {
        return 1;
    }
    if (!streql(args[1], strs1)) {
        return 1;
    }
    if (!streql(args[2], strs2)) {
        return 1;
    }
    return 0;
}
