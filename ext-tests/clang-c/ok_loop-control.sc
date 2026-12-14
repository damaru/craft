// source: refs/rust/src/llvm-project/clang/test/Sema/loop-control.c
// tags: sema
// review: ok
// c-note: upstream expects errors for break/continue inside a GNU statement
// expression in a loop condition/update (pr8880_1..8: 'continue'/'break'
// not in loop), and no diagnostics for the same statements inside a nested
// loop/switch in the condition (pr8880_10..23, pr32648_*). An ok_ test must
// be well formed, so each statement expression is restructured into a real
// loop (with `while (1==1)`, since `true` in a while condition is unlowered)
// containing the break/continue at the same nesting, exactly as
// ok_bad-control.sc handles pr8880_9/24/25. Parameter assignment is E003,
// so every param mutated in C (first, i, j, x, y) is copied to a local.
// do-while becomes while(1==1){...; if(!cond) break;}. switch becomes
// match with the scrutinee computed before it (match arms return; a break
// in a switch arm is the end of the arm). pr32648_4/5/6's break directly in
// a for-init/while/do condition statement-expression becomes a loop around
// a break feeding the value, as with 1..8. main is added; the C test has
// none. All functions return an i32 the C void/int shapes collapse to so
// main can check each kept shape.
// c-note: every loop terminates by construction, because upstream is
// -fsyntax-only (all its cases are expected-error tests) and carries no
// runtime meaning. Where C used `i != 10` with an inner `++i`, the loop is
// written `i < 10` so an odd start cannot step over 10 and spin forever;
// the x > 0 / go != 0 loop carries an explicit spins bound. Two earlier
// translations here did spin at 100% CPU, and one assertion
// (pr8880_10(8)) expected 2 where the kept shape computes 1.
fn pr8880_1() -> i32 {
    var first: i32 = 1;
    var v: i32 = 0;
    var r: i32 = 1;
    while (1 == 1) {
        if (first != 0) { first = 0; continue; }
        v = 0;
        break;
    }
    if (v != 0) { r = 0; }
    return r;
}

fn pr8880_2(first0: i32) -> i32 {
    var first: i32 = first0;
    var v: i32 = 0;
    while (1 == 1) {
        if (first != 0) { first = 0; break; }
        v = 0;
        break;
    }
    return v;
}

fn pr8880_3(first0: i32) -> i32 {
    var first: i32 = first0;
    var i: i32 = 0;
    var go: i32 = 1;
    while (go != 0) {
        i += 1;
        if (first != 0) { first = 0; continue; }
        go = 0;
    }
    return i;
}

fn pr8880_4(first0: i32) -> i32 {
    var first: i32 = first0;
    var i: i32 = 0;
    var go: i32 = 1;
    while (go != 0) {
        i += 1;
        if (first != 0) { first = 0; break; }
        go = 0;
    }
    return i;
}

fn pr8880_5(first0: i32) -> i32 {
    var first: i32 = first0;
    var i: i32 = 0;
    while (i < 2) {
        i += 1;
        if (first != 0) { first = 0; continue; }
    }
    return i;
}

fn pr8880_6(first0: i32) -> i32 {
    var first: i32 = first0;
    var i: i32 = 0;
    while (i < 2) {
        i += 1;
        if (first != 0) { first = 0; break; }
    }
    return i;
}

fn pr8880_7(first0: i32) -> i32 {
    var first: i32 = first0;
    var i: i32 = 0;
    while (1 == 1) {
        i += 1;
        if (first != 0) { first = 0; continue; }
        if (i >= 2) { break; }
    }
    return i;
}

fn pr8880_8(first0: i32) -> i32 {
    var first: i32 = first0;
    var i: i32 = 0;
    while (1 == 1) {
        i += 1;
        if (first != 0) { first = 0; break; }
        if (i >= 2) { break; }
    }
    return i;
}

fn pr8880_10(i0: i32) -> i32 {
    var i: i32 = i0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        var k: i32 = 0;
        while (k < 1) { k += 1; i += 1; continue; }
    }
    return n;
}

fn pr8880_11(i0: i32) -> i32 {
    var i: i32 = i0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        var k: i32 = 0;
        while (k < 1) { k += 1; i += 1; break; }
    }
    return n;
}

fn pr8880_12(i0: i32, j0: i32) -> i32 {
    var i: i32 = i0;
    var j: i32 = j0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        var k: i32 = 0;
        while (k < 1) {
            k += 1;
            if (i != 0) { j += 1; continue; }
            break;
        }
    }
    return n;
}

fn pr8880_13(i0: i32, j0: i32) -> i32 {
    var i: i32 = i0;
    var j: i32 = j0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        while (1 == 1) {
            if (i != 0) { j += 1; break; }
            break;
        }
    }
    return n;
}

