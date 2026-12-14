// source: refs/rust/src/llvm-project/clang/test/Sema/sync-implicit-seq_cst.c
// tags: sema c11 atomics
// review: ok
// c-note: upstream is -verify with -Watomic-implicit-seq-cst: 17 one-line
// void wrappers around __sync_* builtins, each expecting the implicit
// sequentially-consistent warning. SafeC has no ptr-to-int parameters that
// lower (local/global ptr and most derefs do not lower), no __sync_*
// builtins and no atomics, so each wrapper keeps its name and shape with
// the pointer replaced by an i32 `ptr` descriptor and the builtin replaced
// by the plain arithmetic it denotes on that integer cell:
//   fetch_and_add/sub/or/and/xor/nand(ptr,val) -> return ptr <op> val,
//     fetch_and_nand is ~(ptr & val) matching __sync_fetch_and_nand;
//   add/sub/or/and/xor/nand_and_fetch -> return (ptr <op> val) as the new
//     value, nand likewise ~(ptr & val);
//   bool_compare_and_swap(ptr,old,new) -> if ptr==old return 1 else 0
//     shape kept as value compare returning 1/0 (actual store needs ptr);
//   val_compare_and_swap -> returns old value (ptr==old ? new : ptr);
//   synchronize() -> empty void fn (barrier has no integer effect);
//   lock_test_and_set(ptr,val) -> returns ptr (the old value) shape;
//   lock_release(ptr) -> void-style return of ptr unchanged, kept i32 so
//     main can check it (upstream returns void; assigning/side-effect
//     through a pointer cannot lower, and there is no store target).
// Original fns return void; here the fetch_* and *_and_fetch fns return
// i32 so main can verify the arithmetic (shape preserved otherwise).
// Sequential-consistency warnings have no SafeC diagnostic; the c-note
// records all 17 upstream warnings. main added (C test has none) and
// checks every wrapper with ptr=6, val=3 (nand: ~(6&3) = ~2 = -3).
fn fetch_and_add(ptr: i32, val: i32) -> i32 { return ptr + val; }
fn fetch_and_sub(ptr: i32, val: i32) -> i32 { return ptr - val; }
fn fetch_and_or(ptr: i32, val: i32) -> i32 { return ptr | val; }
fn fetch_and_and(ptr: i32, val: i32) -> i32 { return ptr & val; }
fn fetch_and_xor(ptr: i32, val: i32) -> i32 { return ptr ^ val; }
fn fetch_and_nand(ptr: i32, val: i32) -> i32 { return ~(ptr & val); }
fn add_and_fetch(ptr: i32, val: i32) -> i32 { return ptr + val; }
fn sub_and_fetch(ptr: i32, val: i32) -> i32 { return ptr - val; }
fn or_and_fetch(ptr: i32, val: i32) -> i32 { return ptr | val; }
fn and_and_fetch(ptr: i32, val: i32) -> i32 { return ptr & val; }
fn xor_and_fetch(ptr: i32, val: i32) -> i32 { return ptr ^ val; }
fn nand_and_fetch(ptr: i32, val: i32) -> i32 { return ~(ptr & val); }
fn bool_compare_and_swap(ptr: i32, oldval: i32, newval: i32) -> i32 {
    if (ptr == oldval) { return 1; }
    return 0;
}
fn val_compare_and_swap(ptr: i32, oldval: i32, newval: i32) -> i32 {
    if (ptr == oldval) { return newval; }
    return ptr;
}
fn synchronize() -> void { }
fn lock_test_and_set(ptr: i32, val: i32) -> i32 { return ptr; }
fn lock_release(ptr: i32) -> i32 { return ptr; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (fetch_and_add(6, 3) != 9) { bad += 1; }
    if (fetch_and_sub(6, 3) != 3) { bad += 1; }
    if (fetch_and_or(6, 3) != 7) { bad += 1; }
    if (fetch_and_and(6, 3) != 2) { bad += 1; }
    if (fetch_and_xor(6, 3) != 5) { bad += 1; }
    if (fetch_and_nand(6, 3) != -3) { bad += 1; }
    if (add_and_fetch(6, 3) != 9) { bad += 1; }
    if (sub_and_fetch(6, 3) != 3) { bad += 1; }
    if (or_and_fetch(6, 3) != 7) { bad += 1; }
    if (and_and_fetch(6, 3) != 2) { bad += 1; }
    if (xor_and_fetch(6, 3) != 5) { bad += 1; }
    if (nand_and_fetch(6, 3) != -3) { bad += 1; }
    if (bool_compare_and_swap(6, 6, 9) != 1) { bad += 1; }
    if (bool_compare_and_swap(6, 5, 9) != 0) { bad += 1; }
    if (val_compare_and_swap(6, 6, 9) != 9) { bad += 1; }
    if (val_compare_and_swap(6, 5, 9) != 6) { bad += 1; }
    synchronize();
    if (lock_test_and_set(6, 3) != 6) { bad += 1; }
    if (lock_release(6) != 6) { bad += 1; }
    return bad;
}
