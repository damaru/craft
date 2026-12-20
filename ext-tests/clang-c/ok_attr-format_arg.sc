// source: refs/rust/src/llvm-project/clang/test/Sema/attr-format_arg.c
// tags: sema
// review: ok
// c-note: upstream expects format warnings for the calls whose format string
// has more conversions than arguments, and for the empty format strings
// returned by h. SafeC has no format_arg attribute and no format checking of
// its own (printf comes from the C99 prelude via cinclude, which keeps the
// real glibc declaration), so f and h are plain identity functions on str
// and every printf call below is made well formed (the missing argument is
// supplied as 456). The empty-format calls are kept as written: passing an
// extra argument to an empty variadic format is well formed C. main is added
// for the run-mode area; the C test is -fsyntax-only and has no main.
use io = cinclude("stdio.h");

fn f(s: str) -> str {
    return s;
}

fn h(a: lifetime, msg1: str(a), msg2: str(a)) -> str(a) {
    return msg1;
}

fn g(s: str) -> void { unsafe {
    io.printf("%d", 123);
    io.printf("%d %d", 123, 456);

    io.printf(f("%d"), 123);
    io.printf(f("%d %d"), 123, 456);

    io.printf(h("", ""), 123);
    io.printf(h("%d", ""), 123);
    io.printf(h("", "%d"), 123);
    io.printf(h("%d", "%d"), 123);
} }

fn main() -> i32 {
    g("");
    return 0;
}
