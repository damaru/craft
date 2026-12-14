// source: refs/rust/src/llvm-project/clang/test/Sema/warn-double-promotion.c
// tags: sema warn-double-promotion
// review: ok
// c-note: upstream is a -verify -Wdouble-promotion matrix over float/double/
// long double conversions (return, assignment, argument passing, binary
// operators, *=, conditional). long double has no SafeC type, so it folds to
// f64 (double/long double conversions become identity `as f64` on the f64
// param/local; float->f64 and double->float casts stay explicit, which is
// the well-formed shape the warnings point at -- the implicit-conversion
// forms are dropped as expected-warning shapes). Assigning to a parameter
// is E003, so void Assignment* bodies work on local copies and return the
// double/long-double results (main aggregates them, not a bare compare).
// Compound *= on a param is sequenced on the local. Conditional `i ? f : d`
// becomes an if-expression; the result is narrowed to the assignment target
// type with `as`, since mixed-type ternary promotion is the warning's point.
fn ReturnFloatFromDouble(d: f64) -> f32 {
    return d as f32;
}
fn ReturnFloatFromLongDouble(ld: f64) -> f32 {
    return ld as f32;
}
fn ReturnDoubleFromLongDouble(ld: f64) -> f64 {
    return ld;
}
fn ReturnDoubleFromFloat(f: f32) -> f64 {
    return f as f64;
}
fn ReturnLongDoubleFromFloat(f: f32) -> f64 {
    return f as f64;
}
fn ReturnLongDoubleFromDouble(d: f64) -> f64 {
    return d;
}
fn ReturnDoubleFromFloatWithExplicitCast(f: f32) -> f64 {
    return f as f64;
}
fn ReturnLongDoubleFromFloatWithExplicitCast(f: f32) -> f64 {
    return f as f64;
}
fn ReturnLongDoubleFromDoubleWithExplicitCast(d: f64) -> f64 {
    return d as f64;
}
fn Assignment(f: f32, d0: f64, ld0: f64) -> f64 {
    var d: f64 = f as f64;
    var ld: f64 = f as f64;
    ld = d;
    d = f as f64;
    ld = f as f64;
    ld = d;
    var ff: f32 = d as f32;
    ff = ld as f32;
    d = ld;
    return (d + ld + (ff as f64));
}
fn AssignmentWithExtraParens(f: f32, d0: f64, ld0: f64) -> f64 {
    var d: f64 = f as f64;
    var ld: f64 = f as f64;
    ld = d;
    d = f as f64;
    ld = f as f64;
    ld = d;
    return d + ld;
}
fn DoubleParameter(d: f64) -> f64 {
    return d;
}
fn LongDoubleParameter(ld: f64) -> f64 {
    return ld;
}
fn ArgumentPassing(f: f32, d: f64) -> f64 {
    var a: f64 = DoubleParameter(f as f64);
    var b: f64 = LongDoubleParameter(f as f64);
    var c: f64 = LongDoubleParameter(d);
    a = DoubleParameter(f as f64);
    b = LongDoubleParameter(f as f64);
    c = LongDoubleParameter(d as f64);
    return a + b + c;
}
fn BinaryOperator(f: f32, d: f64, ld: f64) -> f64 {
    var ff: f32 = (f as f64 * d) as f32;
    ff = (d * (f as f64)) as f32;
    ff = (f as f64 * ld) as f32;
    ff = (ld * (f as f64)) as f32;
    var dd: f64 = d * ld;
    dd = ld * d;
    var r1: f32 = ((f as f64) * d) as f32;
    var r2: f32 = (d * (f as f64)) as f32;
    var r3: f32 = ((f as f64) * ld) as f32;
    var r4: f32 = (ld * (f as f64)) as f32;
    var r5: f64 = ((d as f64) * ld);
    var r6: f64 = (ld * (d as f64));
    return (ff as f64) + dd + (r1 as f64) + (r2 as f64) + (r3 as f64)
        + (r4 as f64) + r5 + r6;
}
fn MultiplicationAssignment(f: f32, d0: f64, ld0: f64) -> f64 {
    var d: f64 = d0;
    d *= (f as f64);
    var ld: f64 = ld0;
    ld *= (f as f64);
    ld *= (d0 as f64);
    d *= (f as f64);
    ld *= (f as f64);
    ld *= (d0 as f64);
    var ff: f32 = f;
    ff = ((ff as f64) * d0) as f32;
    ff = ((ff as f64) * ld0) as f32;
    var dd: f64 = d0 * ld0;
    return (ff as f64) + dd + d + ld;
}
fn ConditionalOperator(f: f32, d: f64, ld: f64, i: i32) -> f64 {
    var r1: f32 = if (i != 0) { f } else { d as f32 };
    var r2: f32 = if (i != 0) { d as f32 } else { f };
    var r3: f32 = if (i != 0) { f } else { ld as f32 };
    var r4: f32 = if (i != 0) { ld as f32 } else { f };
    var r5: f64 = if (i != 0) { d } else { ld };
    var r6: f64 = if (i != 0) { ld } else { d };
    return (r1 as f64) + (r2 as f64) + (r3 as f64) + (r4 as f64) + r5 + r6;
}
fn main() -> i32 {
    var f: f32 = 2.0;
    var d: f64 = 3.0;
    var ld: f64 = 4.0;
    var acc: f64 = 0.0;
    acc += ReturnFloatFromDouble(d) as f64;
    acc += ReturnFloatFromLongDouble(ld) as f64;
    acc += ReturnDoubleFromLongDouble(ld);
    acc += ReturnDoubleFromFloat(f);
    acc += ReturnLongDoubleFromFloat(f);
    acc += ReturnLongDoubleFromDouble(d);
    acc += ReturnDoubleFromFloatWithExplicitCast(f);
    acc += ReturnLongDoubleFromFloatWithExplicitCast(f);
    acc += ReturnLongDoubleFromDoubleWithExplicitCast(d);
    acc += Assignment(f, d, ld);
    acc += AssignmentWithExtraParens(f, d, ld);
    acc += ArgumentPassing(f, d);
    acc += BinaryOperator(f, d, ld);
    acc += MultiplicationAssignment(f, d, ld);
    acc += ConditionalOperator(f, d, ld, 1);
    acc += ConditionalOperator(f, d, ld, 0);
    if (acc == 0.0) {
        return 1;
    }
    return 0;
}
