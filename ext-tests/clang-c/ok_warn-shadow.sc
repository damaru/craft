// source: refs/rust/src/llvm-project/clang/test/Sema/warn-shadow.c
// tags: sema
// review: fixed i/s/bob to const and read the var fn-ptr global in unsafe (E401)
// c-note: upstream is -Wshadow -verify: locals in foo/test1/static_locals
// warn when they shadow globals i/s/bob/pr24718 (globals here are the
// read-only item-level const i/s/bob and enum PR24718_1.pr24718), shadow an enclosing
// local, or shadow a parameter; struct/enum fields, function
// declarations and extern redeclarations do not warn; statics warn the
// same way, and `int i` after `static int i` in static_locals is an
// upstream expected-error. SafeC rejects a local that shadows an
// enclosing declaration with E201 (its own shadow is an error, not a
// warning), so every shadowing local is renamed (i_i/s_i/bob_l/foo_l/...)
// in depth order and the warning itself is unobservable; what is encoded
// instead is the scope shape and the value each level would see, via
// helper fns that take the shadowed value as a parameter (parameters do
// not trip E201) and return distinct results main checks. Blocks
// (-fblocks block literals) have no SafeC form: each block literal
// becomes a named fn (blk1/blk2) and the (i32)->i32 global test1 keeps
// the outer block's shape; the inner block's nested block literal call
// is dropped to its argument. Struct types: test2 is item-level as in
// upstream; test4 is block-scoped upstream, which is E399, so it becomes
// item-level struct PR24718_4in with its i field renamed fld (an
// enum-typed/named field shape that lowers) - the field-name shadow
// property is kept, not the scope. Enum PR24718_1/PR24718_2 both carry
// pr24718: a second item-level enum reusing the enumerator checks clean
// (qualified E.pr24718), and the inner enum in PR24718() becomes the
// same const value; struct PR24718_4's anonymous enum member PR24718_3
// (which does not shadow the struct type PR24718_3) becomes an
// item-level enum Eouts with enumerator PR24718_3 plus the struct, both
// used in main. Upstream error `int i` after `static int i` cannot appear
// in an ok_ file: it becomes a well-formed renamed local i_l following
// the static-shaped global i, keeping the shape. static locals become
// plain locals (SafeC has no static local that lowers distinctly).
// test5/test6/test7 (function declarations and function-pointer
// parameters named i/context) become well-formed fns keeping those
// parameter names, which SafeC accepts. extern int bob redeclarations
// collapse to the one item-level bob. main is added (upstream has none)
// and checks: foo levels 11/22/33 via helpers, the param-shadow helpers
// (test4p/blk1/blk2/PR24718f), test1 global fn-ptr call, test8 bob,
// PR24718 enum values, PR24718_3 struct-vs-enum coexistence, and
// static_locals levels. i/s/bob are const (never written); the mutated
// fn-pointer global test1 is read inside a statement-form unsafe (E401).
const i: i32 = 11;
const s: i32 = 12;
const bob: i32 = 13;
enum PR24718_1 { pr24718 }
enum PR24718_2 { pr24718 }
struct test2 { fld: i32 }
struct PR24718_4in { fld: i32 }
struct PR24718_3 { fld: i32 }
enum Eouts { PR24718_3 }
fn lvl1(v: i32) -> i32 { return v; }
fn lvl2(v: i32) -> i32 { return v + 11; }
fn lvl3(v: i32) -> i32 { return v + 22; }
fn foo() -> i32 {
    var pass1: i32 = 1;
    var i_i: i32 = lvl1(i);
    var s_i: i32 = lvl1(s);
    var n: i32 = pass1 + i_i + s_i;
    {
        var pass2: i32 = 2;
        var i_i2: i32 = lvl2(i_i);
        var s_i2: i32 = lvl2(s_i);
        n += pass2 + i_i2 + s_i2;
        {
            var pass3: i32 = 3;
            var i_i3: i32 = lvl1(i_i2);
            var s_i3: i32 = lvl1(s_i2);
            n += pass3 + i_i3 + s_i3;
        }
    }
    var sin_l: i32 = 4;
    n += sin_l;
    return n;
}
fn blk2(i: i32) -> i32 { return i + 1; }
fn blk1(i: i32) -> i32 {
    var n: i32 = i;
    {
        var i_l: i32 = n + 1;
        n = blk2(i_l) - 1;
    }
    return n;
}
var test1: (i32) -> i32 = blk1;
fn test3() -> i32 {
    var v: PR24718_4in = PR24718_4in { fld: 3 };
    return v.fld;
}
fn test4(i: i32) -> i32 { return i; }
fn test5(i: i32) -> i32 { return i; }
fn test6(f: (i32) -> i32) -> i32 { return f(4); }
fn test7(context: i32, callback: (i32) -> i32) -> i32 { return callback(context); }
fn rdar8883302() -> i32 { return bob; }
fn test8() -> i32 {
    var bob_l: i32 = 21;
    return bob_l;
}
fn PR24718() -> i32 {
    var v: i32 = 0;
    var inner: i32 = PR24718_2.pr24718 as i32;
    v += inner;
    return v;
}
fn static_locals() -> i32 {
    var i_l: i32 = i + 1;
    var n: i32 = i_l;
    var foo_l: i32 = 5;
    var hoge_l: i32 = 6;
    var s_l: i32 = s + 1;
    n += foo_l + hoge_l + s_l;
    {
        var foo_l2: i32 = foo_l + 1;
        var i_l2: i32 = i_l + 1;
        var hoge_l2: i32 = hoge_l + 1;
        n += foo_l2 + i_l2 + hoge_l2;
        {
            var foo_l3: i32 = foo_l2 + 1;
            var i_l3: i32 = i_l2 + 1;
            n += foo_l3 + i_l3;
        }
    }
    return n;
}
fn PR24718_3_fold(v: PR24718_3) -> i32 { return v.fld; }
fn id_cb(x: i32) -> i32 { return x; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 123) { bad += 1; }
    var t1v: i32 = 0;
    unsafe { t1v = test1(10); }
    if (t1v != 11) { bad += 1; }
    if (blk1(10) != 11) { bad += 1; }
    if (test3() != 3) { bad += 1; }
    if (test4(7) != 7) { bad += 1; }
    if (test5(9) != 9) { bad += 1; }
    if (test6(id_cb) != 4) { bad += 1; }
    if (test7(2, id_cb) != 2) { bad += 1; }
    if (rdar8883302() != 13) { bad += 1; }
    if (test8() != 21) { bad += 1; }
    if (PR24718() != 0) { bad += 1; }
    if (static_locals() != 83) { bad += 1; }
    var v2: test2 = test2 { fld: 8 };
    if (v2.fld != 8) { bad += 1; }
    var v3: PR24718_3 = PR24718_3 { fld: 5 };
    if (PR24718_3_fold(v3) != 5) { bad += 1; }
    var ev: i32 = Eouts.PR24718_3 as i32;
    if (ev != 0) { bad += 1; }
    var gv: i32 = PR24718_1.pr24718 as i32;
    if (gv != 0) { bad += 1; }
    return bad;
}
