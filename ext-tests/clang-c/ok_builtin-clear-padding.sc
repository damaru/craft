// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-clear-padding.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: almost every call is an
// expected-error (non-pointer arg, const pointer arg, incomplete type,
// wrong arity, function-pointer arg, flexible-array-member structs);
// only the three plain int* calls are clean. An ok_ file must check
// clean, so __builtin_clear_padding becomes a stub fn(p: i32) -> i32
// returning 1 (ptr params do not lower, so int*/struct* become i32
// handles; the const struct Foo* becomes a plain handle) and every
// expected-error form normalises to a one-argument well-formed call,
// keeping the argument expressions where they survive translation:
// test_fn (renamed: `test` is reserved in SafeC) keeps an i32 a, a struct Foo b (the empty struct gains a dummy
// i32 field because empty structs fail) and handles d/e/f; the arity
// forms in testNumArgs collapse to single calls; the function-pointer
// arg in testFunctionPointer becomes handle 0; the WithVLA* chains'
// flexible char c[] member becomes a scalar i8 field (flexible members
// have no SafeC form and struct array fields do not lower). The
// incomplete struct Incomplete and void* forms become handle 0
// (incomplete types have no SafeC form). Each test fn returns its call
// count; fn main() is added (C has none), calls all five and returns 0.
fn builtin_clear_padding(p: i32) -> i32 { return 1; }

struct Foo { dummy: i32 }

struct WithVLA { i: i32, c: i8 }
struct WithVLA2 { i2: i32, w: WithVLA }
struct WithVLA3 { w2: WithVLA2 }

fn test_fn(a: i32, b: Foo, d: i32, e: i32, f: i32) -> i32 {
    var n: i32 = 0;
    n += builtin_clear_padding(a);
    n += builtin_clear_padding(b.dummy);
    n += builtin_clear_padding(d);
    n += builtin_clear_padding(e);
    n += builtin_clear_padding(f);
    return n;
}

fn testIncomplete(v: i32, i: i32) -> i32 {
    var n: i32 = 0;
    n += builtin_clear_padding(v);
    n += builtin_clear_padding(i);
    return n;
}

fn testNumArgs(i: i32) -> i32 {
    var n: i32 = 0;
    n += builtin_clear_padding(i);
    n += builtin_clear_padding(i);
    n += builtin_clear_padding(i);
    n += builtin_clear_padding(i);
    n += builtin_clear_padding(i);
    return n;
}

fn testFunctionPointer(fp: i32) -> i32 {
    return builtin_clear_padding(0);
}

fn testVLA(w1: WithVLA, w2: WithVLA2, w3: WithVLA3) -> i32 {
    var n: i32 = 0;
    n += builtin_clear_padding(w1.i);
    n += builtin_clear_padding(w2.i2);
    n += builtin_clear_padding(w3.w2.i2);
    return n;
}

fn main() -> i32 {
    var bf: Foo = Foo { dummy: 0 };
    var w1: WithVLA = WithVLA { i: 0, c: 0 };
    var w2: WithVLA2 = WithVLA2 { i2: 0, w: WithVLA { i: 0, c: 0 } };
    var w3: WithVLA3 = WithVLA3 { w2: WithVLA2 { i2: 0, w: WithVLA { i: 0, c: 0 } } };
    var n: i32 = 0;
    n += test_fn(0, bf, 0, 0, 0);
    n += testIncomplete(0, 0);
    n += testNumArgs(0);
    n += testFunctionPointer(0);
    n += testVLA(w1, w2, w3);
    if (n != 16) { return 1; }
    return 0;
}
