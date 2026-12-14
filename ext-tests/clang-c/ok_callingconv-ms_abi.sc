// source: refs/rust/src/llvm-project/clang/test/Sema/callingconv-ms_abi.c
// tags: sema
// review: fixed read the fn-pointer globals in a statement-form `unsafe` block (ISS-173 E401); a const fn-pointer is E511
// c-note: upstream (-verify, x86_64 win32/uefi) expects incompatible-
// function-pointer errors assigning an ms_abi function to a sysv_abi
// pointer and vice versa. SafeC has no ms_abi/sysv_abi qualifiers, so
// both attributes are dropped, foo/bar become plain definitions, and
// all three pointer globals become plain (void) function pointers
// initialized from foo/bar; the expected-error diagnostics have no
// SafeC equivalent. Main added for run mode (no C main).
fn foo() -> void {
}

var pfoo: () -> void = foo;

fn bar() -> void {
}

var pbar: () -> void = bar;
var pfoo2: () -> void = foo;

fn main() -> i32 {
    foo();
    bar();
    // a `var` fn-pointer global is only readable inside `unsafe` (ISS-173)
    unsafe {
        pfoo();
        pbar();
        pfoo2();
    }
    return 0;
}
