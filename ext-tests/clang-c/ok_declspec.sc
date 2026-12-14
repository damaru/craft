// source: refs/rust/src/llvm-project/clang/test/Sema/declspec.c
// tags: sema
// review: fixed E401 migration: 9 read-only globals became const; corrected the stale "fn-pointer global var" note (the fn pointer is a local)
// c-note: upstream (-verify) mixes well-formed decls with expected errors:
// `T foo(..) {}` returning array (cannot return array type), attribute-
// annotated foof decl, `int typedef validTypeDecl(void){}` (function
// definition declared typedef), `struct _zend_module_entry {}` and
// `typedef struct _zend_function_entry {}` missing `;`, buggy(), type-
// qualifier probes (const f*, restrict f*, restrict on ptr-to-fn,
// restrict on struct), PR6180/PR6423 test1/test3s structs missing `;`,
// and PR8264 duplicate-specifier warnings (const const, volatile
// volatile, restrict restrict, extern extern, register register,
// inline inline, _Noreturn _Noreturn). Ok_ shape: typedef char T[4] ->
// type T = [4]c_schar (kept; foo returning T is array-return = invalid C
// and unlowerable, dropped, replaced by fn returning the length 4 as
// i32). foof __attribute__((format)) decl dropped (no attributes).
// validTypeDecl dropped (typedef fn definition is the error). The two
// _zend structs missing ; -> ZendModule/ZendFunction structs with a fake
// i32 field (empty struct fails) + gv1/gv2 i32 globals. buggy(int *x)
// ptr param -> fn buggy(x: i32) -> i32 returning x. Qualifier probes:
// typedef int f(void) -> Ftype fn type via (i32)->i32? SafeC fn types
// are `(i32) -> i32` inline; fptr = ptr to f -> a local fn-pointer
// of that type initialised to a stub; v1 const f* / v2 restrict f* /
// v3 restrict fptr / v4 f* restrict all collapse under the ptr gap to
// plain i32 globals (the restrict errors/warnings dropped). `restrict
// struct hallo;` dropped (restrict-on-struct is the error). test1/test3s
// missing-; structs -> Test1s/Test3s with i32 field; test2(void){} kept;
// typedef int test3g kept as type. Duplicate specifiers (PR8264) collapse
// to single qualifiers: pr8264_1 const kept, _2/_3/_4 globals kept plain,
// _5 local register dropped, pr8264_6 inline fn kept, _7 _Noreturn decl
// kept as plain fn decl pr8264_7_fn. Main added for run mode (no C main).
type T = [4]c_schar;

type test3g = i32;

struct ZendModule {
    x: i32,
}

struct ZendFunction {
    x: i32,
}

struct Test1s {
    x: i32,
}

struct Test3s {
    x: i32,
}

const gv1: i32 = 0;

const gv2: i32 = 0;

const v1: i32 = 0;

const v2: i32 = 0;

const v3: i32 = 0;

const v4: i32 = 0;

const pr8264_1: i32 = 0;

const pr8264_2: i32 = 0;

const pr8264_3: i32 = 0;

const pr8264_4: i32 = 0;

fn foo_len(n: i32, m: i32) -> i32 {
    return 4;
}

fn buggy(x: i32) -> i32 {
    return x;
}

fn f_impl(x: i32) -> i32 {
    return x;
}

fn pr8264_6() -> void {
}

fn pr8264_7_fn() -> void {
}

fn test2() -> void {
}

fn main() -> i32 {
    if (foo_len(1, 2) != 4) { return 1; }
    if (buggy(5) != 5) { return 2; }
    var tv: T = [0, 0, 0, 0];
    if (tv[0] != 0) { return 3; }
    var fp: (i32) -> i32 = f_impl;
    if (fp(9) != 9) { return 4; }
    var loc5: i32 = 0;
    if (loc5 != 0) { return 5; }
    if (pr8264_1 != 0) { return 6; }
    pr8264_6();
    pr8264_7_fn();
    test2();
    return 0;
}
