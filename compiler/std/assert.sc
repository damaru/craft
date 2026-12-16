// std/assert: run-time assertions that trap (spec/lib/assert.md).
//
// The trap subset: assert, assert_msg, debug_assert and debug_assert_msg.
// Each is a `comptime fn` macro that expands at the call site to an `if` and
// the prelude `trap`, so a failure reports the caller's location (Q153) and
// the condition is evaluated once.  debug_* are guarded by the build's
// target.DEBUG (DEBUG_ASSERTIONS): a release build compiles the check out at
// the C compiler, while the condition is still parsed and checked.
//
// Deferred until std/fmt exists (they need value formatting through
// `fail_eq`/`fail_ne` and `SliceWriter` over std/rw):
//   assert_eq, assert_ne, debug_assert_eq, debug_assert_ne
// They are absent from this file rather than stubbed; spec/lib/assert.md
// documents the split and compiler/docs/stdlib.md records it.
//
// `trap` and `unreachable` are prelude builtins and are not redeclared here
// (spec/lib/assert.md L-assert-1).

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
