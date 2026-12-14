// source: refs/rust/src/llvm-project/clang/test/Sema/callingconv-sysv_abi.c
// tags: sema
// review: fixed read the fn-pointer globals in a statement-form `unsafe` block (ISS-173 E401); a const fn-pointer is E511
// c-note: upstream (-verify, x86_64 linux) expects incompatible-
// function-pointer errors assigning an ms_abi function to a plain
// pointer and a sysv_abi function to an ms_abi pointer. SafeC has no
// ms_abi/sysv_abi qualifiers, so both attributes are dropped, foo/bar
// become plain definitions, and all three pointer globals become plain
// () -> void pointers initialized from foo/bar; the expected-error
// diagnostics have no SafeC equivalent. Main added (no C main).
fn foo() -> void {
}

var pfoo: () -> void = foo;

fn bar() -> void {
}

var pbar: () -> void = bar;
var pbar2: () -> void = bar;

fn main() -> i32 {
    foo();
    bar();
    // a `var` fn-pointer global is only readable inside `unsafe` (ISS-173)
    unsafe {
        pfoo();
        pbar();
        pbar2();
    }
    return 0;
}
