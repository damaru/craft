// source: refs/rust/src/llvm-project/clang/test/Sema/format-attr-missing-gnu.c
// tags: sema gnu
// review: ok
// c-note: upstream is -Wmissing-format-attribute -verify (C and C++ runs,
// plus FileCheck runs asserting the GNU-spelling fix-it). The only
// warnings are on f1 (add format(printf,1,0)) and on blocks b1/b2/b3/b5
// inside f2; b4 already carries the attribute and is clean. SafeC has
// no format attributes, no blocks and no va_list, and pointer parameters
// do not lower (integers used), so: printf/vprintf become i32 stubs;
// size_t/ssize_t typedefs are dropped (no C type named in the body);
// va_list becomes i32; f1 keeps its signature and its vprintf call;
// each block in f2 becomes a named fn (fb1..fb5) with the same
// parameters the block casts spell, and f2 calls them; b4's attribute
// is dropped leaving a plain printf(fmt, x, y) body; b5 keeps both
// vprintf calls (fmt clean, not_fmt warned on upstream). The GNU fix-it
// spelling has no SafeC equivalent. main is added (upstream is
// -fsyntax-only) calling f1/f2 with zero descriptors.
fn printf(fmt: i32, x: i32, y: i32) -> i32 { return fmt + x + y; }
fn vprintf(fmt: i32, args: i32) -> i32 { return fmt + args; }

fn f1(out: i32, args: i32) -> i32 { return vprintf(out, args); }

fn fb1(fmt: i32, args: i32) -> i32 { return vprintf(fmt, args); }

fn fb2(fmt: i32, args: i32) -> i32 { return vprintf(fmt, args); }

fn fb3(fmt: i32, x: i32, y: i32) -> i32 { return printf(fmt, x, y); }

fn fb4(fmt: i32, x: i32, y: i32) -> i32 { return printf(fmt, x, y); }

fn fb5(not_fmt: i32, fmt: i32, args: i32) -> i32 {
    var r: i32 = 0;
    r += vprintf(fmt, args);
    r += vprintf(not_fmt, args);
    return r;
}

fn f2() -> i32 {
    var bad: i32 = 0;
    bad += fb1(0, 0);
    bad += fb2(0, 0);
    bad += fb3(0, 1, 2);
    bad += fb4(0, 1, 2);
    bad += fb5(0, 0, 0);
    if (bad != 6) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    if (f1(0, 0) != 0) { return 1; }
    if (f2() != 6) { return 1; }
    return 0;
}
