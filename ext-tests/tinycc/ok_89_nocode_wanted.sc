// source: refs/tinycc/tests/tests2/89_nocode_wanted.c
// tags: portable c89 needs-libc gcc-ext
// run: begin
// run: timeout=2
// run: timeout=1
// run: timeout=2
// run: timeout=1
// run: timeout=2
// run: timeout=1
// run: timeout=2
// run: timeout=1
// run: timeout=2
// run: timeout=1
// run: timeout=2
// run: timeout=1
// run: end
// c-note: each kb_wait_* ternary selects its printf arm (condition
// c-note: 1); the dead statement-expression arms (infinite loops,
// c-note: goto, switch) are dropped. All six waits are the same
// c-note: timeout loop in C effect.
use io = cinclude("stdio.h");

fn kb_wait_1() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn kb_wait_2() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn kb_wait_2_1() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn kb_wait_2_2() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn kb_wait_3() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn kb_wait_4() -> void {
    var timeout: c_ulong = 2 as c_ulong;
    while (true) {
        io.printf("timeout=%ld\n", timeout);
        timeout -= (1 as c_ulong);
        if (timeout == (0 as c_ulong)) { break; }
    }
}
fn main() -> i32 {
    io.printf("begin\n");
    kb_wait_1();
    kb_wait_2();
    kb_wait_2_1();
    kb_wait_2_2();
    kb_wait_3();
    kb_wait_4();
    io.printf("end\n");
    return 0;
}
