// infer.sc: a 100% safe SafeC type-inference showcase.
//
// It demonstrates:
//   1. local bindings inferred from their initializer, with unconstrained
//      integer and float literals defaulting to i32 and f64;
//   2. contextual literal inference from an explicit type and `typeof(e)`;
//   3. generic type and const parameters inferred at a call site from the
//      value arguments (and an omitted repeated `T` in a where-bound call);
//   4. written type holes `_` solved from the function body or local use;
//   5. closure parameter types inferred from the body and use;
//   6. tuple/array element types inferred through field and index access.

use io = include(std/io.sc);
fn first(T: type, const n: usize, a: [n]T) -> T where Copy(T) {
    return a[0];
}

// T is inferred from the two integer arguments; PartialEq(T) follows.
fn same(T: type, a: T, b: T) -> bool where PartialEq(T) {
    return a == b;
}

// Private functions with omitted parameter and return types are generalised
// into schemes and monomorphised per call site.
fn identity(x) { return x; }
fn double(x) { return x + x; }

// The return type is solved from the body's expression.
fn bump(x: i32) -> _ {
    return x + 1;
}

// A parameter hole is solved from its use and the return type.
fn keep_i32(x: _) -> i32 {
    return x;
}

fn main() -> i32 {
    // Local inference and literal defaults.
    const base = 21;                         // i32
    const ratio = 1.5;                       // f64
    const doubled = base * 2;                // i32
    const mirrored: typeof(base) = base;     // typeof(e) names i32
    const contextual: u8 = 200;              // integer literal -> u8
    const local_hole: _ = base;              // local hole -> i32

    // Generic arguments inferred from values and from array shape.
    const arr = [10, 20, 30];                // [3]i32
    const from_array = first(arr);           // T = i32, n = 3
    const equal = same(2, 2);                // T = i32
    const kept = keep_i32(99);               // hole parameter -> i32
    const equal_text = same("safe", "safe"); // generic PartialEq(str)
    const id_i32 = identity(base);           // T = i32
    const id_bool = identity(true);          // T = bool
    const dbl_i32 = double(base);            // T = i32
    const dbl_f64 = double(ratio);           // T = f64

    // Return-type inference from the body.
    const bumped = bump(base);

    // Tuple element access keeps the inferred element types.
    const triple = (7, 2.5, true);           // (i32, f64, bool)
    const t0 = triple.0;                     // i32
    const t1 = triple.1;                     // f64
    const t2 = triple.2;                     // bool

    // Closure parameter types are inferred from the body/use.
    const inc = (x) => x + 1;                // x: i32
    const inc_float = (x) => x + 0.5;        // x: f64

    io.println(doubled, ratio, mirrored, contextual, local_hole,
               from_array, equal, kept, bumped, t0, t1, t2,
               inc(1), inc_float(1.0),
               equal_text, id_i32, id_bool, dbl_i32, dbl_f64);
    return 0;
}
