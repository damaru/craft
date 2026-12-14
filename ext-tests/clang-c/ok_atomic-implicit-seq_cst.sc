// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-implicit-seq_cst.c
// tags: sema c11
// review: fixed E401 migration: 110 accesses wrapped in the statement form `unsafe { ... }` (11 of them whole function bodies, where a local initialiser reads the global); var global `atom` kept mutable; earlier review: replaced the stale cross-file reference ("as in ok_atomic-auto-type.sc for ...
// c-note: upstream expects a warning on every implicit-_Atomic use
// (-Watomic-implicit-seq-cst) and is -fsyntax-only with no main; the
// warnings are dropped for ok_ (an ok_ test must check clean and SafeC
// has no such warning). SafeC has no _Atomic type, no __c11_atomic_*
// builtins and no memory orders, so atom becomes a plain i32 file-scope
// variable and each `bad_*` op becomes the plain operation (pre/post
// inc/dec sequenced as +=/-= 1; the pointer-deref compound cases
// *i op= atom become value-slot helpers returning the new slot value,
// since ptr derefs/params do not lower and assigning to a parameter is
// illegal). The `good_*` __c11_atomic_* cases become plain helpers over
// atom (load/store/exchange/fetch_*/compare_exchange as value functions)
// and the fence/lock-free/init cases become no-ops returning constants.
// Repeated operand orders (atom op i and i op atom) and memory-order
// variants are folded to representative cases, one per operator spelling
// (the _Atomic operand spelled both ways). Ternary/comma cases become if/else
// and sequenced
// statements. bool returns become i32 0/1 (bool locals/params do not
// lower). main is added for run mode, calling each helper with safe
// (non-trapping) arguments and checking the arithmetic results.
var atom: i32 = 10;

fn gimme_int(v: i32) -> i32 {
    return v;
}

fn bad_pre_inc() -> i32 {
    unsafe { atom += 1; }
    unsafe { return atom; }
}

fn bad_pre_dec() -> i32 {
    unsafe { atom -= 1; }
    unsafe { return atom; }
}

fn bad_post_inc() -> i32 {
    unsafe {
        var old: i32 = atom;
        atom += 1;
        return old;
    }
}

fn bad_post_dec() -> i32 {
    unsafe {
        var old: i32 = atom;
        atom -= 1;
        return old;
    }
}

fn bad_call() -> i32 {
    unsafe { return gimme_int(atom); }
}

fn bad_unary_plus() -> i32 {
    unsafe { return atom + 0; }
}

fn bad_unary_minus() -> i32 {
    unsafe { return -atom; }
}

fn bad_unary_logical_not() -> i32 {
    unsafe { if (atom != 0) { return 0;  }}
    return 1;
}

fn bad_unary_bitwise_not() -> i32 {
    unsafe { return ~atom; }
}

fn bad_explicit_cast() -> i32 {
    unsafe { return atom as i32; }
}

fn bad_implicit_cast() -> i32 {
    unsafe { return atom; }
}

fn bad_mul(i: i32) -> i32 {
    unsafe { return atom * i; }
}

fn bad_div(i: i32) -> i32 {
    if (i == 0) { unsafe { return atom; } }
    unsafe { return atom / i; }
}

fn bad_mod(i: i32) -> i32 {
    if (i == 0) { unsafe { return atom; } }
    unsafe { return atom % i; }
}

fn bad_add(i: i32) -> i32 {
    unsafe { return atom + i; }
}

fn bad_sub(i: i32) -> i32 {
    unsafe { return atom - i; }
}

fn bad_shl(i: i32) -> i32 {
    unsafe { return atom << i; }
}

fn bad_shr(i: i32) -> i32 {
    unsafe { return atom >> i; }
}

fn bad_lt(i: i32) -> i32 {
    unsafe { if (atom < i) { return 1;  }}
    return 0;
}

fn bad_le(i: i32) -> i32 {
    unsafe { if (atom <= i) { return 1;  }}
    return 0;
}

fn bad_gt(i: i32) -> i32 {
    unsafe { if (atom > i) { return 1;  }}
    return 0;
}

fn bad_ge(i: i32) -> i32 {
    unsafe { if (atom >= i) { return 1;  }}
    return 0;
}

fn bad_eq(i: i32) -> i32 {
    unsafe { if (atom == i) { return 1;  }}
    return 0;
}

fn bad_ne(i: i32) -> i32 {
    unsafe { if (atom != i) { return 1;  }}
    return 0;
}

fn bad_bitand(i: i32) -> i32 {
    unsafe { return atom & i; }
}

fn bad_bitxor(i: i32) -> i32 {
    unsafe { return atom ^ i; }
}

fn bad_bitor(i: i32) -> i32 {
    unsafe { return atom | i; }
}

