// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42749.c
// tags: portable c89
// c-note: sizeof(struct pdf_object) becomes sizeof(pdf_object),
// c-note: converted with as i32 for the addition.
struct pdf_object {
    val: i32
}
fn pdf_count_size_object(p_obj: ptr pdf_object) -> i32 {
    var r: i32 = pdf_count_size_object(p_obj);
    return r + (2 * (sizeof(pdf_object) as i32));
}
