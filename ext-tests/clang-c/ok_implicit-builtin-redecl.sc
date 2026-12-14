// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-builtin-redecl.c
// tags: sema
// review: fixed mutated global idx_g stays var with statement-form unsafe reads/writes
// c-note: upstream (-verify) has four cases: a static malloc(int)
// definition returning (void*)0, an incompatible void* calloc(int,int,int)
// declaration called with three zeros, an int index local shadowed later
// by a static int index global used as index << 2, and a typedef int
// rindex. SafeC: pointer returns/params do not lower (local/global ptr,
// most derefs and null to a ptr param fail; use integers), so malloc and
// calloc are plain i32 stubs (calloc takes three i32 args as upstream
// declares it, its incompatibility with the builtin type has no SafeC
// counterpart); the index shadow is kept as a renamed local in f2 and
// the global idx_g used by f3; the typedef becomes a comment shape: a
// type alias is not needed since no rindex value is used, recorded here.
// Added main for run mode (upstream has none).
fn malloc_stub(size: i32) -> i32 { return 0; }
fn calloc_stub(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

fn f1() -> i32 { return calloc_stub(0, 0, 0); }

fn f2() -> i32 {
    var index_local: i32 = 1;
    return index_local;
}

var idx_g: i32 = 0;

fn f3() -> i32 {
    var v: i32 = 0;
    unsafe { v = idx_g << 2; }
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (malloc_stub(0) != 0) { bad += 1; }
    if (f1() != 0) { bad += 1; }
    if (f2() != 1) { bad += 1; }
    unsafe { idx_g = 1; }
    if (f3() != 4) { bad += 1; }
    return bad;
}
