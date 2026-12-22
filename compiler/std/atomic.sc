// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially atomic width dispatch,
// memory-ordering validation, and opaque sc_atomicN_t storage alignment),
// and runtime-tested once M8/M9 thread bindings land.
//
// Spec:         spec/lib/atomic.md, spec/bindings.md §2.4
// Bindings:     thread binding (`sc_atomic*`, `sc_atomic_fence`)
// Revisit for:  M8/M9 thread binding + TSan tests; M7 note on E513 interior mutability.
//
// REVISIT-M7-RULES:
//   - Ordering preconditions: load forbids Release/AcqRel; store forbids
//     Acquire/AcqRel; cas fail_ord forbids Release/AcqRel.
//   - Per spec/rules.md §C.5 (E513): Atomic is interior-mutable and excluded
//     from `by proof` / `requires` / `ensures`.
// ============================================================================

pub enum Ordering {
    Relaxed,
    Acquire,
    Release,
    AcqRel,
    SeqCst,
}

extern "C" {
    type sc_atomic8_t;
    type sc_atomic16_t;
    type sc_atomic32_t;
    type sc_atomic64_t;

    fn sc_atomic8_load(p: ptr const sc_atomic8_t, ord: c_int) -> u8;
    fn sc_atomic8_store(p: ptr sc_atomic8_t, v: u8, ord: c_int) -> void;
    fn sc_atomic8_swap(p: ptr sc_atomic8_t, v: u8, ord: c_int) -> u8;
    fn sc_atomic8_cas(p: ptr sc_atomic8_t, exp: ptr u8, des: u8, ok_ord: c_int, fail_ord: c_int) -> c_int;
    fn sc_atomic8_fetch_add(p: ptr sc_atomic8_t, d: u8, ord: c_int) -> u8;
    fn sc_atomic8_fetch_sub(p: ptr sc_atomic8_t, d: u8, ord: c_int) -> u8;
    fn sc_atomic8_fetch_and(p: ptr sc_atomic8_t, m: u8, ord: c_int) -> u8;
    fn sc_atomic8_fetch_or(p: ptr sc_atomic8_t, m: u8, ord: c_int) -> u8;
    fn sc_atomic8_fetch_xor(p: ptr sc_atomic8_t, m: u8, ord: c_int) -> u8;
    fn sc_atomic8_is_lock_free() -> c_int;

    fn sc_atomic16_load(p: ptr const sc_atomic16_t, ord: c_int) -> u16;
    fn sc_atomic16_store(p: ptr sc_atomic16_t, v: u16, ord: c_int) -> void;
    fn sc_atomic16_swap(p: ptr sc_atomic16_t, v: u16, ord: c_int) -> u16;
    fn sc_atomic16_cas(p: ptr sc_atomic16_t, exp: ptr u16, des: u16, ok_ord: c_int, fail_ord: c_int) -> c_int;
    fn sc_atomic16_fetch_add(p: ptr sc_atomic16_t, d: u16, ord: c_int) -> u16;
    fn sc_atomic16_fetch_sub(p: ptr sc_atomic16_t, d: u16, ord: c_int) -> u16;
    fn sc_atomic16_fetch_and(p: ptr sc_atomic16_t, m: u16, ord: c_int) -> u16;
    fn sc_atomic16_fetch_or(p: ptr sc_atomic16_t, m: u16, ord: c_int) -> u16;
    fn sc_atomic16_fetch_xor(p: ptr sc_atomic16_t, m: u16, ord: c_int) -> u16;
    fn sc_atomic16_is_lock_free() -> c_int;

    fn sc_atomic32_load(p: ptr const sc_atomic32_t, ord: c_int) -> u32;
    fn sc_atomic32_store(p: ptr sc_atomic32_t, v: u32, ord: c_int) -> void;
    fn sc_atomic32_swap(p: ptr sc_atomic32_t, v: u32, ord: c_int) -> u32;
    fn sc_atomic32_cas(p: ptr sc_atomic32_t, exp: ptr u32, des: u32, ok_ord: c_int, fail_ord: c_int) -> c_int;
    fn sc_atomic32_fetch_add(p: ptr sc_atomic32_t, d: u32, ord: c_int) -> u32;
    fn sc_atomic32_fetch_sub(p: ptr sc_atomic32_t, d: u32, ord: c_int) -> u32;
    fn sc_atomic32_fetch_and(p: ptr sc_atomic32_t, m: u32, ord: c_int) -> u32;
    fn sc_atomic32_fetch_or(p: ptr sc_atomic32_t, m: u32, ord: c_int) -> u32;
    fn sc_atomic32_fetch_xor(p: ptr sc_atomic32_t, m: u32, ord: c_int) -> u32;
    fn sc_atomic32_is_lock_free() -> c_int;

    fn sc_atomic64_load(p: ptr const sc_atomic64_t, ord: c_int) -> u64;
    fn sc_atomic64_store(p: ptr sc_atomic64_t, v: u64, ord: c_int) -> void;
    fn sc_atomic64_swap(p: ptr sc_atomic64_t, v: u64, ord: c_int) -> u64;
    fn sc_atomic64_cas(p: ptr sc_atomic64_t, exp: ptr u64, des: u64, ok_ord: c_int, fail_ord: c_int) -> c_int;
    fn sc_atomic64_fetch_add(p: ptr sc_atomic64_t, d: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_sub(p: ptr sc_atomic64_t, d: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_and(p: ptr sc_atomic64_t, m: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_or(p: ptr sc_atomic64_t, m: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_xor(p: ptr sc_atomic64_t, m: u64, ord: c_int) -> u64;
    fn sc_atomic64_is_lock_free() -> c_int;

    fn sc_atomic_fence(ord: c_int) -> void;
}

fn ord_code(o: Ordering) -> c_int {
    match o {
        Ordering.Relaxed => { return 0; }
        Ordering.Acquire => { return 1; }
        Ordering.Release => { return 2; }
        Ordering.AcqRel  => { return 3; }
        Ordering.SeqCst  => { return 4; }
    }
}

pub fn fence(ord: Ordering) -> void {
    unsafe {
        sc_atomic_fence(ord_code(ord));
    }
}

fn ord_load_code(o: Ordering) -> c_int {
    match o {
        Ordering.Release => { trap("Atomic.load: Release ordering is invalid for load"); }
        Ordering.AcqRel  => { trap("Atomic.load: AcqRel ordering is invalid for load"); }
        _ => { return ord_code(o); }
    }
}

fn ord_store_code(o: Ordering) -> c_int {
    match o {
        Ordering.Acquire => { trap("Atomic.store: Acquire ordering is invalid for store"); }
        Ordering.AcqRel  => { trap("Atomic.store: AcqRel ordering is invalid for store"); }
        _ => { return ord_code(o); }
    }
}

fn ord_cas_fail_code(ok: Ordering, fail: Ordering) -> c_int {
    match fail {
        Ordering.Release => { trap("Atomic.cas: Release ordering is invalid for failure"); }
        Ordering.AcqRel  => { trap("Atomic.cas: AcqRel ordering is invalid for failure"); }
        _ => { }
    }
    const oc: c_int = ord_code(ok);
    const fc: c_int = ord_code(fail);
    if fc > oc {
        trap("Atomic.cas: failure ordering cannot be stronger than success ordering");
    }
    return fc;
}

fn check_atomic_size(sz: usize) -> void {
    if sz != 1 && sz != 2 && sz != 4 && sz != 8 {
        trap("Atomic: unsupported type size (must be 1, 2, 4, or 8 bytes)");
    }
}

requirement AtomicBool(T: type) { }
satisfy AtomicBool(bool) { }

pragma(no_copy)
pub struct Atomic(T: type) where Copy(T) {
    val: u64,
}

pub fn Atomic(T: type).new(v: T) -> Atomic(T) {
    check_atomic_size(sizeof(T));
    var a: Atomic(T) = Atomic { val: 0 };
    unsafe {
        const p: ptr T = ((&a.val as ptr const u64) as ptr void) as ptr T;
        *p = v;
    }
    return a;
}

pub fn Atomic(T: type).is_lock_free() -> bool {
    unsafe {
        if sizeof(T) == 1 { return sc_atomic8_is_lock_free() != 0; }
        if sizeof(T) == 2 { return sc_atomic16_is_lock_free() != 0; }
        if sizeof(T) == 4 { return sc_atomic32_is_lock_free() != 0; }
        return sc_atomic64_is_lock_free() != 0;
    }
}

pub fn Atomic(T: type).load(self: ref(Atomic(T)), ord: Ordering) -> T {
    check_atomic_size(sizeof(T));
    const oc: c_int = ord_load_code(ord);
    if sizeof(T) == 1 {
        unsafe {
            const raw: u8 = sc_atomic8_load((&self.val as ptr const u64) as ptr const sc_atomic8_t, oc);
            const p: ptr const T = ((&raw as ptr const u8) as ptr const void) as ptr const T;
            return *p;
        }
    }
    if sizeof(T) == 2 {
        unsafe {
            const raw: u16 = sc_atomic16_load((&self.val as ptr const u64) as ptr const sc_atomic16_t, oc);
            const p: ptr const T = ((&raw as ptr const u16) as ptr const void) as ptr const T;
            return *p;
        }
    }
    if sizeof(T) == 4 {
        unsafe {
            const raw: u32 = sc_atomic32_load((&self.val as ptr const u64) as ptr const sc_atomic32_t, oc);
            const p: ptr const T = ((&raw as ptr const u32) as ptr const void) as ptr const T;
            return *p;
        }
    }
    unsafe {
        const raw: u64 = sc_atomic64_load((&self.val as ptr const u64) as ptr const sc_atomic64_t, oc);
        const p: ptr const T = ((&raw as ptr const u64) as ptr const void) as ptr const T;
        return *p;
    }
}

pub fn Atomic(T: type).store(self: ref(Atomic(T)), v: T, ord: Ordering) -> void {
    check_atomic_size(sizeof(T));
    const oc: c_int = ord_store_code(ord);
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const p: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *p = v;
            sc_atomic8_store(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, oc);
        }
        return;
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const p: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *p = v;
            sc_atomic16_store(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, oc);
        }
        return;
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const p: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *p = v;
            sc_atomic32_store(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, oc);
        }
        return;
    }
    var raw: u64 = 0;
    unsafe {
        const p: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *p = v;
        sc_atomic64_store(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, oc);
    }
}

