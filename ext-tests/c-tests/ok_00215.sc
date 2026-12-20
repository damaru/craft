// source: refs/c-testsuite/tests/single-exec/00215.c
// flags: --lint unreachable_code=allow
// tags: portable c99
// review: ok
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
// c-note: the if(1)/else arms keep C's shape and the dead else arms hold
// the label, goto and switch forms this test is about; for(;;) and
// while(1) become while(true); the do-whiles become while(true) with the
// condition tested at the bottom; the switch becomes a match on timeout;
// kb_wait_3's unreachable i = i + 2 and its forward label stay as in C
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn kb_wait_1() -> void { unsafe {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r1: c_int = printf("timeout=%ld\n", timeout);
        } else {
            while (true) {
                var r2: c_int = printf("error\n");
            }
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
} }
fn kb_wait_2() -> void { unsafe {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r3: c_int = printf("timeout=%ld\n", timeout);
        } else {
            while (true) {
                var r4: c_int = printf("error\n");
            }
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
} }
fn kb_wait_2_1() -> void { unsafe {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r5: c_int = printf("timeout=%ld\n", timeout);
        } else {
            while (true) {
                var r6: c_int = printf("error\n");
            }
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
} }
fn kb_wait_2_2() -> void { unsafe {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r7: c_int = printf("timeout=%ld\n", timeout);
        } else {
label:
            var r8: c_int = printf("error\n");
            goto label;
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
} }
fn kb_wait_3() -> void { unsafe {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r9: c_int = printf("timeout=%ld\n", timeout);
        } else {
            var i: i32 = 1;
            goto label;
            i = i + 2;
label:
            i = i + 3;
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
} }
fn kb_wait_4() -> void { unsafe {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r10: c_int = printf("timeout=%ld\n", timeout);
        } else {
            match (timeout) {
                2 => {
                    var r11: c_int = printf("timeout is 2");
                }
                1 => {
                    var r12: c_int = printf("timeout is 1");
                }
                default => {
                    var r13: c_int = printf("timeout is 0?");
                }
            }
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
} }
fn main() -> i32 { unsafe {
    var r14: c_int = printf("begin\n");
    kb_wait_1();
    kb_wait_2();
    kb_wait_2_1();
    kb_wait_2_2();
    kb_wait_3();
    kb_wait_4();
    var r15: c_int = printf("end\n");
    return 0;
} }