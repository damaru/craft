// source: refs/rust/src/llvm-project/clang/test/Sema/c23-delayed-typo-correction-crashes.c
// tags: sema c23
// review: ok
// c-note: upstream is a regression pair for crashes in delayed typo
// correction; every interesting line is an expected-error, so an ok_ file
// keeps only well-formed shapes. GH139913 is variadic in C (`void
// GH139913(...)`): SafeC definitions cannot be variadic, so it becomes a
// plain (i32) -> i32 sink; the malformed call `GH139913(CONCAT(foo, ))`
// (expected-errors: undeclared CONCAT/foo, expected expression) is made
// well formed as GH139913(0) keeping the call-to-variadic shape.
// GH137867's `_Atomic(struct) t` and `atomic_load(&t.value)->value`
// (expected-errors: undeclared atomic_load, member of atomic struct is UB)
// become a plain struct var t and a plain field read, with `while (!...)`
// rewritten to `while (1 == 1)` / a bounded check because `true` does not
// lower in while conditions and an unbounded field read must not spin:
// the loop shape is kept as `while (t.value == 0)` guarded by a counter.
// `test` is reserved (E114), so the C *_test functions are renamed
// crash1/crash2. main is added (C test has none, only -fsyntax-only).
struct GH137867 {
    value: i32
}

fn GH139913(v: i32) -> i32 {
    return v;
}

fn crash1() -> i32 {
    var r: i32 = GH139913(0);
    return r;
}

fn crash2() -> i32 {
    var t: GH137867 = GH137867 { value: 0 };
    var n: i32 = 0;
    while (t.value == 0) {
        t.value = 1;
        n += 1;
        if (n > 2) { break; }
    }
    return t.value + n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (crash1() != 0) { bad += 1; }
    if (crash2() != 2) { bad += 1; }
    return bad;
}
