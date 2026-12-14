// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-cpu-supports.c
// tags: sema
// review: fixed the local `str` renamed `sp` (E201: str is a prelude type)
// c-note: upstream is -fsyntax-only -verify on x86_64/aarch64/riscv/
// powerpc triples: __builtin_cpu_supports/__builtin_cpu_is are checked
// for invalid feature strings, non-literal arguments and invalid cpu
// names, with #ifdef __x86_64__/__aarch64__/__riscv/__powerpc__ branches
// (all expected-error/warning calls) plus the valid x86-64..v4 feature
// strings. An ok_ test must check clean, so each builtin becomes a stub
// fn taking an i32 descriptor for its string argument (str has no ==
// and item-level str globals fail lowering; extern const char *str and
// extern void a(const char*) become i32 stubs) and returning 0 ("not
// supported / not this cpu"), so every `if (builtin(...)) a(...)` body
// is skipped and main reaches return 0. Only the valid x86-64 family
// calls are kept as (void) calls; the invalid-string / non-literal /
// garbage-name calls are replaced by well-formed calls with the same
// descriptor argument (0 for a literal string, the flattened string
// descriptor (a local named sp, since `str` is a prelude type) where the C code
// passes the variable str) so the call count
// and argument shape are preserved. The per-target #ifdef branches
// collapse to one unconditional sequence (the branch taken on any one
// triple), and __builtin_cpu_init (aarch64-only expected error) becomes
// a void stub call. Upstream already has main returning 0; it is kept
// and restructured over the stubs.
fn a(s: i32) -> void {
    if (s == 9999) { }
}

fn builtin_cpu_supports(s: i32) -> i32 { return 0; }

fn builtin_cpu_is(s: i32) -> i32 { return 0; }

fn builtin_cpu_init() -> void { }

fn main() -> i32 {
    var sp: i32 = 0;
    if (builtin_cpu_supports(0) != 0) {
        a(0);
    }
    if (builtin_cpu_supports(sp) != 0) {
        a(sp);
    }
    if (builtin_cpu_is(0) != 0) {
        a(0);
    }
    builtin_cpu_is(0);
    builtin_cpu_is(0);
    builtin_cpu_is(0);
    builtin_cpu_is(0);
    builtin_cpu_supports(0);
    builtin_cpu_supports(0);
    builtin_cpu_supports(0);
    builtin_cpu_supports(0);
    builtin_cpu_supports(0);
    if (builtin_cpu_supports(0) != 0) {
        a(0);
    }
    if (builtin_cpu_is(0) != 0) {
        a(0);
    }
    builtin_cpu_init();
    if (builtin_cpu_supports(0) != 0) {
        a(0);
    }
    if (builtin_cpu_is(0) != 0) {
        a(0);
    }
    if (builtin_cpu_is(0) != 0) {
        a(0);
    }
    if (builtin_cpu_supports(0) != 0) {
        a(0);
    }
    return 0;
}
