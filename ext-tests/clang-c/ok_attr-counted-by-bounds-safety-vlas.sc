// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-bounds-safety-vlas.c
// tags: sema
// review: ok
// c-note: upstream is -verify under -fexperimental-bounds-safety (and its
// late-parse variant): counted_by on an array of struct-with-flexible-array
// elements errors (element of unknown size). SafeC has no counted_by
// attribute and no flexible array members, so the macro/attribute are dropped
// and each `T buffer[]` becomes `buffer: [1]T`. The three error cases
// (buffer_of_structs_with_{un,}annotated_vla and the const variant) keep the
// same struct shapes with the flexible member made a fixed [1] array; the
// const element type loses its qualifier. main is added for run mode; the C
// test has none.
struct has_unannotated_VLA { count: i32, buffer: [1]c_char }
struct has_annotated_VLA { count: i32, buffer: [1]c_char }
struct buffer_of_structs_with_unnannotated_vla { count: i32, Arr: [1]has_unannotated_VLA }
struct buffer_of_structs_with_annotated_vla { count: i32, Arr: [1]has_annotated_VLA }
struct buffer_of_const_structs_with_annotated_vla { count: i32, Arr: [1]has_annotated_VLA }
fn main() -> i32 {
    return 0;
}
