// source: refs/rust/src/llvm-project/clang/test/Sema/pid_t.c
// tags: sema
// review: ok
// c-note: upstream (-fsyntax-only, expected-no-diagnostics) selects the
// pid_t typedef by target: signed long on Haiku, signed int otherwise
// (Linux i686 run here), then declares `pid_t vfork(void);`. SafeC keeps
// the non-Haiku branch: type pid_t = i32. vfork is kept as an uncalled
// `extern "C"` declaration (the supported foreign-declaration form)
// returning pid_t, exactly as upstream; it is never called, so no
// foreign definition is needed at run time. The Haiku `signed long`
// branch is dropped (the #ifdef is resolved by hand to the Linux case).
// fn main() -> i32 { return 0; } is added because the C test has none.
type pid_t = i32;

extern "C" {
    fn vfork() -> pid_t;
}

fn main() -> i32 {
    return 0;
}
