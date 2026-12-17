// source: refs/tinycc/tests/tests2/118_switch.c
// tags: portable c89 needs-libc gcc-ext
// run: 1 : 1
// run: 10 : 2
// run: 100 : 3
// run: 1000 : 4
// run: 10000 : 5
// run: 100000 : 6
// run: 1000000 : 7
// run: 10000000 : 8
// run: 100000000 : 9
// run: 1000000000 : 10
// run: 10000000000 : 11
// run: 100000000000 : 12
// run: 1000000000000 : 13
// run: 10000000000000 : 14
// run: 100000000000000 : 15
// run: 1000000000000000 : 16
// run: 10000000000000000 : 17
// run: 100000000000000000 : 18
// run: 1000000000000000000 : 19
// run: -8446744073709551616 : 20
// run: 1 : 1
// run: 10 : 2
// run: 100 : 3
// run: 1000 : 4
// run: 10000 : 5
// run: 100000 : 6
// run: 1000000 : 7
// run: 10000000 : 8
// run: 100000000 : 9
// run: 1000000000 : 10
// run: 10000000000 : 11
// run: 100000000000 : 12
// run: 1000000000000 : 13
// run: 10000000000000 : 14
// run: 100000000000000 : 15
// run: 1000000000000000 : 16
// run: 10000000000000000 : 17
// run: 100000000000000000 : 18
// run: 1000000000000000000 : 19
// run: 10000000000000000000 : 20
// c-note: GNU case ranges become match ranges. The signed
// c-note: negative range (-9223372036854775808..-1) is handled by the
// c-note: n < 0 branch (the INT64_MIN literal is not writable and
// c-note: negative patterns warn spuriously). main's unused
// c-note: argc/argv parameters are dropped.
use io = cinclude("stdio.h");
fn ibdg(n: c_longlong) -> i32 {
    if (n < (0 as c_longlong)) {
        return 20;
    }
    match (n) {
        1 ..= 9 => { return 1; }
        10 ..= 99 => { return 2; }
        100 ..= 999 => { return 3; }
        1000 ..= 9999 => { return 4; }
        10000 ..= 99999 => { return 5; }
        100000 ..= 999999 => { return 6; }
        1000000 ..= 9999999 => { return 7; }
        10000000 ..= 99999999 => { return 8; }
        100000000 ..= 999999999 => { return 9; }
        1000000000 ..= 9999999999 => { return 10; }
        10000000000 ..= 99999999999 => { return 11; }
        100000000000 ..= 999999999999 => { return 12; }
        1000000000000 ..= 9999999999999 => { return 13; }
        10000000000000 ..= 99999999999999 => { return 14; }
        100000000000000 ..= 999999999999999 => { return 15; }
        1000000000000000 ..= 9999999999999999 => { return 16; }
        10000000000000000 ..= 99999999999999999 => { return 17; }
        100000000000000000 ..= 999999999999999999 => { return 18; }
        1000000000000000000 ..= 9223372036854775807 => { return 19; }
        default => { return 0; }
    }
}
fn ubdg(n: c_ulonglong) -> i32 {
    match (n) {
        1 ..= 9 => { return 1; }
        10 ..= 99 => { return 2; }
        100 ..= 999 => { return 3; }
        1000 ..= 9999 => { return 4; }
        10000 ..= 99999 => { return 5; }
        100000 ..= 999999 => { return 6; }
        1000000 ..= 9999999 => { return 7; }
        10000000 ..= 99999999 => { return 8; }
        100000000 ..= 999999999 => { return 9; }
        1000000000 ..= 9999999999 => { return 10; }
        10000000000 ..= 99999999999 => { return 11; }
        100000000000 ..= 999999999999 => { return 12; }
        1000000000000 ..= 9999999999999 => { return 13; }
        10000000000000 ..= 99999999999999 => { return 14; }
        100000000000000 ..= 999999999999999 => { return 15; }
        1000000000000000 ..= 9999999999999999 => { return 16; }
        10000000000000000 ..= 99999999999999999 => { return 17; }
        100000000000000000 ..= 999999999999999999 => { return 18; }
        1000000000000000000 ..= 9999999999999999999 => { return 19; }
        10000000000000000000 ..= 18446744073709551615 => { return 20; }
        default => { return 0; }
    }
}
fn main() -> i32 {
    var i: c_uint = 1 as c_uint;
    var v: c_ulonglong = 1 as c_ulonglong;
    for (i = (1 as c_uint); i <= (20 as c_uint); i = i + (1 as c_uint)) {
        io.printf("%lld : %d\n", v as c_longlong, ibdg(v as c_longlong));
        v = v * (10 as c_ulonglong);
    }
    v = 1 as c_ulonglong;
    for (i = (1 as c_uint); i <= (20 as c_uint); i = i + (1 as c_uint)) {
        io.printf("%llu : %d\n", v, ubdg(v));
        v = v * (10 as c_ulonglong);
    }
    return 0;
}
