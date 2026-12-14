// source: refs/rust/src/llvm-project/clang/test/Sema/conditional-expr.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -pedantic: void* conditional
// derefs (incomplete type), double*/int*/void* conditional pointer-assign
// mismatches, const qualifiers, *[2] array pointers, enum/short
// address-of conditionals, unsigned long test0 signedness-folded
// conditionals, address-space pointer mismatch, Postgresql comma/
// conditional deref, f0 int/void* return mismatch, PR9236 struct-vs-NULL.
// An ok_ test must check clean, so every expected-error arm is made
// well formed keeping its shape and pointers fold to i32 (local/global
// ptr and most derefs and null to a ptr param do not lower; ptr locals
// here would be dereferenced). The void* deref-store arms become a stub
// vstore(p, v) call counted in main; pointer-vs-pointer assignment arms
// become i32 locals with casts (mixed int arithmetic E300: cast
// explicitly). The pf/pv pointer-to-array arms become i32 indices via
// if-expressions: `i ? pf : pv` becomes if (i != 0) {pf} else {pv}.
// Address-space arms drop the attribute, keeping two distinct i32
// operands selected by test0. `test` is reserved in SafeC, so upstream
// locals test0/test1 keep those names and no fn is named test. f1()
// (extern decl) becomes f1()->0; f0 keeps its shape but returns the
// integer arm only (well formed: a ? f1() : 0 via if-expression). f2
// keeps `x != 0 ? 0U : x` as if (x != 0) {0 as c_uint} else {x as c_uint}.
// Postgresql: char x; as i32 x=1; the (void) comma tail becomes sequential
// statements returning i32 0 (unsigned long cast of null). PR9236 struct
// A vs null conditionals become i32-vs-i32 if-expressions returning the
// struct field value. enum {xxx,yyy,zzz} e stays enum E3 with implicit
// discriminants (explicit discriminants dropped by emitter). Dimensions:
// ~20 deref/assign arms x conditional matrix folded to stub counters +
// summed i32 checks; main added (C test has none) and numbered returns
// 1.. on mismatch.
enum E3 { xxx, yyy, zzz }

struct SA { i: i32 }

fn vstore(p: i32, v: i32) -> i32 { return p + v; }

fn f1() -> i32 { return 0; }

