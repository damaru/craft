// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested
// for the new assert_eq/assert_ne macros). MUST be reviewed and runtime-tested
// once M6 lowering for generics + fmt lands.
//
// Spec:         spec/lib/assert.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 note on runtime assert vs static requires.
//
// REVISIT-M7-RULES:
//   - None (runtime assertions trap; static contracts use `requires`/`theorem`).
// ============================================================================

use target = include(std/target.sc);
use fmtm = include(std/fmt.sc);
use rw = include(std/rw.sc);

// true in a debug build, false under --release (target.md §3, L-assert-3).
pub const DEBUG_ASSERTIONS: bool = target.DEBUG;

pub comptime fn assert(cond: expr) -> stmt {
    return quote {
        if !($cond) {
            trap("assertion failed");
        }
    };
}

pub comptime fn assert_msg(cond: expr, msg: expr) -> stmt {
    return quote {
        if !($cond) {
            trap($msg);
        }
    };
}

pub comptime fn debug_assert(cond: expr) -> stmt {
    return quote {
        if DEBUG_ASSERTIONS {
            if !($cond) {
                trap("assertion failed");
            }
        }
    };
}

pub comptime fn debug_assert_msg(cond: expr, msg: expr) -> stmt {
    return quote {
        if DEBUG_ASSERTIONS {
            if !($cond) {
                trap($msg);
            }
        }
    };
}

pub fn fail_eq(T: type, lhs: &T, rhs: &T) diverges where fmtm.Format(T) {
    var buf: [256]u8;
    var sw = rw.SliceWriter.new(^buf[0..256]);
    var fm = fmtm.Formatter.new(^sw);
    const _ = fm.write_str("assertion failed: left == right (left=");
    const _ = fm.put(lhs);
    const _ = fm.write_str(", right=");
    const _ = fm.put(rhs);
    const _ = fm.write_str(")");
    trap(str.from_bytes(sw.written()));
    unreachable();
}

pub fn fail_ne(T: type, lhs: &T, rhs: &T) diverges where fmtm.Format(T) {
    var buf: [256]u8;
    var sw = rw.SliceWriter.new(^buf[0..256]);
    var fm = fmtm.Formatter.new(^sw);
    const _ = fm.write_str("assertion failed: left != right (both=");
    const _ = fm.put(lhs);
    const _ = fm.write_str(")");
    trap(str.from_bytes(sw.written()));
    unreachable();
}

pub comptime fn assert_eq(lhs: expr, rhs: expr) -> stmt {
    return quote {
        {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if !(__lhs == __rhs) {
                fail_eq(&__lhs, &__rhs);
            }
        }
    };
}

pub comptime fn assert_ne(lhs: expr, rhs: expr) -> stmt {
    return quote {
        {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if __lhs == __rhs {
                fail_ne(&__lhs, &__rhs);
            }
        }
    };
}

pub comptime fn debug_assert_eq(lhs: expr, rhs: expr) -> stmt {
    return quote {
        if DEBUG_ASSERTIONS {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if !(__lhs == __rhs) {
                fail_eq(&__lhs, &__rhs);
            }
        }
    };
}

pub comptime fn debug_assert_ne(lhs: expr, rhs: expr) -> stmt {
    return quote {
        if DEBUG_ASSERTIONS {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if __lhs == __rhs {
                fail_ne(&__lhs, &__rhs);
            }
        }
    };
}
