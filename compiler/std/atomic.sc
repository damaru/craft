// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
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
    fn sc_atomic64_load(p: ptr const void, ord: c_int) -> u64;
    fn sc_atomic64_store(p: ptr void, v: u64, ord: c_int) -> void;
    fn sc_atomic64_swap(p: ptr void, v: u64, ord: c_int) -> u64;
    fn sc_atomic64_cas(p: ptr void, exp: ptr u64, des: u64, ok_ord: c_int, fail_ord: c_int) -> bool;
    fn sc_atomic64_fetch_add(p: ptr void, d: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_sub(p: ptr void, d: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_and(p: ptr void, m: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_or(p: ptr void, m: u64, ord: c_int) -> u64;
    fn sc_atomic64_fetch_xor(p: ptr void, m: u64, ord: c_int) -> u64;
    fn sc_atomic_fence(ord: c_int) -> void;
    fn sc_atomic_is_lock_free(width: usize) -> bool;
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

// Placeholder opaque storage sized for sc_atomic64_t (aligned u64 + padding)
pub struct Atomic(T: type) where Copy(T) {
    val: u64,
    pad: [1]u64,
}

pub fn Atomic(T: type).new(v: T) -> Atomic(T) {
    var a: Atomic(T) = Atomic { val: 0, pad: [0] };
    unsafe {
        const p: ptr T = ((&a.val as ptr const u64) as ptr void) as ptr T;
        *p = v;
    }
    return a;
}

pub fn Atomic(T: type).is_lock_free() -> bool {
    unsafe {
        return sc_atomic_is_lock_free(sizeof(T));
    }
}

pub fn Atomic(T: type).load(self: ref(Atomic(T)), ord: Ordering) -> T {
    unsafe {
        const raw: u64 = sc_atomic64_load((&self.val as ptr const u64) as ptr const void, ord_code(ord));
        const p: ptr const T = ((&raw as ptr const u64) as ptr const void) as ptr const T;
        return *p;
    }
}

pub fn Atomic(T: type).store(self: ref(Atomic(T)), v: T, ord: Ordering) -> void {
    var raw: u64 = 0;
    unsafe {
        const p: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *p = v;
        sc_atomic64_store(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
    }
}

pub fn Atomic(T: type).swap(self: ref(Atomic(T)), v: T, ord: Ordering) -> T {
    var raw: u64 = 0;
    unsafe {
        const p: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *p = v;
        const prev: u64 = sc_atomic64_swap(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).cas(self: ref(Atomic(T)), expected: T, desired: T, ok_ord: Ordering, fail_ord: Ordering) -> Result(T, T) {
    var exp_raw: u64 = 0;
    var des_raw: u64 = 0;
    unsafe {
        const ep: ptr T = ((&exp_raw as ptr const u64) as ptr void) as ptr T;
        const dp: ptr T = ((&des_raw as ptr const u64) as ptr void) as ptr T;
        *ep = expected;
        *dp = desired;
        const ok: bool = sc_atomic64_cas(((&self.val as ptr const u64) as ptr void), (^exp_raw) as ptr u64, des_raw, ord_code(ok_ord), ord_code(fail_ord));
        const out_p: ptr const T = ((&exp_raw as ptr const u64) as ptr const void) as ptr const T;
        if ok { return Ok(*out_p); }
        return Err(*out_p);
    }
}

pub fn Atomic(T: type).fetch_add(self: ref(Atomic(T)), delta: T, ord: Ordering) -> T where Integer(T) {
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = delta;
        const prev: u64 = sc_atomic64_fetch_add(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_sub(self: ref(Atomic(T)), delta: T, ord: Ordering) -> T where Integer(T) {
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = delta;
        const prev: u64 = sc_atomic64_fetch_sub(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_and(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T where Integer(T) {
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = mask;
        const prev: u64 = sc_atomic64_fetch_and(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_or(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T where Integer(T) {
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = mask;
        const prev: u64 = sc_atomic64_fetch_or(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

pub fn Atomic(T: type).fetch_xor(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T where Integer(T) {
    var raw: u64 = 0;
    unsafe {
        const dp: ptr T = ((&raw as ptr const u64) as ptr void) as ptr T;
        *dp = mask;
        const prev: u64 = sc_atomic64_fetch_xor(((&self.val as ptr const u64) as ptr void), raw, ord_code(ord));
        const rp: ptr const T = ((&prev as ptr const u64) as ptr const void) as ptr const T;
        return *rp;
    }
}

unsafe satisfy(T: type) Send(Atomic(T)) where Copy(T) {}
unsafe satisfy(T: type) Sync(Atomic(T)) where Copy(T) {}
