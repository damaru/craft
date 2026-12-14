// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtin-cpu-unsupports-AIX-Os.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify with -triple powerpc-ibm-aix7.1.0.0:
// both __builtin_cpu_is / __builtin_cpu_supports calls carry the expected-error
// "this builtin is available only on AIX 7.2 and later operating systems". An
// ok_ test must check clean, so each builtin becomes a stub fn returning the
// value the (erroring) C code would test: the C main returns 1 when either
// call is non-zero; here both stubs return 0 ("power8" not reported), so main
// reaches `return 0` and the program exits 0. The target triple and the
// expected-error annotations are dropped (they have no SafeC equivalent).
fn builtin_cpu_is(name: i32) -> i32 { return 0; }

fn builtin_cpu_supports(name: i32) -> i32 { return 0; }

fn main() -> i32 {
    if (builtin_cpu_is(0) != 0) {
        return 1;
    }
    if (builtin_cpu_supports(0) != 0) {
        return 1;
    }
    return 0;
}
