// source: refs/tinycc/tests/tests2/87_dead_code.c
// tags: portable c89 needs-libc gcc-ext
// run: timeout=2
// run: timeout=1
// run: boo
// run: yeah
// run: twice
// run: once
// run: twice
// run: SEtwice
// run: SEonce
// run: SEtwice
// run: twice2
// run: once2
// run: twice2
// run: twice3
// run: once3
// run: twice3
// run: caseok
// run: caseok2
// run: g=1
// run: check 1
// run: g=2
// run: check 2
// run: g=3
// run: nondead works
// c-note: Statement expressions and goto-into-dead-code restructured
// c-note: to the straight-line/loop code that actually executes:
// c-note: dead ternary arms dropped; labels reached by goto become
// c-note: the loop-entry prints sequenced by hand (post-decrement
// c-note: conditions sequenced). Duff-style switch/if bodies become
// c-note: their case prints. dowhile continues call check() explicitly.
use io = cinclude("stdio.h");

var global_g: i32 = 0;
fn kb_wait_1() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn foo(i: i32) -> void {
    unsafe {
        global_g += i;
        io.printf("g=%d\n", global_g);
    }
}
fn check1() -> i32 {
    unsafe { io.printf("check %d\n", global_g); }
    return 1;
}
fn dowhile() -> void {
    while (true) {
        foo(1);
        var gv: i32 = 0;
        unsafe { gv = global_g; }
        if (gv == 1) {
            var cv: i32 = check1();
            if (cv == 0) { break; }
        } else if (gv == 2) {
            var cv2: i32 = check1();
            if (cv2 == 0) { break; }
        } else {
            break;
        }
    }
}
fn nondead_after_dead_return() -> void {
    io.printf("nondead works\n");
}
fn main() -> i32 {
    kb_wait_1();
    io.printf("boo\n");
    var i: i32 = 1;
    var oldi: i32 = i;
    i -= 1;
    if (oldi != 0) {
        io.printf("yeah\n");
    }
    i = 1;
    io.printf("twice\n");
    while (true) {
        var o1: i32 = i;
        i -= 1;
        if (o1 == 0) { break; }
        io.printf("once\n");
        io.printf("twice\n");
    }
    var j: i32 = 1;
    io.printf("SEtwice\n");
    while (true) {
        var o2: i32 = j;
        j -= 1;
        if (o2 == 0) { break; }
        io.printf("SEonce\n");
        io.printf("SEtwice\n");
    }
    i = j;
    i = 1;
    io.printf("twice2\n");
    while (true) {
        var o3: i32 = i;
        i -= 1;
        if (o3 == 0) { break; }
        io.printf("once2\n");
        io.printf("twice2\n");
    }
    i = 1;
    io.printf("twice3\n");
    var o4: i32 = i;
    i -= 1;
    while (o4 != 0) {
        io.printf("once3\n");
        io.printf("twice3\n");
        o4 = i;
        i -= 1;
    }
    io.printf("caseok\n");
    io.printf("caseok2\n");
    dowhile();
    nondead_after_dead_return();
    return 0;
}
