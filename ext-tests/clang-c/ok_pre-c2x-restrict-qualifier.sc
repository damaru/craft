// source: refs/rust/src/llvm-project/clang/test/Sema/pre-c2x-restrict-qualifier.c
// tags: sema c23
// review: fixed E401/ISS-173 migration: read-only scalar t1 became const, the array globals t2/t3/t5_obj/t7_obj (const array initialiser is ISS-186) are read inside statement-form `unsafe { }`
// c-note: upstream exercises the C23 `restrict` qualifier applied via typedefs
// (`restrict T1 t1` where T1 is a pointer to an array), with pedantic/pre-c2x
// warnings for array-of-pointer cases and errors for restricting a function
// type and a plain array type. SafeC has no restrict qualifier and no
// pointer-to-array or function-pointer typedefs that lower (local/global ptr
// and most derefs do not lower), so each typedef becomes an i32 descriptor or a
// flat array and the invalid restrict applications ({t4,t5,t6} restricting a
// function type, {t7,t8} restricting an array type) are dropped per the rule
// that an error-expecting ok_ file stays well formed while keeping the shape
// -- the underlying types are kept. The accepted objects keep their names and
// types insofar as they lower: t1 is non-null (a ptr param/null does not lower,
// so an i32 1 stands in), t2/t3 are flat ptr-array shapes as [2]i32 /
// [2][2]i32 (descending slices/arrays of pointers use lane fields per the
// known gaps; nested arrays here are only ever zero-initialised). main added.
type T1 = i32;

type T2 = [2]i32;

type T3 = [2][2]i32;

type t4 = i32;

type t5 = [2]i32;

type t7 = [2]i32;

const t1: T1 = 1;

var t2: T2 = [0, 0];

var t3: T3 = [[0, 0], [0, 0]];

var t5_obj: t5 = [0, 0];

var t7_obj: t7 = [0, 0];

fn main() -> i32 {
    if (t1 != 1) { return 1; }
    unsafe {
        if (t2[0] != 0 || t3[1][1] != 0 || t5_obj[1] != 0 || t7_obj[0] != 0) { return 2; }
    }
    return 0;
}
