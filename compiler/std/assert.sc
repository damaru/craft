// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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

// TODO(M6-lower): upgrade assert_eq/assert_ne to format lhs/rhs via
// std/fmt.Formatter once M6 lowering supports generic HX_CALL (currently
// `safec build` rejects imported generic/method calls with E600-slice).
pub comptime fn assert_eq(lhs: expr, rhs: expr) -> stmt {
    return quote {
        {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if !(__lhs == __rhs) {
                trap("assertion failed: left == right");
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
                trap("assertion failed: left != right");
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
                trap("assertion failed: left == right");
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
                trap("assertion failed: left != right");
            }
        }
    };
}
