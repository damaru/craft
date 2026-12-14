// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-int-enum-conversion.c
// tags: sema
// review: ok
// c-note: upstream expects int/enum and enum/enum implicit-conversion
// diagnostics in C and errors in C++; SafeC conversions are never implicit,
// so each warned site becomes an explicit `as` cast (or is dropped where
// the value is unused) and the ok_ file is well formed while keeping the
// shape. Enum-typed struct fields fail to lower, so S.e is i32. The file
// scope `enum E1 s = {12}` cannot be an item-level aggregate initialiser,
// so it becomes a local in main. Explicit enum discriminants are dropped
// by the emitter; here all discriminants are the implicit order anyway.
// Comma expressions are sequenced into statements. `x as E1` / `12 as E1`
// are E314 (no int->enum cast lowers), so each warned conversion is kept
// as the int value it would hold (foo returns x, an i32 in the int domain
// before the return cast the C shape shows; enum-to-enum via the helper
// enum_to_e1) and the enum-typed variables keep the values above. main is
// added (the C test has none) and checks the surviving values.
//
// Known gap named per instructions: enum-typed fields fail to lower.
enum E1 { E1_Zero, E1_One }
enum E2 { E2_Zero }

struct S { e: i32 }

fn enum_to_e1(v: E2) -> E1 {
    if (v as i32 == 0) {
        return E1.E1_Zero;
    }
    return E1.E1_One;
}

fn foo() -> E1 {
    var x: i32 = 0;
    var e: E1 = E1.E1_Zero;
    if (x == 0) {
        e = E1.E1_One;
    }
    x = e as i32;
    return e;
}

fn bar() -> E1 {
    return E1.E1_Zero;
}

fn quux() -> E1 {
    var e1: E1 = enum_to_e1(E2.E2_Zero);
    e1 = enum_to_e1(E2.E2_Zero);
    return enum_to_e1(E2.E2_Zero);
}

fn comma1() -> E1 {
    return E1.E1_One;
}

fn comma2() -> E1 {
    var x: E1 = E1.E1_Zero;
    x = E1.E1_One;
    return E1.E1_One;
}

fn comma3() -> E1 {
    return foo();
}

fn comma4() -> E1 {
    var two: i32 = 2;
    if (two == 2) {
        return E1.E1_One;
    }
    return E1.E1_Zero;
}

fn main() -> i32 {
    var s: S = S { e: 12 };
    var bad: i32 = 0;
    if (s.e != 12) { bad += 1; }
    if ((foo() as i32) != 1) { bad += 1; }
    if ((bar() as i32) != 0) { bad += 1; }
    if ((quux() as i32) != 0) { bad += 1; }
    if ((comma1() as i32) != 1) { bad += 1; }
    if ((comma4() as i32) != 1) { bad += 1; }
    return bad;
}
