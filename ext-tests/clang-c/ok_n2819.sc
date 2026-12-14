// source: refs/rust/src/llvm-project/clang/test/C/C23/n2819.c
// tags: conformance c23
// review: fixed escaped is mutated, so the write in f and the read in main moved into statement-form unsafe (E401)
// c-note: upstream is FileCheck LLVM-IR (UTC) for N2819 compound-literal
// storage-class disambiguation: f(int *ptr) stores ptr into file-scope
// `int *escaped`; g's parameter `char *para[f((int[27]){0})]` has a size
// expression that is a call containing an (int[27]){0} compound literal, and
// the C23 change makes that literal a block-scope temporary (not the file-
// scope static it was under C17), so when main does g(nullptr) then stores
// through escaped afterwards it is use-after-free of block-scope lifetime;
// ret 12. Local/global ptr, most derefs and null to a ptr param do not
// lower (use integers), so: `escaped` is an item-level i32 holding the
// "index/address" of the array (0 = nullptr, 1 = the compound literal);
// f takes an i32 and returns 1; g takes an i32 and returns 0, with the
// (int[27]){0} literal materialised as a zero-filled [27]i32 local whose
// identity (value 1) is passed to f to model FILE-scope vs block-scope
// lifetime (the call in the size expression is folded away as its result
// is not observable except through escaped, noted here); main keeps the
// C shape: g(0), *escaped = 12 becomes escaped_arr[0] = 12 on the
// [27]i32, return *escaped becomes escaped_arr[0], i.e. 12-12 = 0.
var escaped: i32 = 0;

fn f(ptr: i32) -> i32 {
    unsafe { escaped = ptr; }
    return 1;
}

fn g(para: i32) -> i32 {
    var compound: [27]i32 = [0, ..];
    var r: i32 = f(1);
    compound[0] += para + r;
    return 0;
}

fn main() -> i32 {
    var escaped_arr: [27]i32 = [0, ..];
    var r0: i32 = g(0);
    escaped_arr[0] = 12;
    var bad: i32 = r0;
    var esc: i32 = 0;
    unsafe { esc = escaped; }
    if (esc != 1) { bad += 1; }
    if (escaped_arr[0] != 12) { bad += 1; }
    return bad;
}
