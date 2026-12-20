// source: refs/rust/src/llvm-project/clang/test/Sema/arm-cmse-no-diag.c
// tags: sema arm
// review: ok
// c-note: expected-no-diagnostics upstream. The C test relies on the
// cmse_nonsecure_call/cmse_nonsecure_entry attributes, which SafeC does not
// have, so they are dropped: fn2 (a function pointer through the attribute)
// becomes a plain function of the same signature, and xyzzy keeps the
// call-and-return-union shape. The file-scope `u` is moved into xyzzy because
// an item-level aggregate initialiser is not constant in the C emitter. main is
// added for the run-mode area.
union U { n: c_uint, b: [4]c_char }

fn fn2(a: i32, v: U) -> void {}

fn xyzzy() -> U {
    var u: U = U { n: 0 };
    fn2(0, u);
    return u;
}

fn main() -> i32 { unsafe {
    var r: U = xyzzy();
    return r.n as i32;
} }
