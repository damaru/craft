// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially `unsafe` blocks and slice
// bounds), and runtime-tested once M6/M8/M9/M10 lowering & bindings land.
//
// Spec:         spec/lib/mem.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - copy: requires(dst.len >= src.len); ensures elementwise equality;
//     loop decreases(src.len - i).
//   - copy_within: requires(src_lo <= src_hi && src_hi <= s.len &&
//     dst_lo + (src_hi - src_lo) <= s.len); overlap-safe direction invariant.
//   - fill: ensures forall i < dst.len: dst[i] == v; loop decreases(dst.len - i).
//   - zero: ensures all elements zeroed; loop decreases(dst.len - i).
// ============================================================================

use error = include(std/error.sc);

pub struct AllocErr {
    pub size: usize,
}

pub fn AllocErr.message(a: lifetime, self: ref(a, AllocErr)) -> str(a) {
    return "allocation failed";
}

satisfy error.Error(AllocErr) {
    const message = AllocErr.message;
}

// TODO(M7-RULES): Revisit in M7 to attach contract & termination:
//   requires(dst.len >= src.len)
//   ensures((_) => forall(i: usize, (holds(i < src.len)) -> eq(T, dst[i], src[i]))) by test(sample(64))
//   loop decreases(n - i)
pub fn copy(T: type, dst: ^[]T, src: []T) -> void where Copy(T) {
    const n: usize = src.len;
    if dst.len != n {
        trap("mem.copy: destination and source slice lengths differ");
    }
    var i: usize = 0;
    while i < n {
        dst[i] = src[i];
        i = i + 1;
    }
}

// TODO(M7-RULES): Revisit in M7 to attach contract & termination:
//   requires(src_lo <= src_hi && src_hi <= s.len && dst_lo + (src_hi - src_lo) <= s.len)
//   loop decreases(count - i) / decreases(i)
pub fn copy_within(T: type, s: ^[]T, src_lo: usize, src_hi: usize, dst_lo: usize) -> void where Copy(T) {
    if src_lo > src_hi || src_hi > s.len {
        trap("mem.copy_within: invalid source range");
    }
    const count: usize = src_hi - src_lo;
    if dst_lo > s.len || s.len - dst_lo < count {
        trap("mem.copy_within: destination out of bounds");
    }
    if count == 0 || dst_lo == src_lo {
        return;
    }
    if dst_lo < src_lo {
        var i: usize = 0;
        while i < count {
            s[dst_lo + i] = s[src_lo + i];
            i = i + 1;
        }
    } else {
        var i: usize = count;
        while i > 0 {
            i = i - 1;
            s[dst_lo + i] = s[src_lo + i];
        }
    }
}

// TODO(M7-RULES): Revisit in M7 to attach contract & termination:
//   ensures((_) => forall(i: usize, (holds(i < dst.len)) -> eq(T, dst[i], v))) by test(sample(64))
//   loop decreases(n - i)
pub fn fill(T: type, dst: ^[]T, v: T) -> void where Copy(T) {
    const n: usize = dst.len;
    var i: usize = 0;
    while i < n {
        dst[i] = v;
        i = i + 1;
    }
}

// TODO(M7-RULES): Revisit in M7 to attach contract & termination:
//   ensures every element is zero-initialized; loop decreases(n - i)
pub fn zero(T: type, dst: ^[]T) -> void where Copy(T), Zeroable(T) {
    var z: T;
    const n: usize = dst.len;
    var i: usize = 0;
    while i < n {
        dst[i] = z;
        i = i + 1;
    }
}
