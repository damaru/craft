// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950704-1.c
// tags: portable c89 needs-libc
// c-note: Built with -fwrapv in C; SafeC integer arithmetic wraps
// c-note: modulo 2^n, matching. 0x8000000000000000LL and
// c-note: 0x7fffffffffffffffLL are composed from 16-bit chunks times
// c-note: powers of 65536 (E313). errflag is a var global, so its
// c-note: reads and writes are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var errflag: i32 = 0;
fn ll_max() -> c_longlong {
    var p32: c_longlong = (65536 as c_longlong) * (65536 as c_longlong);
    var p48: c_longlong = p32 * (65536 as c_longlong);
    return ((32767 as c_longlong) * p48) + ((65535 as c_longlong) * p32) + (65535 as c_longlong);
}
fn ll_min() -> c_longlong {
    return (0 as c_longlong) - ll_max() - (1 as c_longlong);
}
fn f(x: c_longlong, y: c_longlong) -> c_longlong {
    unsafe {
        errflag = 0;
    }
    var r: c_longlong = x + y;
    if (x >= (0 as c_longlong)) {
        if ((y < (0 as c_longlong)) || (r >= (0 as c_longlong))) {
            return r;
        }
    } else {
        if ((y > (0 as c_longlong)) || (r < (0 as c_longlong))) {
            return r;
        }
    }
    unsafe {
        errflag = 1;
    }
    return 0;
}
fn main() -> i32 {
    var _r: c_longlong = 0;
    _r = f((0 as c_longlong), (0 as c_longlong));
    unsafe {
        if (errflag != 0) {
            abort();
        }
    }
    _r = f((1 as c_longlong), (0 as c_longlong) - (1 as c_longlong));
    unsafe {
        if (errflag != 0) {
            abort();
        }
    }
    _r = f((0 as c_longlong) - (1 as c_longlong), (1 as c_longlong));
    unsafe {
        if (errflag != 0) {
            abort();
        }
    }
    _r = f(ll_min(), ll_min());
    unsafe {
        if (errflag == 0) {
            abort();
        }
    }
    _r = f(ll_min(), (0 as c_longlong) - (1 as c_longlong));
    unsafe {
        if (errflag == 0) {
            abort();
        }
    }
    _r = f(ll_max(), ll_max());
    unsafe {
        if (errflag == 0) {
            abort();
        }
    }
    _r = f(ll_max(), (1 as c_longlong));
    unsafe {
        if (errflag == 0) {
            abort();
        }
    }
    _r = f(ll_max(), ll_min());
    unsafe {
        if (errflag != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
