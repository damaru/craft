// source: refs/rust/src/llvm-project/clang/test/Sema/bpf-attr-preserve-static-offset-warns-nonbpf.c
// tags: sema
// review: ok
// c-note: upstream is -verify with two expected-warning{{unknown attribute}}
// for preserve_static_offset on a non-BPF target. SafeC has no attributes,
// so the __pso macro is dropped and only the struct/union types remain;
// an ok_ test must check clean. main added (C has none).
struct foo { a: i32 }
union quux { a: i32 }
fn main() -> i32 { unsafe {
    var f: foo = foo { a: 1 };
    var q: quux = quux { a: 2 };
    var s: i32 = f.a + q.a;
    if (s != 3) { return 1; }
    return 0;
} }
