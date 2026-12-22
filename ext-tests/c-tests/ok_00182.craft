// source: refs/c-testsuite/tests/single-exec/00182.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run:      _   _       _       _  
// run:   |  _|  _| |_| |_  |_    | 
// run:   | |_   _|   |  _| |_|   | 
// run:
// c-note: the pointer parameters that are stepped or written through are
// var parameters, since a plain parameter binding is immutable (E003);
// NO_MAIN is defined, so the second main is dropped; the static
// local d becomes a plain local var because print_led is called once; the
// case lists with a shared body become match arms with | patterns;
// *p++ = c is the store plus a pointer step; buf[5*MAX_DIGITS] is [160];
// the trailing spaces and the final empty line of the run lines are
// trimmed by the runner's header reader, so they will need attention when
// the area mode becomes run
const MAX_DIGITS: i32 = 32;
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn topline(d: i32, var p: ptr c_char) -> void { unsafe {
    *p = ' ' as c_char;
    p = p + 1;
    match (d) {
        0 | 2 | 3 | 5 | 7 | 8 | 9 => {
            *p = '_' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
    *p = ' ' as c_char;
    p = p + 1;
} }
fn midline(d: i32, var p: ptr c_char) -> void { unsafe {
    match (d) {
        0 | 4 | 5 | 6 | 8 | 9 => {
            *p = '|' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
    match (d) {
        2 | 3 | 4 | 5 | 6 | 8 | 9 => {
            *p = '_' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
    match (d) {
        0 | 1 | 2 | 3 | 4 | 7 | 8 | 9 => {
            *p = '|' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
} }
fn botline(d: i32, var p: ptr c_char) -> void { unsafe {
    match (d) {
        0 | 2 | 6 | 8 => {
            *p = '|' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
    match (d) {
        0 | 2 | 3 | 5 | 6 | 8 => {
            *p = '_' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
    match (d) {
        0 | 1 | 3 | 4 | 5 | 6 | 7 | 8 | 9 => {
            *p = '|' as c_char;
            p = p + 1;
        }
        default => {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
} }
fn print_led(var x: c_ulong, var buf: ptr c_char) -> void { unsafe {
    var i: i32 = 0;
    var n: i32 = 0;
    var d: [32]i32 = [0, ..];
    n = if (x == 0) { 1 } else { 0 };
    while (x != 0) {
        d[n] = (x % 10) as i32;
        n += 1;
        if (n >= MAX_DIGITS) { break; }
        x = x / 10;
    }
    for (i = n - 1; i >= 0; i -= 1) {
        topline(d[i], buf);
        buf = buf + 3;
        *buf = ' ' as c_char;
        buf = buf + 1;
    }
    *buf = '\n' as c_char;
    buf = buf + 1;
    for (i = n - 1; i >= 0; i -= 1) {
        midline(d[i], buf);
        buf = buf + 3;
        *buf = ' ' as c_char;
        buf = buf + 1;
    }
    *buf = '\n' as c_char;
    buf = buf + 1;
    for (i = n - 1; i >= 0; i -= 1) {
        botline(d[i], buf);
        buf = buf + 3;
        *buf = ' ' as c_char;
        buf = buf + 1;
    }
    *buf = '\n' as c_char;
    buf = buf + 1;
    *buf = '\0' as c_char;
} }
fn main() -> i32 { unsafe {
    var buf: [160]c_char = [0, ..];
    print_led(1234567, raw_ptr(buf));
    var r: c_int = printf("%s\n", raw_ptr(buf) as ptr const c_char);
    return 0;
} }