// source: refs/rust/src/llvm-project/clang/test/Sema/tautological-pointer-comparison.c
// tags: sema
// review: ok
// c-note: upstream -verify (plus -fwrapv-pointer variant expecting no
// diagnostics): comparisons of ptr+unsigned-index against ptr are
// tautological (`ptr+index < ptr` always false, `ptr+index >= ptr` always
// true, and the mirrored forms), with negative tests for the wrong
// predicate, a signed index, unrelated pointers ptr2, and non-pointer
// operands. SafeC pointer locals/params and pointer arithmetic do not
// lower, so each `const char *ptr` becomes an i32 base descriptor and
// `unsigned index` stays c_uint; every comparison is then the plain
// integer comparison of (base + index) against base, which has exactly
// the truth values clang warns about (index is a c_uint, lifted to
// c_ulonglong for the addition so mixed arithmetic E300 is avoided).
// The result of each such comparison is i32 0/1 (bool locals do not
// lower; upstream returns the C comparison as int). The array variant
// keeps its shape with base 0. Negative tests keep their exact integer
// forms: signed index uses i32 arithmetic, unrelated pointers use two
// bases, non-pointer operands use c_uint base. With base=100, index=3
// the tautological rows are always-false/always-true as annotated
// upstream, and the signed/unrelated/non-pointer rows are evaluated
// literally. Canonical-expression notes: `ptr + index` and
// `index + ptr` fold to the same sum - both spellings kept.
fn add_ptr_idx_ult_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) < base) { return 1; }
    return 0;
}
fn add_idx_ptr_ult_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((idx + base) < base) { return 1; }
    return 0;
}
fn ptr_ugt_add_ptr_idx(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if (base > (base + idx)) { return 1; }
    return 0;
}
fn ptr_ugt_add_idx_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if (base > (idx + base)) { return 1; }
    return 0;
}
fn add_ptr_idx_uge_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) >= base) { return 1; }
    return 0;
}
fn add_idx_ptr_uge_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((idx + base) >= base) { return 1; }
    return 0;
}
fn ptr_ule_add_ptr_idx(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if (base <= (base + idx)) { return 1; }
    return 0;
}
fn ptr_ule_add_idx_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if (base <= (idx + base)) { return 1; }
    return 0;
}
fn add_ptr_idx_ult_ptr_array(index: c_uint) -> i32 {
    var base: c_ulonglong = 0;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) < base) { return 1; }
    return 0;
}
fn add_ptr_idx_ule_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) <= base) { return 1; }
    return 0;
}
fn add_ptr_idx_ugt_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) > base) { return 1; }
    return 0;
}
fn ptr_uge_add_idx_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if (base >= (idx + base)) { return 1; }
    return 0;
}
fn ptr_ult_add_idx_ptr(ptr_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if (base < (idx + base)) { return 1; }
    return 0;
}
fn add_ptr_idx_ult_ptr_signed(ptr_addr: i32, index: i32) -> i32 {
    if ((ptr_addr + index) < ptr_addr) { return 1; }
    return 0;
}
fn add_ptr_idx_ult_ptr2(ptr_addr: i32, ptr2_addr: i32, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_addr as c_ulonglong;
    var base2: c_ulonglong = ptr2_addr as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) < base2) { return 1; }
    return 0;
}
fn add_ptr_idx_ult_ptr_not_pointer(ptr_val: c_uint, index: c_uint) -> i32 {
    var base: c_ulonglong = ptr_val as c_ulonglong;
    var idx: c_ulonglong = index as c_ulonglong;
    if ((base + idx) < base) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var idx: c_uint = 3;
    if (add_ptr_idx_ult_ptr(100, idx) != 0) { bad += 1; }
    if (add_idx_ptr_ult_ptr(100, idx) != 0) { bad += 1; }
    if (ptr_ugt_add_ptr_idx(100, idx) != 0) { bad += 1; }
    if (ptr_ugt_add_idx_ptr(100, idx) != 0) { bad += 1; }
    if (add_ptr_idx_uge_ptr(100, idx) != 1) { bad += 1; }
    if (add_idx_ptr_uge_ptr(100, idx) != 1) { bad += 1; }
    if (ptr_ule_add_ptr_idx(100, idx) != 1) { bad += 1; }
    if (ptr_ule_add_idx_ptr(100, idx) != 1) { bad += 1; }
    if (add_ptr_idx_ult_ptr_array(idx) != 0) { bad += 1; }
    if (add_ptr_idx_ule_ptr(100, idx) != 0) { bad += 1; }
    if (add_ptr_idx_ugt_ptr(100, idx) != 1) { bad += 1; }
    if (ptr_uge_add_idx_ptr(100, idx) != 0) { bad += 1; }
    if (ptr_ult_add_idx_ptr(100, idx) != 1) { bad += 1; }
    if (add_ptr_idx_ult_ptr_signed(100, -3) != 1) { bad += 1; }
    if (add_ptr_idx_ult_ptr_signed(100, 3) != 0) { bad += 1; }
    if (add_ptr_idx_ult_ptr2(100, 200, idx) != 1) { bad += 1; }
    if (add_ptr_idx_ult_ptr2(100, 50, idx) != 0) { bad += 1; }
    if (add_ptr_idx_ult_ptr_not_pointer(100, idx) != 0) { bad += 1; }
    return bad;
}