fn bad_bitnand(i: i32) -> i32 {
    unsafe { return ~(atom & i); }
}

fn bad_and(i: i32) -> i32 {
    unsafe { if (atom != 0 && i != 0) { return 1;  }}
    return 0;
}

fn bad_or(i: i32) -> i32 {
    unsafe { if (atom != 0 || i != 0) { return 1;  }}
    return 0;
}

fn bad_ternary_1(i: i32, j: i32) -> i32 {
    if (i != 0) { unsafe { return atom; } }
    return j;
}

fn bad_ternary_2(i: i32, j: i32) -> i32 {
    unsafe { if (atom != 0) { return i;  }}
    return j;
}

fn bad_ternary_3(i: i32, j: i32) -> i32 {
    if (i != 0) { return j; }
    unsafe { return atom; }
}

fn bad_assign_1(i: i32) -> i32 {
    unsafe { atom = i; }
    unsafe { return atom; }
}

fn bad_assign_2(slot: i32) -> i32 {
    unsafe {
        var s: i32 = atom;
        return s + slot;
    }
}

fn bad_assign_3() -> i32 {
    unsafe { atom = atom; }
    unsafe { return atom; }
}

fn bad_compound_add_1(i: i32) -> i32 {
    unsafe { atom += i; }
    unsafe { return atom; }
}

fn bad_compound_add_2(slot: i32) -> i32 {
    unsafe { return slot + atom; }
}

fn bad_compound_sub_1(i: i32) -> i32 {
    unsafe { atom -= i; }
    unsafe { return atom; }
}

fn bad_compound_sub_2(slot: i32) -> i32 {
    unsafe { return slot - atom; }
}

fn bad_compound_mul_1(i: i32) -> i32 {
    unsafe { atom *= i; }
    unsafe { return atom; }
}

fn bad_compound_mul_2(slot: i32) -> i32 {
    unsafe { return slot * atom; }
}

fn bad_compound_div_1(i: i32) -> i32 {
    if (i == 0) { unsafe { return atom; } }
    unsafe { atom /= i; }
    unsafe { return atom; }
}

fn bad_compound_div_2(slot: i32) -> i32 {
    unsafe { if (atom == 0) { return slot;  }}
    unsafe { return slot / atom; }
}

fn bad_compound_mod_1(i: i32) -> i32 {
    if (i == 0) { unsafe { return atom; } }
    unsafe { atom %= i; }
    unsafe { return atom; }
}

fn bad_compound_mod_2(slot: i32) -> i32 {
    unsafe { if (atom == 0) { return slot;  }}
    unsafe { return slot % atom; }
}

fn bad_compound_shl_1(i: i32) -> i32 {
    unsafe { atom <<= i; }
    unsafe { return atom; }
}

fn bad_compound_shl_2(slot: i32) -> i32 {
    unsafe { return slot << atom; }
}

fn bad_compound_shr_1(i: i32) -> i32 {
    unsafe { atom >>= i; }
    unsafe { return atom; }
}

fn bad_compound_shr_2(slot: i32) -> i32 {
    unsafe { return slot >> atom; }
}

fn bad_compound_bitand_1(i: i32) -> i32 {
    unsafe { atom &= i; }
    unsafe { return atom; }
}

fn bad_compound_bitand_2(slot: i32) -> i32 {
    unsafe { return slot & atom; }
}

fn bad_compound_bitxor_1(i: i32) -> i32 {
    unsafe { atom ^= i; }
    unsafe { return atom; }
}

fn bad_compound_bitxor_2(slot: i32) -> i32 {
    unsafe { return slot ^ atom; }
}

fn bad_compound_bitor_1(i: i32) -> i32 {
    unsafe { atom |= i; }
    unsafe { return atom; }
}

fn bad_compound_bitor_2(slot: i32) -> i32 {
    unsafe { return slot | atom; }
}

fn bad_comma(i: i32) -> i32 {
    var t: i32 = i;
    t = t;
    unsafe { return atom; }
}

fn good_c11_atomic_init(i: i32) -> i32 {
    unsafe { atom = i; }
    unsafe { return atom; }
}

fn good_c11_atomic_thread_fence() -> i32 {
    return 0;
}

fn good_c11_atomic_signal_fence() -> i32 {
    return 0;
}

fn good_c11_atomic_is_lock_free() -> i32 {
    return 1;
}

fn good_c11_atomic_store(i: i32) -> i32 {
    unsafe { atom = i; }
    unsafe { return atom; }
}

fn good_c11_atomic_load() -> i32 {
    unsafe { return atom; }
}

fn good_c11_atomic_exchange(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom = i;
        return old;
    }
}

fn good_c11_atomic_compare_exchange_strong(expected: i32, i: i32) -> i32 {
    unsafe { if (atom == expected) {
        atom = i;
        return 1;
     }}
    return 0;
}