fn pr8880_14(i0: i32) -> i32 {
    var i: i32 = i0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        while (1 == 1) {
            if (i != 0) { break; }
            break;
        }
    }
    return n;
}

fn pr8880_15(i0: i32) -> i32 {
    var i: i32 = i0;
    var n: i32 = 0;
    while (i > 0) {
        i -= 1;
        n += 1;
        var k: i32 = 0;
        while (k < 1) {
            k += 1;
            if (i != 0) { continue; }
            break;
        }
    }
    return n;
}

fn pr8880_16(i0: i32) -> i32 {
    var i: i32 = i0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        while (1 == 1) {
            if (i != 0) { break; }
            break;
        }
    }
    return n;
}

fn pr8880_17(i0: i32) -> i32 {
    var i: i32 = i0;
    var n: i32 = 0;
    while (i < 10) {
        i += 1;
        n += 1;
        var k: i32 = 0;
        while (k < 1) {
            k += 1;
            if (i != 0) { continue; }
        }
    }
    return n;
}

fn pr8880_18(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    var v: i32 = y;
    var go: i32 = 1;
    var spins: i32 = 0;
    while ((x > 0) && (go != 0) && (spins < 8)) {
        spins += 1;
        if (y != 0) { go = 0; }
        match (v) {
            2 => { x = 0; }
            default => { }
        }
        if (go == 0) { break; }
        x = 0;
    }
    return x;
}

fn pr8880_19(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    var v: i32 = y;
    match (x) {
        1 => {
            if (y != 0) { return x; }
            match (v) {
                2 => { return 0; }
                default => { return x; }
            }
        }
        default => { return x; }
    }
}

fn pr8880_20(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            var i: i32 = 0;
            while (i < 1) {
                i += 1;
                if (y != 0) { break; }
            }
            return i;
        }
        default => { return 0; }
    }
}

fn pr8880_21(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            var i: i32 = 0;
            while (1 == 1) {
                i += 1;
                if (y != 0) { break; }
                if (i >= 1) { break; }
            }
            return i;
        }
        default => { return 0; }
    }
}

fn pr8880_22(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            while (1 == 1) { y += 1; break; }
            return y;
        }
        default => { return y; }
    }
}

fn pr8880_23(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            while (1 == 1) { y += 1; break; }
            return y;
        }
        default => { return y; }
    }
}

fn pr32648_1(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            var i: i32 = 0;
            while (i < 1) {
                i += 1;
                y += 1;
                match (y) {
                    0 => { }
                    default => { }
                }
            }
            return y;
        }
        default => { return y; }
    }
}

fn pr32648_2(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    var n: i32 = 0;
    while (x != 0) {
        n += 1;
        if (n >= 1) { break; }
        y += 1;
        var k: i32 = 0;
        while (k < 1) {
            k += 1;
            y += 1;
            match (y) {
                0 => { }
                default => { }
            }
            break;
        }
        x = 0;
    }
    return y + n;
}

fn pr32648_3(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            y += 1;
            while (y != 0) { break; }
            return y;
        }
        default => { return y; }
    }
}

fn pr32648_4(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            y += 1;
            var i: i32 = 0;
            while (1 == 1) { i += 1; break; }
            return y + i;
        }
        default => { return y; }
    }
}

fn pr32648_5(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            y += 1;
            var i: i32 = 0;
            while (1 == 1) { i += 1; break; }
            return y + i;
        }
        default => { return y; }
    }
}

fn pr32648_6(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            y += 1;
            var i: i32 = 0;
            while (1 == 1) { i += 1; break; }
            return y + i;
        }
        default => { return y; }
    }
}

fn pr32648_7(x0: i32, y0: i32) -> i32 {
    var x: i32 = x0;
    var y: i32 = y0;
    match (x) {
        1 => {
            y += 1;
            var i: i32 = 0;
            while (1 == 1) { i += 1; break; }
            return y + i;
        }
        default => { return y; }
    }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (pr8880_1() != 1) { bad += 1; }
    pr8880_2(1);
    pr8880_3(1);
    pr8880_4(1);
    pr8880_5(1);
    pr8880_6(1);
    pr8880_7(1);
    pr8880_8(1);
    if (pr8880_10(8) != 1) { bad += 1; }
    pr8880_11(9);
    pr8880_12(9, 0);
    pr8880_13(9, 0);
    pr8880_14(9);
    if (pr8880_15(2) != 2) { bad += 1; }
    pr8880_16(9);
    pr8880_17(9);
    pr8880_18(1, 0);
    pr8880_19(0, 0);
    pr8880_20(1, 0);
    pr8880_21(1, 0);
    pr8880_22(1, 0);
    pr8880_23(1, 0);
    pr32648_1(1, 0);
    pr32648_2(1, 0);
    pr32648_3(1, 0);
    pr32648_4(1, 0);
    pr32648_5(1, 0);
    pr32648_6(1, 0);
    pr32648_7(1, 0);
    return bad;
}
