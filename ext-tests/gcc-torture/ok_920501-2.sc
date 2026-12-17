// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-2.c
// tags: portable c89 needs-libc
// c-note: K&R facts parameters are normalized to typed parameters; x/y
// c-note: in gcd_ll and t in facts are var parameters because C assigns
// c-note: to them; (1 << i) & e is sequenced through a c_uint local;
// c-note: *xp++ stores are in unsafe with the var global factab; pointer
// c-note: xp starts at (&factab[0]) built in unsafe; the unreachable
// c-note: *xp = 0 after return in facts is dropped; 1ULL << 27 - 1 is
// c-note: folded to 134217727.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var factab: [10]c_ulong = [0, ..];
fn gcd_ll(var x: c_ulonglong, var y: c_ulonglong) -> c_ulong {
    while (true) {
        if (y == 0) {
            return x as c_ulong;
        }
        x = x % y;
        if (x == 0) {
            return y as c_ulong;
        }
        y = y % x;
    }
}
fn powmod_ll(b: c_ulonglong, e: c_uint, m: c_ulonglong) -> c_ulonglong {
    var t: c_uint = e;
    var pow: c_ulonglong = b;
    var i: i32 = 0;
    for (i = 0; t != (0 as c_uint); i += 1) {
        t = t >> (1 as c_uint);
    }
    pow = b;
    i -= 2;
    for (; i >= 0; i -= 1) {
        pow = (pow * pow) % m;
        var bit: c_uint = (1 as c_uint) << (i as c_uint);
        if ((bit & e) != 0) {
            pow = (pow * b) % m;
        }
    }
    return pow;
}
fn facts(var t: c_ulonglong, a_int: i32, x0: i32, p: c_uint) -> void {
    var xp: ptr c_ulong = null;
    unsafe {
        xp = (&factab[0]) as ptr c_ulong;
    }
    var x: c_ulonglong = x0 as c_ulonglong;
    var y: c_ulonglong = x0 as c_ulonglong;
    var q: c_ulong = 1;
    var a: c_ulonglong = a_int as c_ulonglong;
    var j: i32 = 1;
    var jj: i32 = 0;
    for (var i2: i32 = 1; i2 < 10000; i2 += 1) {
        x = powmod_ll(x, p, t) + a;
        y = powmod_ll(y, p, t) + a;
        y = powmod_ll(y, p, t) + a;
        var tmp: c_ulonglong = 0;
        if (x > y) {
            tmp = x - y;
        } else {
            tmp = y - x;
        }
        q = (((q as c_ulonglong) * tmp) % t) as c_ulong;
        if (i2 == j) {
            jj += 1;
            j += jj;
            var d: c_ulong = gcd_ll(q as c_ulonglong, t);
            if (d != (1 as c_ulong)) {
                unsafe {
                    *xp = d;
                    xp = xp + 1;
                }
                t = t / (d as c_ulonglong);
                if (t == 1) {
                    return;
                }
            }
        }
    }
}
fn main() -> i32 {
    var t: c_ulonglong = 134217727;
    var a: c_uint = (0 as c_uint) - (1 as c_uint);
    var x0: c_uint = 3;
    var p: c_uint = 27;
    facts(t, a as i32, x0 as i32, p);
    unsafe {
        if (factab[0] != (7 as c_ulong) || factab[1] != (73 as c_ulong) || factab[2] != (262657 as c_ulong)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
