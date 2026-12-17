// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69691.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; __builtin_
// c-note: strchr/strcpy/strlen/memset/memcpy map to the cinclude
// c-note: string.h functions (strchr is declared in extern "C"
// c-note: because it is not in c99.sc) and __builtin_printf maps
// c-note: to io.printf; the C function named fn is renamed fn_s
// c-note: (fn is a keyword); v and r2 are null-initialised at
// c-note: item level and bound in main (item-level borrowing of
// c-note: var globals has no unsafe context); &r[7] is spelled
// c-note: (&r[0]) as ptr S + 7; the do-while in bar is rewritten
// c-note: as while(true) with the condition at the bottom; the
// c-note: empty asm in baz is dropped.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
}
struct S { a: [10]c_char, b: [31]ptr S }
var u: [6]c_char = [(46 as c_char), (97 as c_char), (99 as c_char), (104 as c_char), (52 as c_char), 0];
var v: [2]ptr c_char = [null, null];
var r: [7]S = [S { a: [0, ..], b: [null, ..] }, ..];
var r2: ptr S = null;
var w: ptr S = null;
fn fn_s(x: i32) -> i32 {
    unsafe {
        var sc: ptr c_char = strchr((&u[0]) as ptr const c_char, x as c_int);
        if (sc != null || x == 96) {
            return x;
        }
        abort();
        return 0;
    }
}
fn foo(x: c_char) -> i32 {
    unsafe {
        if (x == 0) {
            abort();
        }
        var a1: i32 = fn_s(x as i32);
        var b1: i32 = fn_s(x as i32);
        var c1: i32 = fn_s(x as i32);
        if (a1 >= 96 && b1 <= 122) {
            return c1 - 96;
        } else if (x == (46 as c_char)) {
            return 0;
        } else {
            var rr: c_int = io.printf("foo %d\n", x as c_int);
            return 0 - 1;
        }
    }
}
fn bar(x: ptr ptr c_char) -> void {
    unsafe {
        var bptr: ptr ptr c_char = x;
        var ch: c_char = 0;
        var d: ptr c_char = null;
        var e: [500]c_char = [0, ..];
        var f: ptr c_char = null;
        var g: [10]c_char = [0, ..];
        var z: i32 = 0;
        var l: i32 = 0;
        var h: i32 = 0;
        var i1: i32 = 0;
        var s: ptr S = null;
        w = r2;
        r2 = r2 + 1;
        while ((*bptr) != null) {
            var cp: ptr c_char = cs.strcpy((&e[0]) as ptr c_char, ((*bptr) as ptr const c_char));
            f = (&e[0]) as ptr c_char;
            while (true) {
                d = strchr((f as ptr const c_char), (32 as c_int));
                if (d != null) {
                    *d = 0;
                }
                l = (cs.strlen((f as ptr const c_char)) as i32);
                h = 0;
                s = w;
                var ms: ptr void = cs.memset((&g[0]) as ptr void, 0, sizeof([10]c_char));
                z = 0;
                while (z < l) {
                    ch = f[(z as usize)];
                    if (((ch as i32) >= 48) && ((ch as i32) <= 57)) {
                        g[(h as usize)] = (((ch as i32) - 48) as c_char);
                    } else {
                        i1 = foo(ch);
                        if (((*s).b[(i1 as usize)]) == null) {
                            var oldr2: ptr S = r2;
                            (*s).b[(i1 as usize)] = oldr2;
                            r2 = r2 + 1;
                            if (r2 == (((&r[0]) as ptr S) + 7)) {
                                abort();
                            }
                        }
                        s = (*s).b[(i1 as usize)];
                        h += 1;
                    }
                    z += 1;
                }
                var mc: ptr void = cs.memcpy((&(*s).a[0]) as ptr void, (&g[0]) as ptr const void, (10 as usize));
                if (d != null) {
                    f = d + 1;
                }
                if (d == null) {
                    break;
                }
            }
            bptr = bptr + 1;
        }
    }
}
fn baz(x: ptr c_char) -> void {
    unsafe {
        var a: [300]c_char = [0, ..];
        var b: [300]c_char = [0, ..];
        var z: i32 = 0;
        var y: i32 = 0;
        var t: i32 = 0;
        var l: i32 = 0;
        var s: ptr S = null;
        l = (cs.strlen((x as ptr const c_char)) as i32);
        a[0] = (96 as c_char);
        z = 0;
        while (z < l) {
            var arg: c_uint = (x[(z as usize)] as c_uint);
            var fv: i32 = fn_s(arg as i32);
            a[(((z as usize)) + 1)] = (fv as c_char);
            if (foo(a[(((z as usize)) + 1)]) <= 0) {
                return;
            }
            z += 1;
        }
        a[(((l as usize)) + 1)] = (96 as c_char);
        l += 2;
        var ms2: ptr void = cs.memset((&b[0]) as ptr void, 0, ((l + 2) as usize));
        if (w == null) {
            return;
        }
        z = 0;
        while (z < l) {
            s = w;
            y = z;
            while (y < l) {
                var fv2: i32 = foo(a[(y as usize)]);
                s = (*s).b[(fv2 as usize)];
                if (s == null) {
                    break;
                }
                t = 0;
                while (t <= (y - z + 2)) {
                    var sa: c_char = (*s).a[(t as usize)];
                    var ba: c_char = b[(((z + t)) as usize)];
                    if ((sa as i32) > (ba as i32)) {
                        b[(((z + t)) as usize)] = sa;
                    }
                    t += 1;
                }
                y += 1;
            }
            z += 1;
        }
        z = 3;
        while (z < (l - 2)) {
            var bv: c_char = b[(z as usize)];
            if (((bv as i32) & 1) == 1) {
            }
            z += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        v[0] = (&u[0]) as ptr c_char;
        r2 = (&r[0]) as ptr S;
        bar((&v[0]) as ptr ptr c_char);
        var c1: [6]c_char = [(97 as c_char), (97 as c_char), (97 as c_char), (97 as c_char), (97 as c_char), 0];
        baz((&c1[0]) as ptr c_char);
        return 0;
    }
}
