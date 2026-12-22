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
use meta = include(std/meta.sc);
use fmt = include(std/fmt.sc);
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

pub fn loc_make(f: str(static), line_v: u32, col_v: u32) -> meta.Location {
    return meta.Location { file: f, line: line_v, col: col_v };
}

pub fn fail_eq(T: type, a: ref(T), b: ref(T), text_msg: str(static), at: meta.Location) diverges where fmt.Format(T) {
    var buf: [256]u8;
    var w = rw.SliceWriter.new(^buf[0..256]);
    {
        var fm = fmt.Formatter.new(^w);
        const _ = fm.write_str(at.file);
        const _ = fm.write_str(":");
        const _ = fm.put(&at.line);
        const _ = fm.write_str(":");
        const _ = fm.put(&at.col);
        const _ = fm.write_str("\nassertion failed: ");
        const _ = fm.write_str(text_msg);
        const _ = fm.write_str("\n left: ");
        const _ = fm.put(a);
        const _ = fm.write_str("\n right: ");
        const _ = fm.put(b);
    }
    trap(str.from_bytes(w.written()));
}

pub fn fail_ne(T: type, a: ref(T), b: ref(T), text_msg: str(static), at: meta.Location) diverges where fmt.Format(T) {
    fail_eq(T, a, b, text_msg, at);
}


pub comptime fn assert_eq(lhs: expr, rhs: expr) -> stmt {
    const __text: str(static) = meta.concat(meta.text_of(lhs), " == ", meta.text_of(rhs));
    const __file_v: str(static) = file();
    const __line_v: u32 = line();
    const __col_v: u32 = meta.column();
    return quote {
        {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if !(__lhs == __rhs) {
                fail_eq(&__lhs, &__rhs, $__text,
                        loc_make($__file_v, $__line_v, $__col_v));
            }
        }
    };
}

pub comptime fn assert_ne(lhs: expr, rhs: expr) -> stmt {
    const __text: str(static) = meta.concat(meta.text_of(lhs), " != ", meta.text_of(rhs));
    const __file_v: str(static) = file();
    const __line_v: u32 = line();
    const __col_v: u32 = meta.column();
    return quote {
        {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if __lhs == __rhs {
                fail_ne(&__lhs, &__rhs, $__text,
                        loc_make($__file_v, $__line_v, $__col_v));
            }
        }
    };
}

pub comptime fn debug_assert_eq(lhs: expr, rhs: expr) -> stmt {
    const __text: str(static) = meta.concat(meta.text_of(lhs), " == ", meta.text_of(rhs));
    const __file_v: str(static) = file();
    const __line_v: u32 = line();
    const __col_v: u32 = meta.column();
    return quote {
        if DEBUG_ASSERTIONS {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if !(__lhs == __rhs) {
                fail_eq(&__lhs, &__rhs, $__text,
                        loc_make($__file_v, $__line_v, $__col_v));
            }
        }
    };
}

pub comptime fn debug_assert_ne(lhs: expr, rhs: expr) -> stmt {
    const __text: str(static) = meta.concat(meta.text_of(lhs), " != ", meta.text_of(rhs));
    const __file_v: str(static) = file();
    const __line_v: u32 = line();
    const __col_v: u32 = meta.column();
    return quote {
        if DEBUG_ASSERTIONS {
            const __lhs = $lhs;
            const __rhs = $rhs;
            if __lhs == __rhs {
                fail_ne(&__lhs, &__rhs, $__text,
                        loc_make($__file_v, $__line_v, $__col_v));
            }
        }
    };
}
