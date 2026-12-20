// source: refs/c-testsuite/tests/single-exec/00128.c
// tags: portable c99
// review: ok
// c-note: every assignment needs an as because SafeC has no implicit
// conversions; the last two k assignments keep the C order (j then i)
var a: i32 = 0;
var b: c_uint = 0;
var c: c_char = 0;
var d: c_schar = 0;
var e: c_uchar = 0;
var f: c_long = 0;
var g: c_ulong = 0;
var h: c_longlong = 0;
var i: c_ulonglong = 0;
var j: c_short = 0;
var k: c_ushort = 0;
fn main() -> i32 { unsafe {

    a = b as i32;
    a = c as i32;
    a = d as i32;
    a = e as i32;
    a = f as i32;
    a = g as i32;
    a = h as i32;
    a = i as i32;
    a = j as i32;
    a = k as i32;

    b = a as c_uint;
    b = c as c_uint;
    b = d as c_uint;
    b = e as c_uint;
    b = f as c_uint;
    b = g as c_uint;
    b = h as c_uint;
    b = i as c_uint;
    b = j as c_uint;
    b = k as c_uint;

    c = a as c_char;
    c = b as c_char;
    c = d as c_char;
    c = e as c_char;
    c = f as c_char;
    c = g as c_char;
    c = h as c_char;
    c = i as c_char;
    c = j as c_char;
    c = k as c_char;

    d = a as c_schar;
    d = b as c_schar;
    d = c as c_schar;
    d = e as c_schar;
    d = f as c_schar;
    d = g as c_schar;
    d = h as c_schar;
    d = i as c_schar;
    d = j as c_schar;
    d = k as c_schar;

    e = a as c_uchar;
    e = b as c_uchar;
    e = c as c_uchar;
    e = d as c_uchar;
    e = f as c_uchar;
    e = g as c_uchar;
    e = h as c_uchar;
    e = i as c_uchar;
    e = j as c_uchar;
    e = k as c_uchar;

    f = a as c_long;
    f = b as c_long;
    f = c as c_long;
    f = d as c_long;
    f = e as c_long;
    f = g as c_long;
    f = h as c_long;
    f = i as c_long;
    f = j as c_long;
    f = k as c_long;

    g = a as c_ulong;
    g = b as c_ulong;
    g = c as c_ulong;
    g = d as c_ulong;
    g = e as c_ulong;
    g = f as c_ulong;
    g = h as c_ulong;
    g = i as c_ulong;
    g = j as c_ulong;
    g = k as c_ulong;

    h = a as c_longlong;
    h = b as c_longlong;
    h = c as c_longlong;
    h = d as c_longlong;
    h = e as c_longlong;
    h = f as c_longlong;
    h = g as c_longlong;
    h = i as c_longlong;
    h = j as c_longlong;
    h = k as c_longlong;

    i = a as c_ulonglong;
    i = b as c_ulonglong;
    i = c as c_ulonglong;
    i = d as c_ulonglong;
    i = e as c_ulonglong;
    i = f as c_ulonglong;
    i = g as c_ulonglong;
    i = h as c_ulonglong;
    i = j as c_ulonglong;
    i = k as c_ulonglong;

    j = a as c_short;
    j = b as c_short;
    j = c as c_short;
    j = d as c_short;
    j = e as c_short;
    j = f as c_short;
    j = g as c_short;
    j = h as c_short;
    j = i as c_short;
    j = k as c_short;

    k = a as c_ushort;
    k = b as c_ushort;
    k = c as c_ushort;
    k = d as c_ushort;
    k = e as c_ushort;
    k = f as c_ushort;
    k = g as c_ushort;
    k = h as c_ushort;
    k = j as c_ushort;
    k = i as c_ushort;

    return 0;
} }
