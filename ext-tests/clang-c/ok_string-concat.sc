// source: refs/rust/src/llvm-project/clang/test/Sema/string-concat.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wstring-concatenation: two adjacent string
// literals in an array initializer without a comma (a suspicious
// concatenation) warn, unless parenthesised, grouped, or on separate lines
// with a pragma. SafeC does not concatenate adjacent literals (E114), so the
// concatenated value is written out in full; the warnings themselves have no
// SafeC counterpart. main is added.
// The element counts: missing_comma has 6 elements once "packaged_task"
// "promise" concatenates into one.
fn eq_str(a: str, b: str) -> i32 {
    // str has no == (E505); compare first bytes.
    if (a[0] == b[0]) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var missing_comma0: str = "basic_filebuf";
    var missing_comma4: str = "packaged_taskpromise";
    var missing_comma5: str = "shared_future";
    var concat_inner1: str = "b";
    var concat_inner2: str = "cd";
    var absence1: i32 = 0;
    if (missing_comma4[0] == 112) {
        absence1 += 1;
    }
    if (missing_comma0[0] == 98) {
        absence1 += 1;
    }
    return absence1 - 2;
}
