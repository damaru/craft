// source: refs/tinycc/tests/tests2/32_led.c
// tags: portable c89 needs-libc needs-cpp
// run:      _   _       _       _  
// run:   |  _|  _| |_| |_  |_    | 
// run:   | |_   _|   |  _| |_|   | 
// run:
// c-note: MAX_DIGITS becomes the literal 32 (buffer 160); the
// c-note: NO_MAIN main is the one translated. switch becomes
// c-note: match; *p++ writes are sequenced inside unsafe.
use io = cinclude("stdio.h");
fn topline(d: i32, var p: ptr c_char) -> void {
    unsafe {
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
    }
}
fn midline(d: i32, var p: ptr c_char) -> void {
    unsafe {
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
    }
}
fn botline(d: i32, var p: ptr c_char) -> void {
    unsafe {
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
    }
}
fn print_led(var x: c_ulong, var buf: ptr c_char) -> void {
    var n: i32 = 0;
    var d: [32]i32 = [0, ..];
    if (x == (0 as c_ulong)) {
        n = 1;
    } else {
        n = 0;
    }
    while (x != (0 as c_ulong)) {
        d[n] = (x % (10 as c_ulong)) as i32;
        n += 1;
        if (n >= 32) {
            break;
        }
        x = x / (10 as c_ulong);
    }
    var i: i32 = 0;
    i = n - 1;
    while (i >= 0) {
        topline(d[i], buf);
        unsafe {
            buf = buf + 3;
            *buf = ' ' as c_char;
            buf = buf + 1;
        }
        i -= 1;
    }
    unsafe {
        *buf = '\n' as c_char;
        buf = buf + 1;
    }
    i = n - 1;
    while (i >= 0) {
        midline(d[i], buf);
        unsafe {
            buf = buf + 3;
            *buf = ' ' as c_char;
            buf = buf + 1;
        }
        i -= 1;
    }
    unsafe {
        *buf = '\n' as c_char;
        buf = buf + 1;
    }
    i = n - 1;
    while (i >= 0) {
        botline(d[i], buf);
        unsafe {
            buf = buf + 3;
            *buf = ' ' as c_char;
            buf = buf + 1;
        }
        i -= 1;
    }
    unsafe {
        *buf = '\n' as c_char;
        buf = buf + 1;
        *buf = 0 as c_char;
    }
}
fn main() -> i32 {
    var buf: [160]c_char = [0 as c_char, ..];
    print_led(1234567 as c_ulong, (&buf[0]) as ptr c_char);
    io.printf("%s\n", (&buf[0]) as ptr c_char);
    return 0;
}
