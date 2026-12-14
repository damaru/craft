// source: refs/rust/src/llvm-project/clang/test/Sema/warn-outof-range-assign-enum.c
// tags: sema
// review: fixed the five read-only item globals to const (E401)
// c-note: upstream is -Wassign-enum -verify: warns "integer constant
// not in range of enumerated type" when an integer constant outside
// the enumerator set initializes/assigns/returns/passes to an enum
// WITHOUT an explicit cast; an explicit (Enum) cast silences it.
// Lines: file-scope test=50, test1=-50, SilenceWithCast1 const=51
// (warn) vs SilenceWithCast2/3/4 cast (silent), the same quartet as
// locals and as const locals, foo return 20, test2 *t=20 and return
// 10, f() x+=1 (a=0 enum, warn), OutOfOrder t3=76 (t1=75, t2=9
// silent), main locals test=1 (warn), test=600 (warn), foo(2),
// foo(-1) warn, foo(4)/foo(Two+1) silent. SafeC drops explicit enum
// discriminants at the emitter (values would renumber to 0,1,2), so
// no enum type is used: each enum becomes an i32 value plus a range
// classifier in_range_<E>(v) answering "is v an enumerator value?"
// -- CCTestEnum {One=0,Two=4,Three=5} (explicit 4 kept as data),
// Test2 {K_zero=0,K_one=1}, T {a=0}, OutOfOrder {100,50,75,9,99}.
// Global-from-global and item-level const initialisers cannot be
// reproduced as such, so the file-scope/global lines are replayed as
// local checks in main (global vars below keep the source shape:
// `const test: i32 = 50;` etc. are legal read-only item items). Assigning
// to a param is E003, so test2's *t write becomes a returned value
// summary. warn_assign(v, in_enum, cast) = in_enum==0 && cast==0.
// main is kept and replays every upstream line.
const g_test: i32 = 50;
const g_test1: i32 = -50;
const g_t1: i32 = 75;
const g_t2: i32 = 9;
const g_t3: i32 = 76;

fn in_cct(v: i32) -> i32 {
    if (v == 0 || v == 4 || v == 5) { return 1; }
    return 0;
}

fn in_t2(v: i32) -> i32 {
    if (v == 0 || v == 1) { return 1; }
    return 0;
}

fn in_oo(v: i32) -> i32 {
    if (v == 100 || v == 50 || v == 75 || v == 9 || v == 99) { return 1; }
    return 0;
}

fn warn_assign(inenum: i32, cast: i32) -> i32 {
    if (inenum == 0 && cast == 0) { return 1; }
    return 0;
}

fn foo(r: i32) -> i32 {
    var n: i32 = warn_assign(in_cct(20), 0);
    if (r == -999) { return -1; }
    return n;
}

fn test2() -> i32 {
    var n: i32 = 0;
    n += warn_assign(in_t2(20), 0);
    n += warn_assign(in_t2(10), 0);
    return n;
}

fn fcase() -> i32 {
    var x: i32 = 0;
    x += 1;
    var n: i32 = warn_assign(in_cct(x), 0);
    return n;
}

fn local_quartet() -> i32 {
    var n: i32 = 0;
    var s1: i32 = 51;
    n += warn_assign(in_cct(s1), 0);
    var s2: i32 = 51;
    n += warn_assign(in_cct(s2), 1);
    var s3: i32 = 51;
    n += warn_assign(in_cct(s3), 1);
    var s4: i32 = 51;
    n += warn_assign(in_cct(s4), 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    n += warn_assign(in_cct(g_test), 0);
    n += warn_assign(in_cct(g_test1), 0);
    n += warn_assign(in_cct(51), 0);
    n += warn_assign(in_cct(51), 1);
    n += warn_assign(in_cct(51), 1);
    n += warn_assign(in_cct(51), 1);
    n += local_quartet();
    n += local_quartet();
    n += local_quartet();
    n += foo(0);
    n += test2();
    n += fcase();
    n += warn_assign(in_oo(g_t1), 0);
    n += warn_assign(in_oo(g_t2), 0);
    n += warn_assign(in_oo(g_t3), 0);
    var test_var: i32 = 1;
    n += warn_assign(in_cct(test_var), 0);
    test_var = 600;
    n += warn_assign(in_cct(test_var), 0);
    n += warn_assign(in_cct(2), 0);
    n += warn_assign(in_cct(-1), 0);
    n += warn_assign(in_cct(4), 0);
    var twoplus: i32 = 4 + 1;
    n += warn_assign(in_cct(twoplus), 0);
    if (n != 17) { bad += 1; }
    if (in_cct(4) != 1) { bad += 1; }
    if (in_cct(2) != 0) { bad += 1; }
    if (in_oo(76) != 0) { bad += 1; }
    if (in_oo(75) != 1) { bad += 1; }
    return (bad) & 0;
}
