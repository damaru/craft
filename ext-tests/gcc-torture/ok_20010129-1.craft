// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010129-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: dg-options -mtune=i686 dropped. Function-local static long l is
// c-note: hoisted to a file-scope global; l++ sequenced explicitly and the
// c-note: pointer walk over void** uses unsafe casts.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var l: c_long = 0;
var bar: ptr ptr void = null;

fn baz1(a: ptr void) -> c_long {
    unsafe {
        const v: c_long = l;
        l = l + 1;
        return v;
    }
}

fn baz2(a: ptr const c_char) -> i32 {
    return 0;
}

fn baz3(i: i32) -> i32 {
    if i == 0 {
        abort();
    }
    return 1;
}

fn foo(a: ptr void, b: c_long, c: i32) -> i32 {
    var d: i32 = 0;
    var e: i32 = 0;
    var f: i32 = 0;
    var g: [256]c_char = [0 as c_char, ..];
    var h: ptr ptr void = null;
    g[0] = '\n' as c_char;
    g[1] = 0 as c_char;
    unsafe {
        while baz1(a) < b {
            if g[0] != (' ' as c_char) && g[0] != ('\t' as c_char) {
                f = 1;
                e = 0;
                if d == 0 && baz2((&g[0]) as ptr const c_char) == 0 {
                    if (c & 0x10) == 0 {
                        continue;
                    }
                    e = 1;
                    d = 1;
                }
                if (!(((c & 0x10) != 0) && ((c & 0x4000) != 0) && (e != 0))) && ((c & 2) != 0) {
                    continue;
                }
                if ((c & 0x2000) != 0) && baz2((&g[0]) as ptr const c_char) == 0 {
                    continue;
                }
                if ((c & 0x1408) != 0) && baz2((&g[0]) as ptr const c_char) == 0 {
                    continue;
                }
                if ((c & 0x200) != 0) && baz2((&g[0]) as ptr const c_char) == 0 {
                    continue;
                }
                if (c & 0x80) != 0 {
                    h = bar;
                    var i: i32 = 0;
                    while h != null {
                        if baz3(i) != 0 {
                            break;
                        }
                        h = (*h) as ptr ptr void;
                        i += 1;
                    }
                }
                f = 0;
            }
        }
        return 0;
    }
}

fn main() -> i32 {
    var n: ptr void = null;
    unsafe {
        bar = (&n) as ptr ptr void;
    }
    foo((&n) as ptr void, 1 as c_long, 0xc811);
    exit(0);
    return 0;
}
