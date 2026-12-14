// source: refs/rust/src/llvm-project/clang/test/C/C11/n1282.c
// tags: conformance c11
// review: fixed the mutated global g is written and read through statement-form unsafe blocks (E401)
// c-note: upstream WG14 N1282 with real main returning 0; expected-warning
// on lines A and C for multiple unsequenced modifications to g, line B
// clean because the modifications hide behind calls f(1)/f(2). Kept as
// modelled here: assignments are statements not expressions in SafeC
// (E107), so comma expressions are sequenced into separate statements —
// A's two g writes are sequenced (g=1 then g=2, x ends 60), C likewise
// (g=2, x ends 3), B sequences the f calls (g ends 2 via f, x ends 60).
// The warnings become the c-note above; the ok_ file checks clean and
// returns 0. Global g kept as an item-level var (probe-verified to lower).
var g: i32 = 0;

fn f(i: i32) -> i32 {
    unsafe { g = i; }
    return 0;
}

fn main() -> i32 {
    var x: i32 = 0;
    var t: i32 = 0;
    x = 10;
    unsafe { g = 1; }
    t = 20;
    x = t + 30;
    unsafe { g = 2; }
    t = 40;
    x = x + t;
    x = 10;
    f(1);
    t = 20;
    x = t + 30;
    f(2);
    t = 40;
    x = x + t;
    t = 1;
    unsafe { g = 1; }
    x = t + 2;
    unsafe { g = 2; }
    x = x;
    var gl: i32 = 0;
    unsafe { gl = g; }
    if (gl != 2) { return 1; }
    if (x != 3) { return 2; }
    return 0;
}