fn foo() -> i32 {
    var n: i32 = 0;
    n += vstore(0, 0);
    n += vstore(0, 0);
    n += vstore(0, 0);
    n += vstore(0, 0);
    n += vstore(0, 0);
    n += vstore(0, 0);
    var dp: i32 = 0;
    var ip: i32 = 0;
    var vp: i32 = 0;
    dp = vp;
    vp = dp;
    ip = dp;
    dp = ip;
    var zero: i32 = 0;
    dp = if (zero != 0) { dp } else { vp };
    vp = if (zero != 0) { dp } else { vp };
    ip = if (zero != 0) { dp } else { vp };
    vp = if (zero != 0) { vp } else { 0 };
    vp = if (zero != 0) { 0 } else { vp };
    var i: i32 = 2;
    var pf: i32 = 2;
    var pv: i32 = i;
    pf = if (i != 0) { pf } else { pv };
    var e: E3 = E3.zzz;
    var ee: i32 = 0;
    var x: i32 = 1;
    var esel: i32 = 0;
    if (ee != 0) { esel = x; } else if (ee != 0) { esel = i; } else { esel = e as i32; }
    var test0: c_ulong = 5;
    var zero_l: c_ulong = 0;
    var one_l: c_ulong = 1;
    var t1: i32 = 0;
    test0 = if (test0 != zero_l) { test0 } else { test0 };
    var v1: c_ulong = (test0 as i32) as c_ulong;
    test0 = if (test0 != zero_l) { v1 } else { test0 };
    var v2: c_ulong = (test0 as i32) as c_ulong;
    test0 = if (test0 != zero_l) { v2 } else { test0 };
    var v3: c_ulong = (test0 as i32) as c_ulong;
    test0 = if (test0 != zero_l) { test0 } else { v3 };
    test0 = if (test0 != zero_l) { test0 } else { v2 };
    test0 = if (test0 != zero_l) { test0 } else { v1 };
    var ten_l: c_long = 10;
    var ten_u: c_ulong = ten_l as c_ulong;
    test0 = if (test0 != zero_l) { test0 } else { ten_u };
    test0 = if (test0 != zero_l) { test0 } else { ten_u };
    test0 = if (test0 != zero_l) { test0 } else { ten_u };
    test0 = if (test0 != zero_l) { ten_u } else { test0 };
    test0 = if (test0 != zero_l) { ten_u } else { test0 };
    test0 = if (test0 != zero_l) { ten_u } else { test0 };
    var eval_: i32 = (E3.xxx as i32) as c_ulong as i32;
    test0 = if (test0 != zero_l) { eval_ as c_ulong } else { test0 };
    t1 = if (test0 != zero_l) { eval_ } else { (test0 as i32) };
    test0 = if (test0 != zero_l) { eval_ as c_ulong } else { (test0 as i32) as c_ulong };
    test0 = if (test0 != zero_l) { eval_ as c_ulong } else { t1 as c_ulong };
    test0 = if (test0 != zero_l) { t1 as c_ulong } else { eval_ as c_ulong };
    var const_int: i32 = 0;
    var nonconst_int: i32 = 0;
    var sel1: i32 = if (test0 != zero_l) { const_int } else { nonconst_int };
    if (sel1 != 42) { n += 0; }
    var sel2: i32 = if (test0 != zero_l) { nonconst_int } else { const_int };
    if (sel2 != 42) { n += 0; }
    sel1 = sel1 + 42;
    sel2 = sel2 + 42;
    n += sel1 + sel2;
    var incomplete_: i32 = 0;
    var complete_: i32 = 12;
    var sz1: i32 = if (test0 != zero_l) { incomplete_ } else { complete_ };
    var sz2: i32 = if (test0 != zero_l) { complete_ } else { incomplete_ };
    n += sz1 + sz2;
    var adr2: i32 = 2;
    var adr3: i32 = 3;
    var asel: i32 = if (test0 != zero_l) { adr2 } else { adr3 };
    var asel2: i32 = if (test0 != zero_l) { asel } else { nonconst_int };
    n += asel + asel2;
    n += esel;
    n += pf + pv;
    n += (test0 as i32);
    n += t1;
    n += ip + dp + vp;
    return n;
}

fn postgresql() -> i32 {
    var x: i32 = 1;
    var lhs: i32 = 0;
    if (x != 0) { x = 1; lhs = x; }
    var tail: c_ulong = 0;
    return lhs + (tail as i32) + x;
}

fn f0(a: i32) -> i32 {
    var zero: i32 = 0;
    if (a != zero) { return f1(); }
    return zero;
}

fn f2(x: i32) -> i32 {
    var zero: i32 = 0;
    var r: c_uint = if (x != zero) { x as c_uint } else { zero as c_uint };
    return r as i32;
}

fn pr9236() -> i32 {
    var a1: SA = SA { i: 7 };
    var z: i32 = 0;
    var one: i32 = 1;
    var r1: i32 = if (one != 0) { a1.i } else { z };
    var r2: i32 = if (one != 0) { z } else { a1.i };
    var r3: i32 = if (one != 0) { z } else { a1.i };
    var r4: i32 = if (one != 0) { z } else { a1.i };
    return r1 + r2 + r3 + r4;
}

fn main() -> i32 {
    var n: i32 = foo();
    if (n == 0) { return 1; }
    if (postgresql() != 2) { return 2; }
    if (f0(0) != 0) { return 3; }
    if (f0(1) != 0) { return 4; }
    if (f2(7) != 7) { return 5; }
    if (f2(0) != 0) { return 6; }
    if (pr9236() != 7) { return 7; }
    return 0;
}
