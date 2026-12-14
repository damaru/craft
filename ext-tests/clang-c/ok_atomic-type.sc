// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-type.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `t1` became const; 3 accesses wrapped in the statement form `unsafe { ... }`; var globals `t2`, `mergetest`, `other_fn` kept mutable
// c-note: upstream expects errors for _Atomic applied to function, incomplete
// struct, array, qualified and atomic types; those error declarations are
// dropped for ok_ (an ok_ test must check clean). SafeC has no _Atomic type,
// so _Atomic(T) becomes T: t1/t2 become i32 values, the pointer variables
// become i32 slots (ptr locals do not lower), mergetest becomes a function
// pointer variable typed (i32) -> i32 (its three compatible declarations
// collapse to one), and f's array-of-pointers {&t3, 0} becomes [2]i32 = [0, 0]
// (nested/atomic pointer arrays and & of a local do not lower; decay to
// testf becomes a void call with the constant 0). testf is a declaration-only
// function in C; here it is a definition returning void. main is added for
// run mode (the C test has no main).
type atomic_int = i32;

const t1: atomic_int = 0;
var t2: i32 = 0;

fn atomic_int_fn(x: i32) -> i32 {
    return x;
}

var mergetest: (i32) -> i32 = atomic_int_fn;
var other_fn: (i32) -> i32 = atomic_int_fn;

fn testf(p: i32) -> void {
    var q: i32 = p;
    q = q;
}

fn f() -> i32 {
    var t3: i32 = 0;
    var t4: [2]i32 = [0, 0];
    t4[0] = t3;
    testf(0);
    return t4[0] + t4[1];
}

fn main() -> i32 {
    unsafe { t2 = t1; }
    var bad: i32 = f();
    unsafe { if (mergetest(3) != 3) { bad += 1;  }}
    unsafe { if (other_fn(4) != 4) { bad += 1;  }}
    return bad;
}
