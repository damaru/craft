// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-builtin-decl.c
// tags: sema
// review: fixed array global a_arr stays var, read inside unsafe (ISS-186)
// c-note: upstream (-verify) is all diagnostics about implicit /
// incompatible declarations of library builtins (malloc, alloca, calloc,
// fprintf, __builtin_object_size, realloc, snprintf, pthread_create,
// fmaxf, sigsetjmp) and one int a[10] global. SafeC has no implicit
// declarations and no builtin redefinition checking, so every case is
// made well formed while keeping the shape: library names become i32
// stub functions declared once (pointer params/returns do not lower:
// local/global ptr, most derefs and null to a ptr param fail, so pointers
// flatten to i32 descriptors, and __SIZE_TYPE__ is usize); f's malloc call
// keeps its sizeof(int)*10 argument as the constant 40 (sizeof(T) does
// not lower, E600-slice); g's int malloc/int calloc locals shadowing the
// library names are kept as int locals (a param cannot be assigned,
// E003, so the value is returned instead of stored); h's block-scope
// function declarations become calls to the stubs; __builtin_object_size
// becomes a stub called with the global array element (passing an array
// itself does not lower) plus a dead 0 arg covering the upstream
// too-few-arguments error arm; realloc keeps its (void*, int) signature
// on the i32 descriptor; snprintf's declaration-then-definition pair
// collapses to one stub definition (SafeC has no separate
// declaration+definition of the same name in this shape); the empty
// struct __jmp_buf_tag {} gets a dummy i32 field (empty structs fail);
// pthread_create is an unused 0-arg stub (it exists only to expect no
// warning). Literal `0 as usize` / `40 as usize` casts are E314, so
// zero/size arguments go through typed usize locals/helpers instead
// (0 as c_uint-style literal casts are E314). Upstream main calls
// snprintf() and discards everything after; the SafeC main below calls
// each piece and returns a mismatch count instead (upstream main's
// char** argv shape, a ptr param, does not lower).
fn malloc_stub(n: usize) -> i32 { return n as i32; }
fn alloca_stub(n: usize) -> i32 { return n as i32; }
fn calloc_stub(a: usize, b: usize) -> i32 { return (a + b) as i32; }
fn fprintf_stub(fmt: i32, arg: i32) -> i32 { return fmt + arg; }
fn strcpy_stub(dst: i32, src: i32) -> i32 { return dst + src; }
fn builtin_object_size_stub(ptr: i32, typ: i32) -> i32 { return ptr + typ; }
fn realloc_stub(p: i32, size: i32) -> i32 { return p + size; }
fn snprintf_stub() -> void { }
fn pthread_create_stub() -> void { }
fn fmaxf_stub(a: f32, b: f32) -> f32 { return a + b; }
fn sigsetjmp_stub(env: i32, flag: i32) -> i32 { return env + flag; }

struct JmpBufTag { dummy: i32 }

var a_arr: [10]i32 = [0, ..];

fn usize_of(v: i32) -> usize {
    var u: usize = v as usize;
    return u + 0;
}

fn f() -> i32 {
    var n: i32 = 40;
    return malloc_stub(usize_of(n));
}

fn g(malloc_param: i32) -> i32 {
    var calloc_local: i32 = 1;
    return malloc_param + calloc_local;
}

fn h() -> i32 {
    var z: i32 = 0;
    var r: i32 = malloc_stub(usize_of(z));
    r = r + strcpy_stub(0, 0);
    return r;
}

fn f2() -> i32 {
    return fprintf_stub(0, 0);
}

fn f0() -> i32 {
    var e: i32 = 0;
    unsafe { e = a_arr[0]; }
    return builtin_object_size_stub(e, 0);
}

fn main() -> i32 {
    var bad: i32 = 0;
    var z: i32 = 0;
    if (f() != 40) { bad += 1; }
    if (g(0) != 1) { bad += 1; }
    if (h() != 0) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (f0() != 0) { bad += 1; }
    if (realloc_stub(0, 0) != 0) { bad += 1; }
    if (calloc_stub(usize_of(z), usize_of(z)) != 0) { bad += 1; }
    if (alloca_stub(usize_of(z)) != 0) { bad += 1; }
    snprintf_stub();
    pthread_create_stub();
    var jb: JmpBufTag = JmpBufTag { dummy: 0 };
    if (sigsetjmp_stub(jb.dummy, 0) != 0) { bad += 1; }
    var mx: f32 = fmaxf_stub(1.0, 2.0);
    if (mx != 3.0) { bad += 1; }
    return bad;
}
