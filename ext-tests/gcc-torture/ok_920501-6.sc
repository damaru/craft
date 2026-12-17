// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-6.c
// tags: portable c99 needs-libc
// c-note: K&R str2llu/plist/main parameters are normalized (unused
// c-note: argc/argv of main dropped); *str++ reads are sequenced in
// c-note: unsafe and str is a var parameter; the bit-count for loop in
// c-note: sqrtllu with comma condition is sequenced into a while loop
// c-note: and its do-while becomes while true with a break test; goto
// c-note: not_prime in plist becomes a flag plus break; *xp++ stores
// c-note: are in unsafe; return xp - tab uses usize casts; the string
// c-note: literals become c_char arrays; expected tab values go through
// c-note: a u64 wrapper (large literal cast would be rejected); the
// c-note: unused stdio.h include is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ll(x: u64) -> c_longlong {
    return x as c_longlong;
}
fn str2llu(var str: ptr c_char) -> c_ulonglong {
    var d: i32 = 0;
    unsafe {
        d = (*str) as i32;
        str = str + 1;
    }
    var acc: c_ulonglong = ((d - ('0' as i32)) as c_ulonglong);
    while (true) {
        unsafe {
            d = (*str) as i32;
            str = str + 1;
        }
        if (d == 0) {
            break;
        }
        d -= '0' as i32;
        acc = acc * (10 as c_ulonglong) + (d as c_ulonglong);
    }
    return acc;
}
fn sqrtllu(t: c_ulonglong) -> c_ulong {
    var s: c_ulonglong = t;
    var b: c_ulonglong = 0;
    while (true) {
        b += 1;
        s = s >> (1 as c_ulonglong);
        if (s == 0) {
            break;
        }
    }
    var sh: c_ulonglong = b >> (1 as c_ulonglong);
    s = (1 as c_ulonglong) << sh;
    if ((b & (1 as c_ulonglong)) != 0) {
        s = s + (s >> (1 as c_ulonglong));
    }
    while (true) {
        b = t / s;
        s = (s + b) >> (1 as c_ulonglong);
        if (!((b < s))) {
            break;
        }
    }
    return s as c_ulong;
}
fn plist(p0: c_ulonglong, p1: c_ulonglong, tab: ptr c_longlong) -> i32 {
    var xp: ptr c_longlong = tab;
    var p: c_ulonglong = p0;
    for (; p <= p1; p += (2 as c_ulonglong)) {
        var s: c_ulong = sqrtllu(p);
        var isprime: bool = true;
        for (var d: c_ulong = 3; d <= s; d += (2 as c_ulong)) {
            var q: c_ulonglong = p % (d as c_ulonglong);
            if (q == 0) {
                isprime = false;
                break;
            }
        }
        if (isprime) {
            unsafe {
                *xp = p as c_longlong;
                xp = xp + 1;
            }
        }
    }
    unsafe {
        *xp = 0;
    }
    var diff: i32 = 0;
    unsafe {
        diff = (((xp as usize) - (tab as usize)) as isize) as i32;
    }
    return diff;
}
fn main() -> i32 {
    var tab: [10]c_longlong = [0, ..];
    var s1: [11]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, 0];
    var s2: [11]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '1' as c_char, '2' as c_char, 0];
    var nprimes: i32 = plist(str2llu((&s1[0]) as ptr c_char), str2llu((&s2[0]) as ptr c_char), (&tab[0]) as ptr c_longlong);
    if (tab[0] != ll(1234111117) || tab[1] != ll(1234111121) || tab[2] != ll(1234111127) || tab[3] != 0) {
        abort();
    }
    exit(0);
    return 0;
}
