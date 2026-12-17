// source: refs/tinycc/tests/tests2/79_vla_continue.c
// tags: portable c99 needs-libc
// run: OK
// run: OK
// run: OK
// run: OK
// run: OK
// c-note: VLAs are concretised to [5]i32 (f()==5); addr[count] VLAs
// c-note: to [10]ptr void. A fixed array declared in the loop body
// c-note: has the same address each iteration, as a VLA freed by
// c-note: continue does. Post-decrement loop conditions sequenced.
use io = cinclude("stdio.h");

fn f() -> i32 {
    return 5;
}
fn cmp_ok(addr: [10]ptr void) -> void {
    if (addr[9] == addr[0]) {
        io.printf("OK\n");
    } else {
        io.printf("NOT OK\n");
    }
}
fn test1() -> void {
    var count: i32 = 10;
    var addr: [10]ptr void = [null, ..];
    while (true) {
        var old: i32 = count;
        count -= 1;
        if (old == 0) { break; }
        var a: [5]i32 = [0, ..];
        addr[count] = (&a[0]) as ptr void;
    }
    cmp_ok(addr);
}
fn test2() -> void {
    var count: i32 = 10;
    var addr: [10]ptr void = [null, ..];
    while (true) {
        var old: i32 = count;
        count -= 1;
        if (old == 0) { break; }
        var a: [5]i32 = [0, ..];
        addr[count] = (&a[0]) as ptr void;
    }
    cmp_ok(addr);
}
fn test3() -> void {
    var count: i32 = 10;
    var addr: [10]ptr void = [null, ..];
    while (true) {
        var old: i32 = count;
        count -= 1;
        if (old == 0) { break; }
        var b: [5]i32 = [0, ..];
        if (count >= 0) {
            var a: [5]i32 = [0, ..];
            addr[count] = (&a[0]) as ptr void;
        }
    }
    cmp_ok(addr);
}
fn test4() -> void {
    var count: i32 = 10;
    var addr: [10]ptr void = [null, ..];
    while (true) {
        var a: [5]i32 = [0, ..];
        count -= 1;
        addr[count] = (&a[0]) as ptr void;
        if (count == 0) { break; }
    }
    cmp_ok(addr);
}
fn test5() -> void {
    var count: i32 = 10;
    var a: [5]i32 = [0, ..];
    var c: [5]i32 = [0, ..];
    c[0] = 42;
    while (true) {
        var old: i32 = count;
        count -= 1;
        if (old == 0) { break; }
        var b: [5]i32 = [0, ..];
        var i: i32 = 0;
        for (i = 0; i < 5; i += 1) {
            b[i] = count;
        }
    }
    if (c[0] == 42) {
        io.printf("OK\n");
    } else {
        io.printf("NOT OK\n");
    }
}
fn main() -> i32 {
    test1();
    test2();
    test3();
    test4();
    test5();
    return 0;
}
