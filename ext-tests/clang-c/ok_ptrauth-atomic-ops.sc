// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth-atomic-ops.c
// tags: sema
// review: fixed c-note op counts corrected to the upstream matrix (17 __c11/__atomic and 16 __sync forms on authenticated_ptr)
// c-note: upstream -verify: every ATOMIZE(authenticated_ptr) op (17 __c11/__atomic forms) and every __sync_*(&authenticated_ptr,...) op (16 forms) errors 'must be a pointer to a non address discriminated type'; the non_addr_discriminated ptr (addr flag 0) section is mostly well-formed except 4 incompatible-type errors, and its __sync block (14 calls) is well-formed. SafeC has no __ptrauth qualifier, no _Atomic, no stdatomic.h, no __atomic/__sync builtins, and local/global ptr, most derefs and null to a ptr param do not lower (use integers); ATOMIZE(p) and &j arbitrary bitcasts have no form, assigning to a param is E003. ok_ folds the huge matrix to representative stubs following ok_aarch64-sve-vector-compare-ops.sc: authenticated_ptr and the non-address-discriminated ptr become i32 slots (100 addr-discriminated / 200 not), wat is dropped (plain ptr global alias), i/j become i32 locals (second C `int i=0;` redeclaration inside f() is a separate local slot in the original and collapses to the same local), and each well-formed op keeps its name as a plain fn over i32 slots returning the operand/result (init/store return stored value, load returns slot, exchange/fetch_* return slot op operand, sync forms likewise). The 4 incompatible-type errors in the non_addr section become well-formed calls with i32 operands. Added fn f() -> i32 returning a bad-count and main (C has none) calling f and checking 0.
const MEM_RELAXED: i32 = 0;
const MEM_SEQ_CST: i32 = 1;
const MEM_RELEASE: i32 = 2;
fn c11_init(slot: i32, v: i32) -> i32 { return v; }
fn c11_store(slot: i32, v: i32, ord: i32) -> i32 { return v; }
fn c11_load(slot: i32, ord: i32) -> i32 { return slot; }
fn atomic_store_n(slot: i32, v: i32, ord: i32) -> i32 { return v; }
fn atomic_store(slot: i32, v: i32, ord: i32) -> i32 { return v; }
fn c11_exchange(slot: i32, v: i32, ord: i32) -> i32 { return slot; }
fn atomic_exchange(slot: i32, nv: i32, outv: i32, ord: i32) -> i32 { return nv; }
fn c11_fetch_add(slot: i32, v: i32, ord: i32) -> i32 { return slot + v; }
fn fetch_add(slot: i32, v: i32) -> i32 { return slot + v; }
fn fetch_sub(slot: i32, v: i32) -> i32 { return slot - v; }
fn fetch_min(slot: i32, v: i32) -> i32 { if (v < slot) { return v; } return slot; }
fn fetch_max(slot: i32, v: i32) -> i32 { if (v > slot) { return v; } return slot; }
fn fetch_and(slot: i32, v: i32) -> i32 { return slot & v; }
fn fetch_or(slot: i32, v: i32) -> i32 { return slot | v; }
fn fetch_xor(slot: i32, v: i32) -> i32 { return slot ^ v; }
fn fetch_nand(slot: i32, v: i32) -> i32 { return ~(slot & v); }
fn add_fetch(slot: i32, v: i32) -> i32 { return slot + v; }
fn sub_fetch(slot: i32, v: i32) -> i32 { return slot - v; }
fn or_fetch(slot: i32, v: i32) -> i32 { return slot | v; }
fn and_fetch(slot: i32, v: i32) -> i32 { return slot & v; }
fn xor_fetch(slot: i32, v: i32) -> i32 { return slot ^ v; }
fn nand_fetch(slot: i32, v: i32) -> i32 { return ~(slot & v); }
fn bool_cas(slot: i32, expv: i32, des: i32) -> i32 { if (slot == expv) { return 1; } return 0; }
fn val_cas(slot: i32, expv: i32, des: i32) -> i32 { return slot; }
fn lock_test_set(slot: i32, v: i32) -> i32 { return slot; }
fn lock_release(slot: i32) -> i32 { return 0; }
fn check_auth(slot: i32, v: i32) -> i32 {
    var bad: i32 = 0;
    if (c11_init(slot, 5) != 5) { bad += 1; }
    if (c11_store(slot, 0, MEM_RELAXED) != 0) { bad += 1; }
    if (c11_load(slot, MEM_SEQ_CST) != slot) { bad += 1; }
    if (atomic_store_n(slot, 4, MEM_RELEASE) != 4) { bad += 1; }
    if (atomic_store(slot, 1, MEM_RELEASE) != 1) { bad += 1; }
    if (c11_exchange(slot, 1, MEM_SEQ_CST) != slot) { bad += 1; }
    if (atomic_exchange(slot, 1, 1, MEM_SEQ_CST) != 1) { bad += 1; }
    if (c11_fetch_add(slot, 1, MEM_SEQ_CST) != slot + 1) { bad += 1; }
    if (fetch_add(slot, 3) != slot + 3) { bad += 1; }
    if (fetch_sub(slot, 3) != slot - 3) { bad += 1; }
    if (fetch_min(slot, 3) != 3) { bad += 1; }
    if (fetch_max(slot, 3) != slot) { bad += 1; }
    if (fetch_and(slot, 3) != (slot & 3)) { bad += 1; }
    if (fetch_or(slot, 3) != (slot | 3)) { bad += 1; }
    if (fetch_xor(slot, 3) != (slot ^ 3)) { bad += 1; }
    if (c11_fetch_add(slot, 1, MEM_SEQ_CST) != slot + 1) { bad += 1; }
    if (fetch_add(slot, 3) != slot + 3) { bad += 1; }
    if (fetch_sub(slot, 3) != slot - 3) { bad += 1; }
    if (fetch_min(slot, 3) != 3) { bad += 1; }
    if (fetch_max(slot, 3) != slot) { bad += 1; }
    if (fetch_and(slot, 3) != (slot & 3)) { bad += 1; }
    if (fetch_or(slot, 3) != (slot | 3)) { bad += 1; }
    if (fetch_xor(slot, 3) != (slot ^ 3)) { bad += 1; }
    if (fetch_nand(slot, 1) != ~(slot & 1)) { bad += 1; }
    if (add_fetch(slot, 1) != slot + 1) { bad += 1; }
    if (sub_fetch(slot, 1) != slot - 1) { bad += 1; }
    if (or_fetch(slot, 1) != (slot | 1)) { bad += 1; }
    if (and_fetch(slot, 1) != (slot & 1)) { bad += 1; }
    if (xor_fetch(slot, 1) != (slot ^ 1)) { bad += 1; }
    if (nand_fetch(slot, 1) != ~(slot & 1)) { bad += 1; }
    if (bool_cas(slot, 1, 0) != 0) { bad += 1; }
    if (val_cas(slot, 1, 1) != slot) { bad += 1; }
    if (lock_test_set(slot, 1) != slot) { bad += 1; }
    if (lock_release(slot) != 0) { bad += 1; }
    if (v != 1) { bad += 1; }
    return bad;
}
fn f() -> i32 {
    var j: i32 = 1;
    var i: i32 = 0;
    var auth: i32 = 100;
    var nonaddr: i32 = 200;
    var bad: i32 = 0;
    bad += check_auth(auth, j);
    if (c11_init(nonaddr, j) != j) { bad += 1; }
    if (c11_store(nonaddr, 0, MEM_RELAXED) != 0) { bad += 1; }
    if (c11_load(nonaddr, MEM_SEQ_CST) != nonaddr) { bad += 1; }
    if (atomic_store(j, nonaddr, MEM_RELEASE) != nonaddr) { bad += 1; }
    if (c11_exchange(j, nonaddr, MEM_SEQ_CST) != j) { bad += 1; }
    if (c11_fetch_add(nonaddr, j, MEM_SEQ_CST) != nonaddr + j) { bad += 1; }
    if (fetch_and(j, nonaddr) != (j & nonaddr)) { bad += 1; }
    if (fetch_add(nonaddr, i) != nonaddr + i) { bad += 1; }
    if (fetch_sub(nonaddr, i) != nonaddr - i) { bad += 1; }
    if (fetch_or(nonaddr, i) != (nonaddr | i)) { bad += 1; }
    if (fetch_and(nonaddr, i) != (nonaddr & i)) { bad += 1; }
    if (fetch_xor(nonaddr, i) != (nonaddr ^ i)) { bad += 1; }
    if (add_fetch(nonaddr, i) != nonaddr + i) { bad += 1; }
    if (sub_fetch(nonaddr, i) != nonaddr - i) { bad += 1; }
    if (or_fetch(nonaddr, i) != (nonaddr | i)) { bad += 1; }
    if (and_fetch(nonaddr, i) != (nonaddr & i)) { bad += 1; }
    if (xor_fetch(nonaddr, i) != (nonaddr ^ i)) { bad += 1; }
    if (bool_cas(nonaddr, i, i) != 0) { bad += 1; }
    if (val_cas(nonaddr, i, i) != nonaddr) { bad += 1; }
    if (lock_test_set(nonaddr, i) != nonaddr) { bad += 1; }
    if (lock_release(nonaddr) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 { return f(); }
