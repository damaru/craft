// source: refs/c-testsuite/tests/single-exec/00143.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: duff's device: the C switch falls through from the entered case
// down to case 1, which match has no spelling for, so each arm repeats the
// statements of its cases; the do-while becomes while(true) with the
// --n > 0 test where the C do-while tests it (after the prologue copies for
// the entered cases, after the whole body for case 0); *to++ = *from++ is
// the assignment plus two pointer steps; count is 39 so only the arm 7 ever
// runs, but every arm is written as in C
fn main() -> i32 { unsafe {
    var count: i32 = 0;
    var n: i32 = 0;
    var from: ptr c_short = null;
    var to: ptr c_short = null;
    var a: [39]c_short = [0, ..];
    var b: [39]c_short = [0, ..];
    for (var i: i32 = 0; i < 39; i += 1) {
        a[i] = i as c_short;
        b[i] = 0;
    }
    from = raw_ptr(a);
    to = raw_ptr(b);
    count = 39;
    n = (count + 7) / 8;
    match (count % 8) {
        0 => {
            while (true) {
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                n -= 1;
                if (!(n > 0)) { break; }
            }
        }
        7 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        6 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        5 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        4 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        3 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        2 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        1 => {
            *to = *from;
            to = to + 1;
            from = from + 1;
            while (true) {
                n -= 1;
                if (!(n > 0)) { break; }
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
                *to = *from;
                to = to + 1;
                from = from + 1;
            }
        }
        default => { }
    }
    for (n = 0; n < 39; n += 1) {
        if (a[n] != b[n]) {
            return 1;
        }
    }
    return 0;
} }
