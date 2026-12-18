// g_print_types.sc -- one print macro per kind of value (spec 3.5, Q48).
//
// Port of experiments/prototype/tests/m4/ok_print_types.sc, in the
// spec/examples/print-types.sc syntax (M2e e31): a string becomes a `CStr`
// with text.cstr of std/str and is handed to the foreign printer.
//
// The point of the file is a macro of ANOTHER unit: `text.cstr` writes the
// private field `s` of its own unit's `CStr` inside a quote (Q152), so that
// field access belongs to std/str, not to this unit (E204 before hygiene
// named the definition site).
//
// The case is check-only, and two things stand between it and a run
// (verified 2026-12-12, transcripts in the M2e report):
//
// * The stub cannot express the spec example's C-string API.  `CStr.as_ptr`
//   would need a `ptr const c_char` made from a `str`, and there is no such
//   conversion to write: `s as ptr const c_char` is E314 and a `str` in
//   result position is E300.  The compiler's only `str` -> C `char *` step is
//   an argument of a foreign declaration (sema/call.c, n24), which needs a
//   `str` argument, not a field of another unit's struct.  The Q161 `cstr`
//   that would emit a NUL-terminated static array is M3e.  So the stub keeps
//   the compile-time `str` in a private field and this test hands the whole
//   `CStr` value to its foreign printer.
// * Even with that API the case could not run.  `safec build` stops at
//   E600-slice: both macros expand to a block, and a block that arrives in
//   expression position is not spelled by emit_expr (the same block written
//   out in the source lowers fine), so no expansion of this shape reaches C
//   yet.  And the harness has no host for the printer: the spec example's
//   `unsafe fn print_i32(...);` is not an `extern "C"` declaration, so no
//   prototype is emitted and the C compiler reports an implicit declaration;
//   written as `extern "C"` the link fails on an undefined `print_str`, since
//   this tree's runtime (compiler/runtime/) does not provide one and the
//   spec's host (experiments/prototype/tests/m4/rt.c) is not part of the test
//   corpus.  Those are M3e emit and harness items.
//
// What the case does assert is the point of it: the cross-unit private-field
// access.  The HIR dump shows the expansion at the call site as
//   let (bind hello : CStr) : CStr = (structlit CStr s=(lit "hello")) : CStr
// so `text.cstr` builds its own unit's private field `s` from inside the
// quote, and the two spliced `$x` arguments arrive as hygiene-stamped locals
// (`v#h2`, `s#h3`) rather than as the caller's names (Q152).
//
// flags: -I tests/lib -I compiler/tests/lib
// q: Q48 Q58 Q161

use text = include(std/str.sc);

unsafe fn print_i32(x: i32) -> void;
unsafe fn print_str(s: text.CStr) -> void;

comptime fn print_num(x: token) -> token {
    return quote {
        {
            const v: i32 = $x;
            print_i32(v);
        }
    };
}

comptime fn print_text(x: token) -> token {
    return quote {
        {
            const s = $x;
            print_str(s);
        }
    };
}

fn main() -> void {
    const n: i32 = 42;
    const hello = text.cstr("hello");
    unsafe {
        print_num(n);
        print_text(hello);
    }
}
