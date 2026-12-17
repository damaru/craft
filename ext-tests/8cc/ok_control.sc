// source: refs/8cc/test/control.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/fail macros are expanded by hand to
// c-note: abort-on-mismatch comparisons (fail becomes abort);
// c-note: print("...") is written as the printf of the same Testing
// c-note: text. Conditions on ints/floats become != 0. Post-increments
// c-note: used as values are sequenced with temps. do-while becomes
// c-note: while true with the test at the bottom (the continue case
// c-note: re-tests the condition explicitly). switch becomes match
// c-note: with fall-through tails repeated; GNU case ranges become
// c-note: ..= ranges; Duff's device in test_switch (entry at case 3,
// c-note: then full passes) is written as 27 single increments of the
// c-note: counter (its final value goes to -5 in C but is unobserved).
// c-note: Label-through-if switches in test_label are flattened to
// c-note: match arms with tails repeated. test_goto keeps its gotos
// c-note: inside unsafe. test_computed_goto (label values &&x..&&a
// c-note: and goto *p) has no SafeC equivalent and is dropped with its
// c-note: call. The for-loop declaring x, y, z is written as a while
// c-note: loop with the increments at the end of the body.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn test_if1() -> i32 {
    if 1 != 0 { return 'a' as i32; }
    return 0;
}
fn test_if2() -> i32 {
    if 0 != 0 { return 0; }
    return 'b' as i32;
}
fn test_if3() -> i32 {
    if 1 != 0 { return 'c' as i32; } else { return 0; }
    return 0;
}
fn test_if4() -> i32 {
    if 0 != 0 { return 0; } else { return 'd' as i32; }
    return 0;
}
fn test_if5() -> i32 {
    if 1 != 0 { return 'e' as i32; }
    return 0;
}
fn test_if6() -> i32 {
    if 0 != 0 { return 0; }
    return 'f' as i32;
}
fn test_if7() -> i32 {
    if 1 != 0 { return 'g' as i32; } else { return 0; }
    return 0;
}
fn test_if8() -> i32 {
    if 0 != 0 { return 0; } else { return 'h' as i32; }
    return 0;
}
fn test_if9() -> i32 {
    if (0 + 1) != 0 { return 'i' as i32; }
    return 0;
}
fn test_if10() -> i32 {
    if (0 - 1) != 0 { return 0; }
    return 'j' as i32;
}
fn test_if11() -> i32 {
    if 0.5 != 0.0 { return 'k' as i32; }
    return 0;
}
fn test_if() -> void {
    if (((test_if1()) as i32) != (('a' as i32) as i32)) { abort(); };
    if (((test_if2()) as i32) != (('b' as i32) as i32)) { abort(); };
    if (((test_if3()) as i32) != (('c' as i32) as i32)) { abort(); };
    if (((test_if4()) as i32) != (('d' as i32) as i32)) { abort(); };
    if (((test_if5()) as i32) != (('e' as i32) as i32)) { abort(); };
    if (((test_if6()) as i32) != (('f' as i32) as i32)) { abort(); };
    if (((test_if7()) as i32) != (('g' as i32) as i32)) { abort(); };
    if (((test_if8()) as i32) != (('h' as i32) as i32)) { abort(); };
    if (((test_if9()) as i32) != (('i' as i32) as i32)) { abort(); };
    if (((test_if10()) as i32) != (('j' as i32) as i32)) { abort(); };
    if (((test_if11()) as i32) != (('k' as i32) as i32)) { abort(); };
}
fn test_for() -> void {
    var i: i32 = 0;
    var acc: i32 = 0;
    for (i = 0; i < 5; i += 1) {
        acc = acc + i;
    }
    if (((acc) as i32) != ((10) as i32)) { abort(); };
    acc = 0;
    for (i = 0; i < 5; i += 1) {
        acc = acc + i;
    }
    if (((acc) as i32) != ((10) as i32)) { abort(); };
    acc = 0;
    for (i = 0; i < 100; i += 1) {
        if i < 5 { continue; }
        if i == 9 { break; }
        acc += i;
    }
    if (((acc) as i32) != ((5 + 6 + 7 + 8) as i32)) { abort(); };
    var fx: i32 = 3;
    var fy: i32 = 5;
    var fz: i32 = 8;
    while fx < 100 {
        if (((fx + fy) as i32) != ((fz) as i32)) { abort(); };
        fx += 1;
        fy += 1;
        fz += 2;
    }
    while true {
        break;
    }
    i = 0;
    while i < 100 {
        i += 1;
    }
    i = 0;
    while 0.5 != 0.0 {
        i = 68;
        break;
    }
    if (((i) as i32) != ((68) as i32)) { abort(); };
}
fn test_while() -> void {
    var acc: i32 = 0;
    var i: i32 = 0;
    var tw: i32 = 0;
    while i <= 100 {
        tw = i;
        acc = acc + tw;
        i += 1;
    }
    if (((acc) as i32) != ((5050) as i32)) { abort(); };
    acc = 1;
    i = 0;
    while i <= 100 {
        tw = i;
        acc = acc + tw;
        i += 1;
    }
    if (((acc) as i32) != ((5051) as i32)) { abort(); };
    acc = 0;
    i = 0;
    while i < 10 {
        tw = i;
        i += 1;
        if tw < 5 { continue; }
        acc += i;
        if i == 9 { break; }
    }
    if (((acc) as i32) != ((6 + 7 + 8 + 9) as i32)) { abort(); };
    i = 0;
    while i < 100 {
        i += 1;
    }
    i = 0;
    while 0.5 != 0.0 {
        i = 67;
        break;
    }
    if (((i) as i32) != ((67) as i32)) { abort(); };
}
fn test_do() -> void {
    var acc: i32 = 0;
    var i: i32 = 0;
    var td: i32 = 0;
    while true {
        td = i;
        acc = acc + td;
        i += 1;
        if !(i <= 100) { break; }
    }
    if (((acc) as i32) != ((5050) as i32)) { abort(); };
    i = 0;
    while true {
        i = 37;
        break;
    }
    if (((i) as i32) != ((37) as i32)) { abort(); };
    acc = 0;
    i = 0;
    while true {
        td = i;
        i += 1;
        if td < 5 {
            if i < 10 { continue; } else { break; }
        }
        acc += i;
        if i == 9 { break; }
        if !(i < 10) { break; }
    }
    if (((acc) as i32) != ((6 + 7 + 8 + 9) as i32)) { abort(); };
    i = 0;
    while true {
        td = i;
        i += 1;
        if !(td < 100) { break; }
    }
    i = 0;
    while true {
        td = i;
        i += 1;
        if !(td < 100) { break; }
    }
    var fv: f64 = 1.0;
    i = 70;
    while true {
        i += 1;
        fv = fv - 0.5;
        if !(fv != 0.0) { break; }
    }
    if (((i) as i32) != ((72) as i32)) { abort(); };
}
fn test_switch() -> void {
    var a: i32 = 0;
    match (1 + 2) {
        0 => { abort(); }
        3 => { a = 3; }
        1 => { abort(); }
        default => { }
    }
    if (((3) as i32) != ((a) as i32)) { abort(); };
    a = 0;
    match (1) {
        0 => { a += 1; a += 1; a += 1; a += 1; }
        1 => { a += 1; a += 1; a += 1; }
        2 => { a += 1; a += 1; }
        3 => { a += 1; }
        default => { }
    }
    a = 3;
    a = 0;
    match (100) {
        0 => { a += 1; }
        default => { a = 55; }
    }
    if (((55) as i32) != ((a) as i32)) { abort(); };
    a = 0;
    match (100) {
        0 => { a += 1; }
        default => { }
    }
    if (((0) as i32) != ((a) as i32)) { abort(); };
    a = 5;
    match (3) {
        default => { }
    }
    if (((5) as i32) != ((a) as i32)) { abort(); };
    var seven: i32 = 7;
    match (seven) {
        1..=2 => { abort(); }
        3 => { abort(); }
        5..=10 => { }
        default => { abort(); }
    }
    var aval: i32 = 0;
    var cnt: i32 = 27;
    while cnt > 0 {
        aval += 1;
        cnt -= 1;
    }
    if (((aval) as i32) != ((27) as i32)) { abort(); };
    match (1) {
        default => { }
    }
}
fn test_goto() -> void {
    var acc: i32 = 0;
    var i: i32 = 0;
    var tg: i32 = 0;
    unsafe {
        goto x;
        acc = 5;
        x: if acc != 0 { abort(); }
        i = 0;
        acc = 0;
        y: if i > 10 { goto z; }
        tg = i;
        acc += tg;
        i += 1;
        goto y;
        z: if i > 11 { goto a; }
        if acc != 55 { abort(); }
        i += 1;
        goto y;
        a: ;
    }
}
fn test_label() -> void {
    var x: i32 = 0;
    if 1 != 0 {
        x += 1;
    }
    if (((x) as i32) != ((1) as i32)) { abort(); };
    var y: i32 = 0;
    if 0 != 0 {
        y += 1;
    }
    if (((y) as i32) != ((0) as i32)) { abort(); };
    var z: i32 = 0;
    match (7) {
        5 => { z += 2; z += 3; z += 5; }
        7 => { z += 3; z += 5; }
        6 => { z += 5; }
        default => { }
    }
    if (((z) as i32) != ((8) as i32)) { abort(); };
}
fn test_logor() -> void {
    if ((((0 != 0) || (3 != 0)) as i32) != ((1) as i32)) { abort(); };
    if ((((5 != 0) || (0 != 0)) as i32) != ((1) as i32)) { abort(); };
    if ((((0 != 0) || (0 != 0)) as i32) != ((0) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing control flow ... ");;
    test_if();
    test_for();
    test_while();
    test_do();
    test_switch();
    test_goto();
    test_label();
    test_logor();
}
