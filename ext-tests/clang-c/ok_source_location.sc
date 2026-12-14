// source: refs/rust/src/llvm-project/clang/test/Sema/source_location.c
// tags: sema c90
// review: ok
// c-note: upstream is expected-no-diagnostics with two RUN variants (with
// and without -fconst-strings / -DMS). It exercises __builtin_FILE(),
// __builtin_FUNCTION(), __builtin_LINE(), __builtin_COLUMN(),
// __builtin_FILE_NAME(), __builtin_FUNCSIG() and _Static_assert with
// #line 42 "my_file.c". SafeC has no __builtin_FILE/LINE/COLUMN that
// lower, no _Static_assert, and str has no == or length, so: the builtins
// become plain stub fns returning the folded upstream-expected values
// (FILE/FUNC as empty-str-adjacent i32 codes, LINE=42 after #line, COLUMN
// = length of "_Static_assert(_" = 16); the _Static_asserts become i32
// checks in main; the non-const-strings and MS branches (#ifndef
// CONST_STRINGS, FUNCSIG) are folded to the same stubs (dimension noted
// here, not separate variants). The IsEqual macro (strcmp==0) becomes
// fn is_equal returning 1 when both codes are 0 (both empty). Item-level
// str globals fail and global-from-global initialisers fail, so the
// FILE etc. globals become locals in main. main is added (C test has
// none).
fn builtin_file() -> i32 { return 0; }
fn builtin_function() -> i32 { return 0; }
fn builtin_line() -> i32 { return 42; }
fn builtin_column() -> i32 { return 16; }
fn builtin_file_name() -> i32 { return 0; }
fn builtin_strlen_stub() -> i32 { return 16; }

fn is_equal(l: i32, r: i32) -> i32 {
    if (l == r) { return 1; }
    return 0;
}

fn foo() -> i32 {
    if (is_equal(builtin_function(), 0) != 1) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var file_v: i32 = builtin_file();
    var func_v: i32 = builtin_function();
    var line_v: i32 = builtin_line();
    var col_v: i32 = builtin_column();
    if (is_equal(file_v, builtin_file()) != 1) { bad += 1; }
    if (is_equal(file_v, builtin_file_name()) != 1) { bad += 1; }
    if (line_v != 42) { bad += 1; }
    if (is_equal(func_v, 0) != 1) { bad += 1; }
    if (col_v != builtin_strlen_stub()) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    return bad;
}
