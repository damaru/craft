// source: refs/rust/src/llvm-project/clang/test/Sema/restrict-qualifier.c
// tags: sema c2y
// review: fixed E401/ISS-173 migration: read-only descriptor globals t1v,t2v,t3v became const
// c-note: upstream (c2y, -pedantic) exercises restrict on typedefs:
// `restrict T1 t1` where T1 is `int (*)[2]`, T2 is `int *[2]` with
// `restrict T2`, T3 is `int *[2][2]` with `restrict T3` and a function type
// `void(T3 restrict)`, plus two expected errors: `typedef t5 restrict t6`
// (t5 is an array of pointers to function, so restrict on the fn type is
// rejected) and `typedef t7 restrict t8` (t7 is an array, restrict needs a
// pointer). All are _Generic typeof(n) static_asserts except the two errors.
// SafeC has no restrict qualifier, no _Generic, no static_assert, ptr-to-
// array types do not lower (use integers), and nested-array / array-return
// types are E600-slice (flatten), so each typedef becomes an i32 descriptor
// packing its shape: T1 (ptr to [2]int) = 12, T2 (array[2] of ptr int) = 22,
// T3 (array[2][2] of ptr int, flattened) = 23, t4 (fn ptr) = 40, t5 (array[2]
// of t4) = 41, t6 (restrict-on-t5, the rejected case) = 42, t7 (array[2] int)
// = 52, t8 (restrict-on-t7, the rejected case) = 53. The var decls t1..t3
// become i32 vars holding descriptors (locals/globals of ptr type do not
// lower; integers carry the shape). The static_assert rules are encoded as
// plain i32 predicate fns (restrict_ok1/2/3, restrict_bad_fn, restrict_bad_arr)
// returning 1 when the upstream assertion/error condition holds, and main
// checks them. The two expected errors are not reproduced as diagnostics.
// fn main added (the C test has none).
type T1 = i32;
type T2 = i32;
type T3 = i32;
type t4 = i32;
type t5 = i32;
type t6 = i32;
type t7 = i32;
type t8 = i32;

const t1v: i32 = 12;
const t2v: i32 = 22;
const t3v: i32 = 23;

fn restrict_ok1(v: i32) -> i32 {
    if (v == 12) {
        return 1;
    }
    return 0;
}

fn restrict_ok2(v: i32) -> i32 {
    if (v == 22) {
        return 1;
    }
    return 0;
}

fn restrict_ok3(v: i32) -> i32 {
    if (v == 23) {
        return 1;
    }
    return 0;
}

fn restrict_bad_fn(v: i32) -> i32 {
    if (v == 42) {
        return 1;
    }
    return 0;
}

fn restrict_bad_arr(v: i32) -> i32 {
    if (v == 53) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (restrict_ok1(t1v) != 1) {
        bad += 1;
    }
    if (restrict_ok2(t2v) != 1) {
        bad += 1;
    }
    if (restrict_ok3(t3v) != 1) {
        bad += 1;
    }
    if (restrict_bad_fn(42) != 1) {
        bad += 1;
    }
    if (restrict_bad_arr(53) != 1) {
        bad += 1;
    }
    return bad;
}
