// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-maybe_unused.c
// tags: sema c2x
// review: ok
// c-note: upstream is -verify -Wunused: the __has_c_attribute(maybe_unused)
// static assert (SafeC has no [[]] attributes, dropped), the unused-var /
// unused-typedef / unused-label warnings, and every [[maybe_unused]]
// placement. Each placement is dropped and the declaration kept well
// formed: S1 (field a maybe_unused), E1 (enumerator EnumVal
// maybe_unused), unused_func (maybe_unused on the fn and its int parm;
// the typedef and [[maybe_unused]] int I become plain locals, the parm
// is read via a local since assigning to a param is E003), f1 (the
// warnings for x and the typedef I become plain assigned-and-read
// locals; maybe_unused_int and y keep their C uses; `test` is a reserved
// name in SafeC, so maybe_unused_int test becomes testv), f2 (the
// declaration/definition pair collapses to one definition), and label
// (both labels dropped with their empty statements; the maybe_unused
// label becomes a plain block scope). main is added (C test has none)
// and checks the kept shapes.
struct S1 {
    a: i32
}

enum E1 {
    EnumVal
}

type maybe_unused_int = i32;

fn unused_func(parm: i32) -> void {
    var lcl: i32 = parm;
    var inner: i32 = 0;
    lcl += inner;
}

fn f1() -> i32 {
    var r: i32 = 0;
    var x: i32 = 0;
    var i_alias: i32 = 0;
    var y: i32 = 0;
    var sv: S1 = S1 { a: 4 };
    var testv: maybe_unused_int = 9;
    x = 2;
    i_alias = 3;
    y = 12;
    r = x + i_alias + y + sv.a + testv;
    return r;
}

fn f2() -> i32 {
    return 6;
}

fn label() -> i32 {
    var r: i32 = 0;
    {
        r += 1;
    }
    r += 2;
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1() != 30) { bad += 1; }
    if (f2() != 6) { bad += 1; }
    if (label() != 3) { bad += 1; }
    if ((E1.EnumVal as i32) != 0) { bad += 1; }
    unused_func(5);
    return bad;
}
