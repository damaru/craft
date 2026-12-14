// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/ppc-bool.c
// tags: sema powerpc
// review: fixed E401: should_be_int stays `var`, its write and read are statement-form `unsafe`
// c-note: upstream expects no diagnostics (-verify, powerpc-apple): on this
// target `+(_Bool)0` promotes to int, so `extern __typeof(+(_Bool)0)
// should_be_int;` and `extern int should_be_int;` must name the same type.
// SafeC has no extern variable of that form and bool locals do not lower,
// so the promotion is modelled in integers: `sel` mirrors `+(_Bool)0` as
// the i32 value 0 (not a bool local), and `should_be_int` is a plain i32
// global initialised from it, keeping the claim that the promoted type is
// int. The two extern declarations collapse into one definition (a second
// i32 global of the same name would be a redefinition). fn main added
// (C has none): checks the global holds the promoted 0. The global is
// mutated, so it stays `var` and main's write/read are statement-form
// `unsafe` (ISS-173).
fn sel() -> i32 {
    var b: i32 = 0;
    return b;
}

var should_be_int: i32 = 0;

fn main() -> i32 {
    unsafe { should_be_int = sel(); }
    unsafe { if (should_be_int != 0) { return 1; } }
    return 0;
}
