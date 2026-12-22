// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931102-1.c
// tags: portable c89 needs-cpp
// c-note: the SET macro is expanded at each use site; *b++ is
// c-note: sequenced (read, then step b) inside unsafe, and each
// c-note: do { SET } while (1) becomes a while (true) loop. Every
// c-note: switch case body is an infinite loop, so the C
// c-note: fall-through between cases is unreachable and dropped.
// c-note: e is declared extern (ptr c_char in and out). The dg
// c-note: -std=gnu17 line is dropped.
extern "C" {
    fn e(b: ptr c_char) -> ptr c_char;
}
fn xxx() -> void {
    var a: i32 = 0;
    var d: i32 = 0;
    var b: ptr c_char = null;
    var c: ptr c_char = null;
    while (true) {
        while (true) {
            while (true) {
                if (a != 0) {
                    match (a) {
                        1 => {
                            while (true) {
                                var bv1: c_char = 0;
                                unsafe {
                                    bv1 = *b;
                                    b = b + 1;
                                }
                                if (d > (bv1 as i32)) {
                                    d |= a;
                                }
                                if (b != null) {
                                    b = e(b);
                                }
                                while (true) {
                                    var bv2: c_char = 0;
                                    unsafe {
                                        bv2 = *b;
                                        b = b + 1;
                                    }
                                    if (d > (bv2 as i32)) {
                                        d |= a;
                                    }
                                    if (b != null) {
                                        b = e(b);
                                    }
                                }
                            }
                        }
                        2 => {
                            while (true) {
                                if (d != 0) {
                                    while (true) {
                                        var bv3: c_char = 0;
                                        unsafe {
                                            bv3 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv3 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                } else {
                                    while (true) {
                                        var bv4: c_char = 0;
                                        unsafe {
                                            bv4 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv4 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                }
                            }
                        }
                        3 => {
                            while (true) {
                                if (d != 0) {
                                    while (true) {
                                        var bv5: c_char = 0;
                                        unsafe {
                                            bv5 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv5 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                } else {
                                    while (true) {
                                        var bv6: c_char = 0;
                                        unsafe {
                                            bv6 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv6 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                }
                            }
                        }
                        4 => {
                            while (true) {
                                if (d != 0) {
                                    while (true) {
                                        var bv7: c_char = 0;
                                        unsafe {
                                            bv7 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv7 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                } else {
                                    while (true) {
                                        var bv8: c_char = 0;
                                        unsafe {
                                            bv8 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv8 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                }
                            }
                        }
                        default => { }
                    }
                } else {
                    match (a) {
                        2 => {
                            while (true) {
                                if (d != 0) {
                                    while (true) {
                                        var bv9: c_char = 0;
                                        unsafe {
                                            bv9 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv9 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                } else {
                                    while (true) {
                                        var bv10: c_char = 0;
                                        unsafe {
                                            bv10 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv10 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                }
                            }
                        }
                        3 => {
                            while (true) {
                                if (d != 0) {
                                    while (true) {
                                        var bv11: c_char = 0;
                                        unsafe {
                                            bv11 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv11 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                } else {
                                    while (true) {
                                        var bv12: c_char = 0;
                                        unsafe {
                                            bv12 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv12 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                }
                            }
                        }
                        4 => {
                            while (true) {
                                if (d != 0) {
                                    while (true) {
                                        var bv13: c_char = 0;
                                        unsafe {
                                            bv13 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv13 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                } else {
                                    while (true) {
                                        var bv14: c_char = 0;
                                        unsafe {
                                            bv14 = *b;
                                            b = b + 1;
                                        }
                                        if (d > (bv14 as i32)) {
                                            d |= a;
                                        }
                                        if (b != null) {
                                            b = e(b);
                                        }
                                    }
                                }
                            }
                        }
                        default => { }
                    }
                }
            }
        }
    }
}
