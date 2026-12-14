// source: refs/rust/src/llvm-project/clang/test/Sema/arm-cmse.c
// tags: sema
// review: ok
// c-note: upstream checks the cmse_nonsecure_call/cmse_nonsecure_entry
// attributes and emits errors/warnings for their misuse. SafeC has no
// attributes, so all cmse attributes are dropped and the declarations are made
// well formed: the four callback typedefs become the same () -> void function
// pointer type, so the "incompatible function pointer types" errors vanish.
// The bodiless `extern nonsecure_fn_t baz` becomes a definition. The global
// union `u` and its aggregate initialiser are moved into xyzzy. The two
// function-pointer globals `fn2`/`fn3` become plain functions because a
// file-scope fn-pointer initialiser cannot be emitted and indirect calls are
// not lowered. The anonymous union inside struct S is named u. main is added.
type callback_ns_1t = () -> void;
type callback_1t = () -> void;
type callback_ns_2t = () -> void;
type callback_2t = () -> void;

fn foo(nsfptr: callback_ns_1t, fptr: callback_1t) -> void {
    var fp1: callback_1t = nsfptr;
    var fp2: callback_ns_1t = fptr;
    var fp3: callback_2t = fptr;
    var fp4: callback_ns_2t = nsfptr;
    fp1();
    fp2();
    fp3();
    fp4();
}

fn bar() -> void {
}

type nonsecure_fn_t = (i32) -> void;

fn baz(x: i32) -> void {
}

var v0: i32 = 0;
var v1: i32 = 0;

fn fn0() -> void {
}

fn fn1() -> void {
}

type fn2_t = () -> void;

union U { n: c_uint, b: [4]c_char }

fn xyzzy() -> U {
    var u: U = U { n: 0 };
    return u;
}

fn fn2(a: i32, u: U) -> void {
}

fn fn3(u: U, a: i32, s: struct_S) -> void {
}

struct struct_S { t: i32, u: U }

fn qux() -> void {
    var u: U = U { n: 0 };
    var s: struct_S = struct_S { t: 0, u: U { n: 0 } };
    fn2(1, u);
    fn3(u, 1, s);
}

fn main() -> i32 {
    qux();
    return 0;
}
