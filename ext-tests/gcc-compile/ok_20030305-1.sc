// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030305-1.c
// tags: portable c99
// c-note: the flexible array member s1_array[] is widened to [1]s1_t so
// c-note: the (intentionally excess) initializer elements become the
// c-note: ordinary first element; the dg-error expectations are dropped.
struct s1_t {
    aaa: i32,
}
struct s2_t {
    bbb: i32,
    s1_array: [1]s1_t,
}
var s2_array: [3]s2_t = [s2_t { bbb: 1, s1_array: [s1_t { aaa: 4 }] }, s2_t { bbb: 2, s1_array: [s1_t { aaa: 5 }] }, s2_t { bbb: 3, s1_array: [s1_t { aaa: 6 }] }];
