// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030320-1.c
// tags: portable c89 gcc-ext
// c-note: __SIZE_TYPE__ size_t is usize and _Bool is bool;
// c-note: __builtin_expect is dropped; the parameters start and str are
// c-note: renamed start_p and str_p (reserved / builtin type names);
// c-note: name is a var parameter because the body steps it; char reads
// c-note: through the pointers are sequenced in unsafe with numeric
// c-note: codes for '{' (123), '}' (125), '/' (47), ':' (58).
fn is_dst(start_p: ptr const c_char, var name: ptr const c_char, str_p: ptr const c_char, is_path: i32, secure: i32) -> usize {
    var len: usize = 0;
    var is_curly: bool = false;
    var c0: c_char = 0;
    unsafe {
        c0 = name[0];
    }
    if (c0 == (123 as c_char)) {
        is_curly = true;
        unsafe {
            name = name + 1;
        }
    }
    while (true) {
        var nc: c_char = 0;
        var sc: c_char = 0;
        unsafe {
            nc = name[len];
            sc = str_p[len];
        }
        if (nc != sc) {
            break;
        }
        if (nc == (0 as c_char)) {
            break;
        }
        len += 1;
    }
    if (is_curly) {
        var nl: c_char = 0;
        unsafe {
            nl = name[len];
        }
        if (nl != (125 as c_char)) {
            return 0;
        }
        unsafe {
            name = name - 1;
        }
        len += 2;
    } else {
        var nl: c_char = 0;
        unsafe {
            nl = name[len];
        }
        if (nl == (0 as c_char)) {
        } else if (nl == (47 as c_char)) {
        } else if (is_path == 0) {
            return 0;
        } else if (nl != (58 as c_char)) {
            return 0;
        }
    }
    if (secure != 0) {
        var nl: c_char = 0;
        unsafe {
            nl = name[len];
        }
        var cond1: bool = false;
        if (nl != (0 as c_char)) {
            if (is_path == 0) {
                cond1 = true;
            } else if (nl != (58 as c_char)) {
                cond1 = true;
            }
        }
        var cond2: bool = false;
        var sp1: ptr const c_char = null;
        unsafe {
            sp1 = start_p + 1;
        }
        if (name != sp1) {
            var nm2: c_char = 0;
            unsafe {
                var np: ptr const c_char = name - 2;
                nm2 = *np;
            }
            if (is_path == 0) {
                cond2 = true;
            } else if (nm2 != (58 as c_char)) {
                cond2 = true;
            }
        }
        if (cond1 || cond2) {
            return 0;
        }
    }
    return len;
}
