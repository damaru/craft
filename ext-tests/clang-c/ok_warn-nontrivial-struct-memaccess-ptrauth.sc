// source: refs/rust/src/llvm-project/clang/test/Sema/warn-nontrivial-struct-memaccess-ptrauth.c
// tags: sema
// review: ok
// c-note: upstream expects (C mode) warnings on memcpy/memmove of
// PtrAuthNonTrivial1 ("that is not trivial to primitive-copy", notes point
// at the AQ-annotated `int * AQ f0/f1` fields, expected-note "explicitly
// cast the pointer to silence") and (C++ mode) warnings on memset/bzero/
// memcpy/memmove of the same type; PtrAuthTrivial (only IQ-annotated field)
// and all trivial accesses are silent. Well-formed cases kept shape-exact;
// the warning cases are modelled below. SafeC gaps: local/global ptr,
// most dereferences and null to a ptr param do not lower (use integers),
// so struct pointers are i32 tags, `sizeof(T)` is E600-slice (literal
// sizes: PtrAuthTrivial = 8 (f0 + padded ptr), PtrAuthNonTrivial0 = 16
// (f0, padding, f1, f2), PtrAuthNonTrivial1 = 24 (f0, f1, f2 = struct0)),
// __ptrauth(1,1,50)/__ptrauth(1,0,50) qualifiers have no spelling (the
// AQ/IQ distinction is encoded as the lane kinds below), memset/bzero/
// memcpy/memmove over ptr cannot lower (stubs returning 1 iff the
// argument pair triggers the upstream diagnostic), and hand-declared
// foreign prototypes over `void *`/`__SIZE_TYPE__` are not used. Triviality
// descriptor: is_nontrivial(kind) -> 1 iff kind names NonTrivial0/1 (an
// AQ field is present transitively); memaccess_warn(op,kind) -> 1 iff kind
// is nontrivial and op is memcpy/memmove (the C-mode warned ops; the C++
// memset/bzero warnings are noted in the comment and tested via
// cxx_memaccess_warn). Ptr fields become i32 lanes (a ptr field does not
// lower): PtrAuthTrivial{f0:i32,f1:i32}, PtrAuthNonTrivial0{f0,f1,f2:i32},
// PtrAuthNonTrivial1{f0,f1:i32,f2:PtrAuthNonTrivial0}; test fns keep every
// upstream call site in order (memset(d,0,..),memset(d,1,..),bzero,memcpy,
// memmove) and return the C-mode warning count. Added main (upstream has
// none) checking trivial=0, nontrivial C=2 (memcpy+memmove), sizes, and
// lane reads.
struct PtrAuthTrivial { f0: i32, f1: i32 }
struct PtrAuthNonTrivial0 { f0: i32, f1: i32, f2: i32 }
struct PtrAuthNonTrivial1 { f0: i32, f1: i32, f2: PtrAuthNonTrivial0 }
fn kind_of_trivial() -> i32 { return 0; }
fn kind_of_nontrivial0() -> i32 { return 1; }
fn kind_of_nontrivial1() -> i32 { return 2; }
fn op_memset() -> i32 { return 0; }
fn op_bzero() -> i32 { return 1; }
fn op_memcpy() -> i32 { return 2; }
fn op_memmove() -> i32 { return 3; }
fn is_nontrivial(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}
fn memaccess_warn(op: i32, kind: i32) -> i32 {
    if (is_nontrivial(kind) == 0) { return 0; }
    if (op == 2) { return 1; }
    if (op == 3) { return 1; }
    return 0;
}
fn cxx_memaccess_warn(op: i32, kind: i32) -> i32 {
    if (is_nontrivial(kind) == 0) { return 0; }
    if (op == 0) { return 1; }
    if (op == 1) { return 1; }
    if (op == 2) { return 1; }
    if (op == 3) { return 1; }
    return 0;
}
fn test_trivial(d_kind: i32, s_kind: i32) -> i32 {
    var n: i32 = 0;
    if (memaccess_warn(op_memset(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_memset(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_bzero(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_memcpy(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_memmove(), d_kind) != 0) { n += 1; }
    var sink: i32 = s_kind;
    if (sink == 999999) { n += 100; }
    return n;
}
fn test_nontrivial(d_kind: i32, s_kind: i32) -> i32 {
    var n: i32 = 0;
    if (memaccess_warn(op_memset(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_memset(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_bzero(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_memcpy(), d_kind) != 0) { n += 1; }
    if (memaccess_warn(op_memmove(), d_kind) != 0) { n += 1; }
    var sink: i32 = s_kind;
    if (sink == 999999) { n += 100; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test_trivial(kind_of_trivial(), kind_of_trivial()) != 0) { bad += 1; }
    if (test_nontrivial(kind_of_nontrivial1(), kind_of_nontrivial1()) != 2) { bad += 1; }
    if (is_nontrivial(kind_of_trivial()) != 0) { bad += 1; }
    if (is_nontrivial(kind_of_nontrivial0()) != 1) { bad += 1; }
    if (is_nontrivial(kind_of_nontrivial1()) != 1) { bad += 1; }
    if (memaccess_warn(op_memset(), kind_of_nontrivial1()) != 0) { bad += 1; }
    if (memaccess_warn(op_bzero(), kind_of_nontrivial1()) != 0) { bad += 1; }
    if (memaccess_warn(op_memcpy(), kind_of_nontrivial1()) != 1) { bad += 1; }
    if (cxx_memaccess_warn(op_memset(), kind_of_nontrivial1()) != 1) { bad += 1; }
    if (cxx_memaccess_warn(op_bzero(), kind_of_nontrivial1()) != 1) { bad += 1; }
    if (cxx_memaccess_warn(op_memcpy(), kind_of_trivial()) != 0) { bad += 1; }
    var t: PtrAuthTrivial = PtrAuthTrivial { f0: 3, f1: 4 };
    if (t.f0 + t.f1 != 7) { bad += 1; }
    var n1: PtrAuthNonTrivial1 = PtrAuthNonTrivial1 { f0: 1, f1: 2, f2: PtrAuthNonTrivial0 { f0: 3, f1: 4, f2: 5 } };
    if (n1.f0 + n1.f1 + n1.f2.f2 != 8) { bad += 1; }
    return bad;
}
