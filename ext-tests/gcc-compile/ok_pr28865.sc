// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr28865.c
// tags: portable c99
// c-note: the flexible array member field2[] is widened to str
// c-note: so the string initializers are ordinary fields; the
// c-note: dg-error expectations (initializing a flexible array
// c-note: member is rejected by current GCC) are dropped.
struct var_len {
    field1: i32,
    field2: str
}
var var_array: [3]var_len = [
    var_len { field1: 1, field2: "Long exposure noise reduction" },
    var_len { field1: 2, field2: "Shutter/AE lock buttons" },
    var_len { field1: 3, field2: "Mirror lockup" }
];
