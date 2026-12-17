// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031231-1.c
// tags: portable c89
// c-note: __const__ attribute on f2 dropped. fn test renamed test_f:
// c-note: test is a reserved/prelude name in SafeC.
// c-note: do-while rewritten as while(true) with the condition checked
// c-note: at the bottom; the case -1 continue in the else branch jumps
// c-note: to that same condition check, so it becomes an empty arm
// c-note: body falling through to the check. case -1 spelled as the
// c-note: match arm on b+20 is not needed here: -1 pattern is fine
// c-note: outside a dense switch, so the literal pattern is kept.
// c-note: y[b-1] reads sequenced into temps inside unsafe.
extern "C" {
    fn f1(x: i32, y: ptr c_char) -> i32;
    fn f2() -> ptr i32;
    fn f3(x: i32, y: ptr c_char) -> i32;
}
fn test_f(x: i32, y: ptr c_char, z: i32) -> i32 {
    var b: i32 = 0;
    if (x < 1024) {
        unsafe {
            y[0 as usize] = 0 as c_char;
        }
        while (true) {
            var yp: ptr c_char = null;
            unsafe {
                yp = y + (b as usize);
            }
            match (f1(x, yp)) {
                -1 => {
                    if (b == 0) {
                        return -1;
                    } else {
                        return b;
                    }
                }
                default => {
                    b += 1;
                }
            }
            var last: c_char = 0 as c_char;
            unsafe {
                last = y[(b - 1) as usize];
            }
            if (!(((last != (0 as c_char)) && (last != ('\n' as c_char))) && (b < z))) {
                break;
            }
        }
    } else {
        while (true) {
            var yp2: ptr c_char = null;
            unsafe {
                yp2 = y + (b as usize);
            }
            match (f3(x, yp2)) {
                -1 => {
                    var v2: i32 = 0;
                    unsafe {
                        v2 = *f2();
                    }
                    if (v2 == 4) {
                    } else if (b == 0) {
                        return -1;
                    } else {
                        return b;
                    }
                }
                default => {
                    b += 1;
                }
            }
            var last2: c_char = 0 as c_char;
            unsafe {
                last2 = y[(b - 1) as usize];
            }
            if (!(((last2 != (0 as c_char)) && (last2 != ('\n' as c_char))) && (b < z))) {
                break;
            }
        }
    }
    return b;
}
