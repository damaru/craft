// source: refs/chibicc/test/control.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. GNU statement expressions
// c-note: are SafeC block expressions. Integer and float conditions become
// c-note: != 0 tests. for loops with a predeclared counter become while
// c-note: loops with the increment sequenced (continue paths increment
// c-note: explicitly); post-increment in conditions is sequenced through
// c-note: a temp. Comma expressions are sequenced as statements. switch
// c-note: becomes match, with fall-through tails repeated in each arm and
// c-note: GCC case ranges become SafeC ranges; the switch(-1) case label
// c-note: 0xffffffff becomes a -1 test. do-while becomes while(true) with
// c-note: a break test at the end; the dead k++ after continue is dropped.
// c-note: Labels named like variables (i, foo) are renamed. Computed gotos
// c-note: (&&label, goto *p) resolve by hand to a direct goto of the known
// c-note: target label inside unsafe, with c-note per case group below.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(3, { var x: i32 = 0; if (0 != 0) { x = 2; } else { x = 3; } x });
    chk(3, { var x: i32 = 0; if ((1 - 1) != 0) { x = 2; } else { x = 3; } x });
    chk(2, { var x: i32 = 0; if (1 != 0) { x = 2; } else { x = 3; } x });
    chk(2, { var x: i32 = 0; if ((2 - 1) != 0) { x = 2; } else { x = 3; } x });
    chk(55, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (i <= 10) { j = i + j; i += 1; }
        j
    });
    chk(10, { var i: i32 = 0; while (i < 10) { i = i + 1; } i });
    chk(3, { var t: i32 = 1; { var u: i32 = 2; } 3 });
    chk(5, { 5 });
    chk(10, { var i: i32 = 0; while (i < 10) { i = i + 1; } i });
    chk(55, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (i <= 10) { j = i + j; i += 1; }
        j
    });
    chk(3, { var t: i32 = 1; t = 2; t = 3; t });
    chk(5, { var i: i32 = 2; var j: i32 = 3; i = 5; j = 6; i });
    chk(6, { var i: i32 = 2; var j: i32 = 3; i = 5; j = 6; j });
    chk(55, {
        var j: i32 = 0;
        for (var i: i32 = 0; i <= 10; i += 1) { j = j + i; }
        j
    });
    chk(3, {
        var i: i32 = 3;
        var j: i32 = 0;
        for (var i2: i32 = 0; i2 <= 10; i2 += 1) { j = j + i2; }
        i
    });
    chk(1, ((0 != 0) || (1 != 0)) as i32);
    chk(1, ((0 != 0) || ((2 - 2) != 0) || (5 != 0)) as i32);
    chk(0, ((0 != 0) || (0 != 0)) as i32);
    chk(0, ((0 != 0) || ((2 - 2) != 0)) as i32);
    chk(0, ((0 != 0) && (1 != 0)) as i32);
    chk(0, (((2 - 2) != 0) && (5 != 0)) as i32);
    chk(1, ((1 != 0) && (5 != 0)) as i32);
    chk(3, {
        var i: i32 = 0;
        unsafe { goto la; }
        la: i += 1;
        lb: i += 1;
        lc: i += 1;
        i
    });
    chk(2, {
        var i: i32 = 0;
        unsafe { goto le; }
        ld: i += 1;
        le: i += 1;
        lf: i += 1;
        i
    });
    chk(1, {
        var i: i32 = 0;
        unsafe { goto li; }
        lg: i += 1;
        lh: i += 1;
        li: i += 1;
        i
    });
    chk(1, {
        var t: i32 = 1;
        unsafe { goto foo_lab; }
        foo_lab: t = t;
        t
    });
    chk(3, {
        var i: i32 = 0;
        while (i < 10) {
            if (i == 3) { break; }
            i += 1;
        }
        i
    });
    chk(4, {
        var i: i32 = 0;
        while (true) {
            var ov: i32 = i;
            i += 1;
            if (ov == 3) { break; }
        }
        i
    });
    chk(3, {
        var i: i32 = 0;
        while (i < 10) {
            while (true) { break; }
            if (i == 3) { break; }
            i += 1;
        }
        i
    });
    chk(4, {
        var i: i32 = 0;
        while (true) {
            while (true) { break; }
            var ov: i32 = i;
            i += 1;
            if (ov == 3) { break; }
        }
        i
    });
    chk(10, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (i < 10) {
            if (i > 5) { i += 1; continue; }
            j += 1;
            i += 1;
        }
        i
    });
    chk(6, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (i < 10) {
            if (i > 5) { i += 1; continue; }
            j += 1;
            i += 1;
        }
        j
    });
    chk(10, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (i == 0) {
            while (j != 10) { j += 1; continue; }
            break;
        }
        j
    });
    chk(11, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (true) {
            var ov: i32 = i;
            i += 1;
            if (!(ov < 10)) { break; }
            if (i > 5) { continue; }
            j += 1;
        }
        i
    });
    chk(5, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (true) {
            var ov: i32 = i;
            i += 1;
            if (!(ov < 10)) { break; }
            if (i > 5) { continue; }
            j += 1;
        }
        j
    });
    chk(11, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (i == 0) {
            while (true) {
                var ov: i32 = j;
                j += 1;
                if (ov == 10) { break; }
                continue;
            }
            break;
        }
        j
    });
    chk(5, {
        var i: i32 = 0;
        match 0 {
            0 => { i = 5; }
            1 => { i = 6; }
            2 => { i = 7; }
            default => { }
        }
        i
    });
    chk(6, {
        var i: i32 = 0;
        match 1 {
            0 => { i = 5; }
            1 => { i = 6; }
            2 => { i = 7; }
            default => { }
        }
        i
    });
    chk(7, {
        var i: i32 = 0;
        match 2 {
            0 => { i = 5; }
            1 => { i = 6; }
            2 => { i = 7; }
            default => { }
        }
        i
    });
    chk(0, {
        var i: i32 = 0;
        match 3 {
            0 => { i = 5; }
            1 => { i = 6; }
            2 => { i = 7; }
            default => { }
        }
        i
    });
    chk(5, {
        var i: i32 = 0;
        match 0 {
            0 => { i = 5; }
            default => { i = 7; }
        }
        i
    });
    chk(7, {
        var i: i32 = 0;
        match 1 {
            0 => { i = 5; }
            default => { i = 7; }
        }
        i
    });
    chk(2, {
        var i: i32 = 0;
        match 1 {
            0 => { i = 2; }
            1 => { i = 2; }
            2 => { i = 2; }
            default => { }
        }
        i
    });
    chk(0, {
        var i: i32 = 0;
        match 3 {
            0 => { i = 2; }
            1 => { i = 2; }
            2 => { i = 2; }
            default => { }
        }
        i
    });
    chk(3, {
        var i: i32 = 0;
        if ((0 - 1) == (0 - 1)) { i = 3; }
        i
    });
    chk(7, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (true) {
            j += 1;
            var ov: i32 = i;
            i += 1;
            if (!(ov < 6)) { break; }
        }
        j
    });
    chk(4, {
        var i: i32 = 0;
        var j: i32 = 0;
        while (true) {
            j += 1;
            if (j > 3) { break; }
            continue;
        }
        j
    });
    chk(0, ((0.0 != 0.0) && (0.0 != 0.0)) as i32);
    chk(0, ((0.0 != 0.0) && (0.1 != 0.0)) as i32);
    chk(0, ((0.3 != 0.0) && (0.0 != 0.0)) as i32);
    chk(1, ((0.3 != 0.0) && (0.5 != 0.0)) as i32);
    chk(0, ((0.0 != 0.0) || (0.0 != 0.0)) as i32);
    chk(1, ((0.0 != 0.0) || (0.1 != 0.0)) as i32);
    chk(1, ((0.3 != 0.0) || (0.0 != 0.0)) as i32);
    chk(1, ((0.3 != 0.0) || (0.5 != 0.0)) as i32);
    chk(5, { var x: i32 = 0; if (0.0 != 0.0) { x = 3; } else { x = 5; } x });
    chk(3, { var x: i32 = 0; if (0.1 != 0.0) { x = 3; } else { x = 5; } x });
    chk(5, { var x: i32 = 5; if (0.0 != 0.0) { x = 3; } x });
    chk(3, { var x: i32 = 5; if (0.1 != 0.0) { x = 3; } x });
    chk(10, {
        var i: f64 = 10.0;
        var j: i32 = 0;
        while (i != 0.0) { i -= 1.0; j += 1; }
        j
    });
    chk(10, {
        var i: f64 = 10.0;
        var j: i32 = 0;
        while (true) {
            j += 1;
            i -= 1.0;
            if (i == 0.0) { break; }
        }
        j
    });
    chk(2, {
        var i: i32 = 0;
        var v: i32 = 7;
        match v {
            0 ..= 5 => { i = 1; }
            6 ..= 20 => { i = 2; }
            default => { }
        }
        i
    });
    chk(1, {
        var i: i32 = 0;
        var v: i32 = 7;
        match v {
            0 ..= 7 => { i = 1; }
            8 ..= 10 => { i = 2; }
            default => { }
        }
        i
    });
    chk(1, {
        var i: i32 = 0;
        var v: i32 = 7;
        match v {
            0 => { i = 1; }
            7 ..= 7 => { i = 1; }
            default => { }
        }
        i
    });
    chk(3, {
        var i: i32 = 0;
        unsafe { goto v11; }
        v11: i += 1;
        v12: i += 1;
        v13: i += 1;
        i
    });
    chk(2, {
        var i: i32 = 0;
        unsafe { goto v22; }
        v21: i += 1;
        v22: i += 1;
        v23: i += 1;
        i
    });
    chk(1, {
        var i: i32 = 0;
        unsafe { goto v33; }
        v31: i += 1;
        v32: i += 1;
        v33: i += 1;
        i
    });
    chk(3, {
        var i: i32 = 0;
        unsafe { goto v41; }
        v41: i += 1;
        v42: i += 1;
        v43: i += 1;
        i
    });
    chk(2, {
        var i: i32 = 0;
        unsafe { goto v52; }
        v51: i += 1;
        v52: i += 1;
        v53: i += 1;
        i
    });
    chk(1, {
        var i: i32 = 0;
        unsafe { goto v63; }
        v61: i += 1;
        v62: i += 1;
        v63: i += 1;
        i
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}