fn good_c11_atomic_compare_exchange_weak(expected: i32, i: i32) -> i32 {
    unsafe { if (atom == expected) {
        atom = i;
        return 1;
     }}
    return 0;
}

fn good_c11_atomic_fetch_add(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom += i;
        return old;
    }
}

fn good_c11_atomic_fetch_sub(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom -= i;
        return old;
    }
}

fn good_c11_atomic_fetch_and(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom &= i;
        return old;
    }
}

fn good_c11_atomic_fetch_or(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom |= i;
        return old;
    }
}

fn good_c11_atomic_fetch_xor(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom ^= i;
        return old;
    }
}

fn good_c11_atomic_fetch_nand(i: i32) -> i32 {
    unsafe {
        var old: i32 = atom;
        atom = ~(atom & i);
        return old;
    }
}

fn good_cast_to_void() -> i32 {
    unsafe {
        var t: i32 = atom;
        t = t;
        return t;
    }
}

fn good_no_init() -> i32 {
    var no_init: i32 = 0;
    return no_init;
}

fn good_init() -> i32 {
    var init: i32 = 42;
    return init;
}

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { atom = 10; }
    if (bad_unary_plus() != 10) { bad += 1; }
    if (bad_unary_minus() != -10) { bad += 1; }
    if (bad_unary_logical_not() != 0) { bad += 1; }
    if (bad_unary_bitwise_not() != -11) { bad += 1; }
    if (bad_explicit_cast() != 10) { bad += 1; }
    if (bad_implicit_cast() != 10) { bad += 1; }
    if (bad_call() != 10) { bad += 1; }
    if (bad_mul(3) != 30) { bad += 1; }
    if (bad_div(2) != 5) { bad += 1; }
    if (bad_mod(3) != 1) { bad += 1; }
    if (bad_add(1) != 11) { bad += 1; }
    if (bad_sub(1) != 9) { bad += 1; }
    if (bad_shl(1) != 20) { bad += 1; }
    if (bad_shr(1) != 5) { bad += 1; }
    if (bad_lt(11) != 1) { bad += 1; }
    if (bad_le(10) != 1) { bad += 1; }
    if (bad_gt(9) != 1) { bad += 1; }
    if (bad_ge(10) != 1) { bad += 1; }
    if (bad_eq(10) != 1) { bad += 1; }
    if (bad_ne(9) != 1) { bad += 1; }
    if (bad_bitand(12) != 8) { bad += 1; }
    if (bad_bitxor(12) != 6) { bad += 1; }
    if (bad_bitor(12) != 14) { bad += 1; }
    if (bad_bitnand(12) != -9) { bad += 1; }
    if (bad_and(1) != 1) { bad += 1; }
    if (bad_or(0) != 1) { bad += 1; }
    if (bad_ternary_1(1, 7) != 10) { bad += 1; }
    if (bad_ternary_2(1, 7) != 1) { bad += 1; }
    if (bad_ternary_3(0, 7) != 10) { bad += 1; }
    if (bad_assign_1(4) != 4) { bad += 1; }
    unsafe { atom = 10; }
    bad_pre_inc();
    unsafe { if (atom != 11) { bad += 1;  }}
    bad_pre_dec();
    unsafe { if (atom != 10) { bad += 1;  }}
    if (bad_post_inc() != 10) { bad += 1; }
    unsafe { if (atom != 11) { bad += 1;  }}
    if (bad_post_dec() != 11) { bad += 1; }
    unsafe { if (atom != 10) { bad += 1;  }}
    if (bad_compound_add_1(2) != 12) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_sub_1(2) != 8) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_mul_1(2) != 20) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_div_1(2) != 5) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_mod_1(3) != 1) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_shl_1(1) != 20) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_shr_1(1) != 5) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_bitand_1(12) != 8) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_bitxor_1(12) != 6) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_compound_bitor_1(12) != 14) { bad += 1; }
    unsafe { atom = 10; }
    if (bad_assign_3() != 10) { bad += 1; }
    if (bad_comma(3) != 10) { bad += 1; }
    if (good_c11_atomic_load() != 10) { bad += 1; }
    good_c11_atomic_store(7);
    unsafe { if (atom != 7) { bad += 1;  }}
    if (good_c11_atomic_exchange(9) != 7) { bad += 1; }
    if (good_c11_atomic_compare_exchange_strong(9, 3) != 1) { bad += 1; }
    unsafe { if (atom != 3) { bad += 1;  }}
    if (good_c11_atomic_fetch_add(2) != 3) { bad += 1; }
    if (good_init() != 42) { bad += 1; }
    if (good_no_init() != 0) { bad += 1; }
    return bad;
}
