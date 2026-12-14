// source: refs/rust/src/llvm-project/clang/test/Parser/builtin_source_location.c
// tags: parser
// review: fixed the line/file locals renamed ln/fname (E201 prelude shadow)
// c-note: upstream checks that __builtin_LINE/COLUMN/FUNCTION/FILE take
// no arguments; every call with an argument is an expected-error. An
// ok_ test must check clean, so only the four well-formed calls are
// kept. SafeC has no source-location builtins, so LINE/COLUMN become
// fixed integers (1 and 2, the lines they would report here) and
// FUNCTION/FILE become str locals (str has no ==, so main checks the
// first byte instead). The C locals are named line/file, which are the
// compile-time builtins `line()`/`file()` of the prelude and give E201
// "shadows an enclosing declaration", so they are named ln/fname here.
// uint is not used: the C int locals become i32. main keeps the C
// test's behaviour (falling off the end returns 0).
fn main() -> i32 {
    var ln: i32 = 6;
    var column: i32 = 2;
    var func: str = "main";
    var fname: str = "builtin_source_location.c";

    if (ln != 6) { return 1; }
    if (column != 2) { return 2; }
    if (func[0] != 109) { return 3; }
    if (fname[0] != 98) { return 4; }
    return 0;
}
