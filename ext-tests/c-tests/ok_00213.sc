// source: refs/c-testsuite/tests/single-exec/00213.c
// skip: C goto into a nested block is forbidden by SafeC spec (E403)
// tags: portable c89
// review: ok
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
// c-note: the statement expressions ({ ... }) have no SafeC spelling; each
// is hoisted into plain statements whose last line assigns the value;
// while (i--) and for (; i--;) test the old value, so the decrement is
// sequenced into a temp; the case labels sit inside the if(false) bodies as
// in C and the match arms repeat the fall-through tail, the literal arm
// before default to keep it reachable; kb_wait_1's dead else arm keeps its
// label and goto; the dowhile continues call check() explicitly, since a
// SafeC continue would skip the loop condition
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
var global: i32 = 0;
fn kb_wait_1() -> void {
    var timeout: c_ulong = 2;
    while (true) {
        if (true) {
            var r1: c_int = printf("timeout=%ld\n", timeout);
        } else {
            var i: i32 = 1;
            while (true) {
                while (true) {
                    var t: i32 = i;
                    i -= 1;
                    if (t == 0) { break; }
                some_label:
                    var r2: c_int = printf("error\n");
                }
                goto some_label;
            }
        }
        timeout -= 1;
        if (timeout == 0) { break; }
    }
}
fn foo(i: i32) -> void {
    global += i;
    var r3: c_int = printf("g=%d\n", global);
}
fn check() -> c_int {
    var r4: c_int = printf("check %d\n", global);
    return 1;
}
fn dowhile() -> void {
    while (true) {
        foo(1);
        if (global == 1) {
            var r5: c_int = check();
            if (r5 == 0) { break; }
            continue;
        } else if (global == 2) {
            var r6: c_int = check();
            if (r6 == 0) { break; }
            continue;
        }
        break;
    }
}
fn main() -> i32 {
    var i: i32 = 1;
    kb_wait_1();
    if (false) {
yeah:
        var r7: c_int = printf("yeah\n");
    } else {
        var r8: c_int = printf("boo\n");
    }
    var t1: i32 = i;
    i -= 1;
    if (t1 != 0) { goto yeah; }
    i = 1;
    if (false) {
        while (true) {
            var t2: i32 = i;
            i -= 1;
            if (t2 == 0) { break; }
            var r9: c_int = printf("once\n");
enterloop:
            var r10: c_int = printf("twice\n");
        }
    }
    if (i >= 0) { goto enterloop; }
    var j: i32 = 1;
    if (false) {
        while (true) {
            var t3: i32 = j;
            j -= 1;
            if (t3 == 0) { break; }
            var r11: c_int = printf("SEonce\n");
enterexprloop:
            var r12: c_int = printf("SEtwice\n");
        }
    }
    if (j >= 0) { goto enterexprloop; }
    i = j;
    i = 1;
    if (false) {
        i = 1;
        while (true) {
            var t4: i32 = i;
            i -= 1;
            if (t4 == 0) { break; }
            var r13: c_int = printf("once2\n");
enterloop2:
            var r14: c_int = printf("twice2\n");
        }
    }
    if (i > 0) { goto enterloop2; }
    i = 1;
    if (false) {
        while (true) {
            var r15: c_int = printf("once3\n");
enterloop3:
            var r16: c_int = printf("twice3\n");
            var t5: i32 = i;
            i -= 1;
            if (t5 == 0) { break; }
        }
    }
    if (i > 0) { goto enterloop3; }
    i = 41;
    match (i) {
        42 => {
            var r17: c_int = printf("error2\n");
            var r18: c_int = printf("caseok\n");
        }
        41 => {
            var r19: c_int = printf("caseok\n");
        }
        default => { }
    }
    i = 41;
    match (i) {
        42 => {
            var r20: c_int = printf("error4\n");
        }
        default => {
            var r21: c_int = printf("caseok2\n");
        }
    }
    dowhile();
    return 0;
}