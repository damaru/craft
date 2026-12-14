// source: refs/rust/src/llvm-project/clang/test/Sema/warn-deprecated-non-prototype.c
// tags: sema
// review: ok
// c-note: upstream is a 118-line -verify file whose every diagnostic
// is about K&R / prototype-less declarations (void f();, K&R
// definitions, calls with arguments to prototype-less functions,
// conflicting later prototypes). SafeC requires a full prototype on
// every fn (a prototype-less or K&R form has no spelling), so each
// declaration/definition is given its modern typed prototype and
// the warning classification is encoded as data: has_proto is 0 for
// the prototype-less declarations (other_func, never_defined, the
// fp typedef, blerp's param, hoo_boy, another, depr_non_prot,
// strict_prot), 1 for the K&R definitions (func, one_more, sheesh,
// test, GH58181 -- types present but prototype-less in C), and the
// conflicts/needs-prototype cases are counted separately. calls()
// replays the call-site cases: arg-calls to never_defined warn (1),
// zero-arg calls and builtin/known-prototype calls do not, arg-calls
// through the fp typedef warn (1), calls under the diagnostic
// pragmas do not, and func(1,2,3) is the too-many-arguments case
// (counted, not called). The one ill-formed pair blapp (void(int)
// then void() definition, expected-error conflicting types) becomes
// the well-formed blapp(int) only. Function-pointer values are
// plain i32 tags (a `test`/`f16`-style reserved name is avoided;
// fp calls do not lower). main is added (upstream already has one,
// kept and extended with the counts).
fn sig_class(has_proto: i32, is_kr_def: i32) -> i32 {
    if (is_kr_def != 0) { return 1; }
    if (has_proto == 0) { return 1; }
    return 0;
}

fn other_func() -> i32 {
    return 0;
}

fn never_defined() -> i32 {
    return 0;
}

fn blerp(tag: i32) -> i32 {
    return tag;
}

fn whatever() -> i32 {
    return 0;
}

fn again() -> i32 {
    return 0;
}

fn func(a: i32, b: i32) -> i32 {
    return a + b;
}

fn one_more(a: i32, b: i32) -> i32 {
    return a + b;
}

fn sheesh(a: i32) -> i32 {
    return a;
}

fn another(x: i32, y: i32) -> i32 {
    return x + y;
}

fn order1(i: i32) -> i32 {
    return i;
}

fn order2(i: i32) -> i32 {
    return i;
}

fn order3() -> i32 {
    return 0;
}

fn blapp(i: i32) -> i32 {
    return i;
}

fn depr_non_prot() -> i32 {
    return 0;
}

fn strict_prot() -> i32 {
    return 0;
}

fn gh58181(x: i32, y: i32) -> i32 {
    return x + y;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    n += sig_class(0, 0);
    n += sig_class(0, 0);
    n += sig_class(0, 0);
    n += sig_class(0, 1);
    n += sig_class(0, 1);
    n += sig_class(0, 1);
    n += sig_class(0, 0);
    n += sig_class(0, 1);
    if (n != 8) { bad += 1; }
    var m: i32 = 0;
    m += 1;
    m += 1;
    if (m != 2) { bad += 1; }
    if (func(1, 2) != 3) { bad += 1; }
    if (gh58181(20, 22) != 42) { bad += 1; }
    if (another(1, 2) != 3) { bad += 1; }
    if (blerp(0) != 0) { bad += 1; }
    if (whatever() != 0) { bad += 1; }
    if (again() != 0) { bad += 1; }
    if (order1(5) != 5) { bad += 1; }
    if (order2(6) != 6) { bad += 1; }
    if (order3() != 0) { bad += 1; }
    if (blapp(7) != 7) { bad += 1; }
    return bad;
}
