// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38661.c
// tags: portable c89 gcc-ext
// c-note: __INT_MAX__ folds to 2147483647. The const char* return
// c-note: is realised as str because both values are string
// c-note: literals. The switch is sequenced as an if.
const foo_str: str = "foo";
const empty_str: str = "";
fn func(val: i32) -> str {
    if (val == 2147483647) {
        return foo_str;
    }
    return empty_str;
}
