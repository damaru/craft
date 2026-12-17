// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38661-1.c
// tags: portable c89 gcc-ext
// c-note: __INT_MAX__ folds to 2147483647 (the case is INT_MIN).
// c-note: The const char* return is realised as str because both
// c-note: values are string literals. The switch is sequenced as
// c-note: an if (a negative match pattern draws spurious warnings).
const foo_str: str = "foo";
const empty_str: str = "";
fn func(val: i32) -> str {
    if (val == (0 - 2147483647 - 1)) {
        return foo_str;
    }
    return empty_str;
}
