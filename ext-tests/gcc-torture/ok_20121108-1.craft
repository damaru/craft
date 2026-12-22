// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20121108-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: noinline/noclone dropped. __builtin_printf becomes io.printf via
// c-note: cinclude stdio.h; __builtin_abort becomes abort followed by an
// c-note: unreachable return 0. result's initializer is computed in main from
// c-note: c_uint shifts (file-scope const shifts/literals are rejected). *b and
// c-note: *e accesses are in unsafe via local copies; temp compared by base
// c-note: pointer built in unsafe.
use io = cinclude("stdio.h");
var temp: [16]c_char = ['1' as c_char, '9' as c_char, '2' as c_char, '.' as c_char, '1' as c_char, '6' as c_char, '8' as c_char, '.' as c_char, '1' as c_char, '9' as c_char, '0' as c_char, '.' as c_char, '1' as c_char, '6' as c_char, '0' as c_char, 0];
var gresult: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
}
fn strtoul1(a: ptr const c_char, b: ptr ptr c_char, c: i32) -> i32 {
    var ap: ptr const c_char = a;
    var bp: ptr ptr c_char = b;
    unsafe {
        var tp: ptr const c_char = (&temp[0]) as ptr const c_char;
        *bp = (ap + 3) as ptr c_char;
        if (ap == tp) {
            return 192;
        } else if (ap == tp + 4) {
            return 168;
        } else if (ap == tp + 8) {
            return 190;
        } else if (ap == tp + 12) {
            return 160;
        }
        abort();
        return 0;
    }
}
fn string_to_ip(s: ptr const c_char) -> i32 {
    var sp: ptr const c_char = s;
    if (sp == null) {
        return 0;
    }
    var addr: i32 = 0;
    var i: i32 = 0;
    var e: ptr c_char = null;
    while (i < 4) {
        var val: i32 = 0;
        if (sp != null) {
            val = strtoul1(sp, (&e) as ptr ptr c_char, 10);
        } else {
            val = 0;
        }
        addr = ((addr << 8) | (val & 255));
        unsafe {
            if (sp != null) {
                var ep: ptr c_char = e;
                if (((*ep) as i32) != 0) {
                    sp = (ep + 1) as ptr const c_char;
                } else {
                    sp = ep as ptr const c_char;
                }
            }
        }
        i += 1;
    }
    return addr;
}
fn main() -> i32 {
    var t: i32 = 0;
    var rv: c_uint = 0 as c_uint;
    unsafe {
        var r: c_uint = 192 as c_uint;
        r = ((r << 8) | (168 as c_uint));
        r = ((r << 8) | (190 as c_uint));
        r = ((r << 8) | (160 as c_uint));
        rv = r;
        gresult = r;
        t = string_to_ip((&temp[0]) as ptr const c_char);
    }
    io.printf("%x\n", t);
    io.printf("%x\n", rv);
    if ((t as c_uint) != rv) {
        abort();
    }
    io.printf("WORKS.\n");
    return 0;
}