pub fn Atomic(T: type).swap(self: ref(Atomic(T)), v: T, ord: Ordering) -> T {
    check_atomic_size(sizeof(T));
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const p: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *p = v;
            const prev: u8 = sc_atomic8_swap(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const p: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *p = v;
            const prev: u16 = sc_atomic16_swap(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u16) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const p: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *p = v;
            const prev: u32 = sc_atomic32_swap(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u32) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    var raw: u64 = 0;
    unsafe {
        const p: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *p = v;
        const prev: u64 = sc_atomic64_swap(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).cas(self: ref(Atomic(T)), expected: T, desired: T, ok_ord: Ordering, fail_ord: Ordering) -> Result(T, T) {
    check_atomic_size(sizeof(T));
    const _fc: c_int = ord_cas_fail_code(ok_ord, fail_ord);
    if sizeof(T) == 1 {
        var exp_raw: u8 = 0;
        var des_raw: u8 = 0;
        unsafe {
            const ep: ptr T = ((&exp_raw as ptr const u8) as ptr void) as ptr T;
            const dp: ptr T = ((&des_raw as ptr const u8) as ptr void) as ptr T;
            *ep = expected;
            *dp = desired;
            const ok: c_int = sc_atomic8_cas(((&self.val as ptr const u64) as ptr sc_atomic8_t), ^exp_raw as ptr u8, des_raw, ord_code(ok_ord), ord_code(fail_ord));
            const out_p: ptr const T = ((&exp_raw as ptr const u8) as ptr const void) as ptr const T;
            if ok != 0 { return Ok(*out_p); }
            return Err(*out_p);
        }
    }
    if sizeof(T) == 2 {
        var exp_raw: u16 = 0;
        var des_raw: u16 = 0;
        unsafe {
            const ep: ptr T = ((&exp_raw as ptr const u16) as ptr void) as ptr T;
            const dp: ptr T = ((&des_raw as ptr const u16) as ptr void) as ptr T;
            *ep = expected;
            *dp = desired;
            const ok: c_int = sc_atomic16_cas(((&self.val as ptr const u64) as ptr sc_atomic16_t), ^exp_raw as ptr u16, des_raw, ord_code(ok_ord), ord_code(fail_ord));
            const out_p: ptr const T = ((&exp_raw as ptr const u16) as ptr const void) as ptr const T;
            if ok != 0 { return Ok(*out_p); }
            return Err(*out_p);
        }
    }
    if sizeof(T) == 4 {
        var exp_raw: u32 = 0;
        var des_raw: u32 = 0;
        unsafe {
            const ep: ptr T = ((&exp_raw as ptr const u32) as ptr void) as ptr T;
            const dp: ptr T = ((&des_raw as ptr const u32) as ptr void) as ptr T;
            *ep = expected;
            *dp = desired;
            const ok: c_int = sc_atomic32_cas(((&self.val as ptr const u64) as ptr sc_atomic32_t), ^exp_raw as ptr u32, des_raw, ord_code(ok_ord), ord_code(fail_ord));
            const out_p: ptr const T = ((&exp_raw as ptr const u32) as ptr const void) as ptr const T;
            if ok != 0 { return Ok(*out_p); }
            return Err(*out_p);
        }
    }
    var exp_raw: u64 = 0;
    var des_raw: u64 = 0;
    unsafe {
        const ep: ptr T = ((&exp_raw as ptr const u64) as ptr void) as ptr T;
        const dp: ptr T = ((&des_raw as ptr const u64) as ptr void) as ptr T;
        *ep = expected;
        *dp = desired;
        const ok: c_int = sc_atomic64_cas(((&self.val as ptr const u64) as ptr sc_atomic64_t), ^exp_raw as ptr u64, des_raw, ord_code(ok_ord), ord_code(fail_ord));
        const out_p: ptr const T = ((&exp_raw as ptr const u64) as ptr const void) as ptr const T;
        if ok != 0 { return Ok(*out_p); }
        return Err(*out_p);
    }
}

pub fn Atomic(T: type).fetch_add(self: ref(Atomic(T)), delta: T, ord: Ordering) -> T where Integer(T) {
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *dp = delta;
            const prev: u8 = sc_atomic8_fetch_add(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *dp = delta;
            const prev: u16 = sc_atomic16_fetch_add(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u16) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *dp = delta;
            const prev: u32 = sc_atomic32_fetch_add(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u32) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = delta;
        const prev: u64 = sc_atomic64_fetch_add(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_sub(self: ref(Atomic(T)), delta: T, ord: Ordering) -> T where Integer(T) {
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *dp = delta;
            const prev: u8 = sc_atomic8_fetch_sub(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *dp = delta;
            const prev: u16 = sc_atomic16_fetch_sub(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u16) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *dp = delta;
            const prev: u32 = sc_atomic32_fetch_sub(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u32) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = delta;
        const prev: u64 = sc_atomic64_fetch_sub(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_and(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T where Integer(T) {
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *dp = mask;
            const prev: u8 = sc_atomic8_fetch_and(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *dp = mask;
            const prev: u16 = sc_atomic16_fetch_and(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u16) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *dp = mask;
            const prev: u32 = sc_atomic32_fetch_and(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u32) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = mask;
        const prev: u64 = sc_atomic64_fetch_and(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_or(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T where Integer(T) {
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *dp = mask;
            const prev: u8 = sc_atomic8_fetch_or(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *dp = mask;
            const prev: u16 = sc_atomic16_fetch_or(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u16) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *dp = mask;
            const prev: u32 = sc_atomic32_fetch_or(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u32) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = mask;
        const prev: u64 = sc_atomic64_fetch_or(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_xor(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T where Integer(T) {
    if sizeof(T) == 1 {
        var raw: u8 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u8) as ptr void) as ptr T;
            *dp = mask;
            const prev: u8 = sc_atomic8_fetch_xor(((&self.val as ptr const u64) as ptr sc_atomic8_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 2 {
        var raw: u16 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u16) as ptr void) as ptr T;
            *dp = mask;
            const prev: u16 = sc_atomic16_fetch_xor(((&self.val as ptr const u64) as ptr sc_atomic16_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u16) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    if sizeof(T) == 4 {
        var raw: u32 = 0;
        unsafe {
            const dp: ptr T = ((&raw as ptr const u32) as ptr void) as ptr T;
            *dp = mask;
            const prev: u32 = sc_atomic32_fetch_xor(((&self.val as ptr const u64) as ptr sc_atomic32_t), raw, ord_code(ord));
            const rp: ptr const T = ((&prev as ptr const u32) as ptr const void) as ptr const T;
            return *rp;
        }
    }
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = mask;
        const prev: u64 = sc_atomic64_fetch_xor(((&self.val as ptr const u64) as ptr sc_atomic64_t), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

fn atomic_fetch_extreme(T: type, self: ref(Atomic(T)), val: T, ord: Ordering, want_min: bool) -> T where Integer(T), PartialOrd(T) {
    if sizeof(T) == 1 {
        unsafe {
            const cell: ptr sc_atomic8_t = (&self.val as ptr const u64) as ptr sc_atomic8_t;
            var raw: u8 = sc_atomic8_load(cell, 0);
            var again: bool = true;
            while again {
                const curp: ptr const T = ((&raw as ptr const u8) as ptr const void) as ptr const T;
                const cur: T = *curp;
                if (want_min && val >= cur) || (!want_min && val <= cur) { sc_atomic_fence(ord_code(ord)); return cur; }
                var des: u8 = 0;
                const desp: ptr T = ((&des as ptr const u8) as ptr void) as ptr T;
                *desp = val;
                var exp: u8 = raw;
                if sc_atomic8_cas(cell, ^exp as ptr u8, des, ord_code(ord), 0) != 0 { return cur; }
                raw = exp;
                again = true;
            }
            const finalp: ptr const T = ((&raw as ptr const u8) as ptr const void) as ptr const T;
            return *finalp;
        }
    } else if sizeof(T) == 2 {
        unsafe {
            const cell: ptr sc_atomic16_t = (&self.val as ptr const u64) as ptr sc_atomic16_t;
            var raw: u16 = sc_atomic16_load(cell, 0);
            var again: bool = true;
            while again {
                const curp: ptr const T = ((&raw as ptr const u16) as ptr const void) as ptr const T;
                const cur: T = *curp;
                if (want_min && val >= cur) || (!want_min && val <= cur) { sc_atomic_fence(ord_code(ord)); return cur; }
                var des: u16 = 0;
                const desp: ptr T = ((&des as ptr const u16) as ptr void) as ptr T;
                *desp = val;
                var exp: u16 = raw;
                if sc_atomic16_cas(cell, ^exp as ptr u16, des, ord_code(ord), 0) != 0 { return cur; }
                raw = exp;
                again = true;
            }
            const finalp: ptr const T = ((&raw as ptr const u16) as ptr const void) as ptr const T;
            return *finalp;
        }
    } else if sizeof(T) == 4 {
        unsafe {
            const cell: ptr sc_atomic32_t = (&self.val as ptr const u64) as ptr sc_atomic32_t;
            var raw: u32 = sc_atomic32_load(cell, 0);
            var again: bool = true;
            while again {
                const curp: ptr const T = ((&raw as ptr const u32) as ptr const void) as ptr const T;
                const cur: T = *curp;
                if (want_min && val >= cur) || (!want_min && val <= cur) { sc_atomic_fence(ord_code(ord)); return cur; }
                var des: u32 = 0;
                const desp: ptr T = ((&des as ptr const u32) as ptr void) as ptr T;
                *desp = val;
                var exp: u32 = raw;
                if sc_atomic32_cas(cell, ^exp as ptr u32, des, ord_code(ord), 0) != 0 { return cur; }
                raw = exp;
                again = true;
            }
            const finalp: ptr const T = ((&raw as ptr const u32) as ptr const void) as ptr const T;
            return *finalp;
        }
    } else {
        unsafe {
            const cell: ptr sc_atomic64_t = (&self.val as ptr const u64) as ptr sc_atomic64_t;
            var raw: u64 = sc_atomic64_load(cell, 0);
            var again: bool = true;
            while again {
                const curp: ptr const T = ((&raw as ptr const u64) as ptr const void) as ptr const T;
                const cur: T = *curp;
                if (want_min && val >= cur) || (!want_min && val <= cur) { sc_atomic_fence(ord_code(ord)); return cur; }
                var des: u64 = 0;
                const desp: ptr T = ((&des as ptr const u64) as ptr void) as ptr T;
                *desp = val;
                var exp: u64 = raw;
                if sc_atomic64_cas(cell, ^exp as ptr u64, des, ord_code(ord), 0) != 0 { return cur; }
                raw = exp;
                again = true;
            }
            const finalp: ptr const T = ((&raw as ptr const u64) as ptr const void) as ptr const T;
            return *finalp;
        }
    }
}

pub fn Atomic(T: type).fetch_min(self: ref(Atomic(T)), val: T, ord: Ordering) -> T where Integer(T), PartialOrd(T) {
    return atomic_fetch_extreme(T, self, val, ord, true);
}

pub fn Atomic(T: type).fetch_max(self: ref(Atomic(T)), val: T, ord: Ordering) -> T where Integer(T), PartialOrd(T) {
    return atomic_fetch_extreme(T, self, val, ord, false);
}

pub fn Atomic(T: type).fetch_not(self: ref(Atomic(T)), ord: Ordering) -> T where AtomicBool(T) {
    var raw: u8 = 1;
    unsafe {
        const prev: u8 = sc_atomic8_fetch_xor((&self.val as ptr const u64) as ptr sc_atomic8_t, raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u8) as ptr const void) as ptr const T;
        return *rp;
    }
}

unsafe satisfy(T: type) Send(Atomic(T)) where Copy(T) {}
unsafe satisfy(T: type) Sync(Atomic(T)) where Copy(T) {}
