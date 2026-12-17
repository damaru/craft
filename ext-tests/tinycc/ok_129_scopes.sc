// source: refs/tinycc/tests/tests2/129_scopes.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// run: 129_scopes.c:10: ok : "!in"
// run: 129_scopes.c:11: ok : "in"
// run: 129_scopes.c:12: ok : "!in"
// run: 129_scopes.c:15: ok : "!in"
// run: 129_scopes.c:16: ok : "in"
// run: 129_scopes.c:17: ok : "!in"
// run: 129_scopes.c:20: ok : "!in"
// run: 129_scopes.c:21: ok : "in"
// run: 129_scopes.c:22: ok : "!in"
// run: 129_scopes.c:25: ok : "!in"
// run: 129_scopes.c:26: ok : "!in"
// run: 129_scopes.c:27: ok : "!in"
// run: 129_scopes.c:31: ok : "!in"
// run: 129_scopes.c:32: ok : "in"
// run: 129_scopes.c:33: ok : "!in"
// run: 129_scopes.c:36: ok : "!in"
// run: 129_scopes.c:37: ok : "in"
// run: 129_scopes.c:38: ok : "!in"
// run: 129_scopes.c:41: ok : "!in"
// run: 129_scopes.c:42: ok : "in"
// run: 129_scopes.c:43: ok : "!in"
// run: 129_scopes.c:59: ok : "c == 'a'"
// run: 129_scopes.c:69: ok : "st.a == 10"
// run: 129_scopes.c:88: ok : "!strcmp(a, "test")"
// run: 129_scopes.c:105: ok : "f5() == 10 + 4"
// run: 129_scopes.c:122: ok : "i6 == 33 && f6 == 44"
// run: 129_scopes.c:126: ok : "i6 == 11 && f6(22) == 22"
// run: 129_scopes.c:128: ok : "i6 == 33 && f6 == 44"
// run: 129_scopes.c:130: ok : "i6 == 11 && f6(22) == 22"
// run: xx7 (1) : 78 90
// run: xx7 (2) : 12 34
// c-note: The myassert macro becomes a myassert helper (ln param, since
// c-note: line is a prelude name) with __FILE__/__LINE__ spelled as
// c-note: literal line numbers. In main_1 the enumerator in is
// c-note: renamed inn (in is reserved): the outer inn is 0 and each
// c-note: inner enum{in=1} scope becomes a nested block with inn1 = 1
// c-note: (sizeof(enum{...}) is a nonzero constant, not modeled); the
// c-note: do-while block becomes while(true)+break and the switch
// c-note: block becomes match(1) default. Block-scope fn/extern
// c-note: declarations are dropped by ordering definitions first and
// c-note: accessing globals directly in unsafe. Local st in main_3 is
// c-note: renamed stv and main_6 locals i6/f6 are renamed i6v/f6v
// c-note: (struct/var and fn/local namespace collisions); the local
// c-note: strcmp decl in a4 becomes cinclude string.h. In main_7 the
// c-note: inner-scope struct xx7{c} redefinition is renamed xx7c and
// c-note: the __asm__("z7") alias is emulated by unsafe access to the
// c-note: global z7. The myassert result local st is renamed
// c-note: sts for the same collision reason.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
fn myassert(ok: bool, ln: i32, expr: str) -> void {
    var sts: str = "error";
    if (ok) {
        sts = "ok";
    }
    io.printf("129_scopes.c:%d: %s : \"%s\"\n", ln, sts, expr);
}
fn main_1() -> i32 {
    var inn: i32 = 0;
    {
        myassert(inn == 0, 10, "!in");
        {
            var inn1: i32 = 1;
            myassert(inn1 != 0, 11, "in");
        }
        myassert(inn == 0, 12, "!in");
    }
    {
        myassert(inn == 0, 15, "!in");
        match (1) {
            default => {
                var inn1: i32 = 1;
                myassert(inn1 != 0, 16, "in");
            }
        }
        myassert(inn == 0, 17, "!in");
    }
    {
        myassert(inn == 0, 20, "!in");
        while (true) {
            var inn1: i32 = 1;
            myassert(inn1 != 0, 21, "in");
            break;
        }
        myassert(inn == 0, 22, "!in");
    }
    {
        myassert(inn == 0, 25, "!in");
        while (true) {
            myassert(inn == 0, 26, "!in");
            break;
        }
        myassert(inn == 0, 27, "!in");
    }
    {
        myassert(inn == 0, 31, "!in");
        {
            var inn1: i32 = 1;
            myassert(inn1 != 0, 32, "in");
        }
        myassert(inn == 0, 33, "!in");
    }
    {
        myassert(inn == 0, 36, "!in");
        {
            var inn1: i32 = 1;
            myassert(inn1 != 0, 37, "in");
        }
        myassert(inn == 0, 38, "!in");
    }
    {
        myassert(inn == 0, 41, "!in");
        {
            var inn1: i32 = 1;
            myassert(inn1 != 0, 42, "in");
        }
        myassert(inn == 0, 43, "!in");
    }
    return 0;
}
fn func1(c: c_char) -> void {
    myassert(c == ('a' as c_char), 59, "c == 'a'");
}
fn main_2() -> i32 {
    var c: c_char = 'a' as c_char;
    func1(c);
    return 0;
}
struct st { a: i32 }
fn func() -> st {
    var sv: st = st { a: 10 };
    return sv;
}
fn main_3() -> i32 {
    var stv: st = func();
    myassert(stv.a == 10, 69, "st.a == 10");
    return 0;
}
fn a4(a: ptr c_char) -> ptr c_char {
    var r: c_int = 0 as c_int;
    unsafe {
        r = cs.strcmp(a as ptr const c_char, "test");
    }
    myassert(r == (0 as c_int), 88, "!strcmp(a, \"test\")");
    return a;
}
fn f4(md: (ptr c_char) -> ptr c_char) -> void {
    var arr: [5]c_char = ['t' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, 0 as c_char];
    var rv: ptr c_char = md((&arr[0]) as ptr c_char);
}
fn main_4() -> i32 {
    f4(a4);
    return 0;
}
var a5: [3]i32 = [0, 0, 0];
var b5: [3]i32 = [0, 0, 0];
fn f5() -> i32 {
    var rv: i32 = 0;
    unsafe {
        rv = a5[2] + b5[2];
    }
    return rv;
}
fn main_5() -> i32 {
    unsafe {
        a5[2] = 10;
        b5[2] = 4;
    }
    myassert(f5() == 10 + 4, 105, "f5() == 10 + 4");
    return 0;
}
var i6: i32 = 11;
fn f6(x: i32) -> i32 {
    return x;
}
fn main_6() -> i32 {
    {
        var i6v: i32 = 33;
        var f6v: i32 = 44;
        myassert((i6v == 33) && (f6v == 44), 122, "i6 == 33 && f6 == 44");
        {
            var gv: i32 = 0;
            unsafe {
                gv = i6;
            }
            myassert((gv == 11) && (f6(22) == 22), 126, "i6 == 11 && f6(22) == 22");
        }
        myassert((i6v == 33) && (f6v == 44), 128, "i6 == 33 && f6 == 44");
    }
    var gv2: i32 = 0;
    unsafe {
        gv2 = i6;
    }
    myassert((gv2 == 11) && (f6(22) == 22), 130, "i6 == 11 && f6(22) == 22");
    return 0;
}
struct xx7 { a: i32, b: i32 }
struct xx7c { c: i32 }
var z7: xx7 = xx7 { a: 0, b: 34 };
fn f7() -> void {
    var x: xx7c = xx7c { c: 0 };
    {
        unsafe {
            z7.a = 12;
        }
    }
    var yv: xx7c = xx7c { c: 90 };
    x.c = 78;
    io.printf("xx7 (1) : %d %d\n", x.c, yv.c);
}
fn main_7() -> i32 {
    f7();
    unsafe {
        io.printf("xx7 (2) : %d %d\n", z7.a, z7.b);
    }
    return 0;
}
fn main() -> i32 {
    main_1();
    main_2();
    main_3();
    main_4();
    main_5();
    main_6();
    main_7();
    return 0;
}
