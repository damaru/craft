// source: refs/rust/src/llvm-project/clang/test/Sema/memset-invalid-1.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify with one expected-warning:
// memset(query, 0, sizeof(query)) where query is `incomplete` (a pointer to
// incomplete struct __incomplete) operates on the pointee type while the
// size is based on the pointer type. SafeC has no incomplete types and ptr
// params/derefs do not lower (use integers), so __incomplete becomes a struct
// with a dummy i32 field (empty/incomplete structs fail), `incomplete`
// becomes an i32 descriptor, sizeof(query) becomes the descriptor value
// (sizeof has no lowering, E600-slice), and memset becomes a stub taking
// (i32, i32, i32) -> i32 returning its size arg. main is added (upstream
// has none) and calls it with equal shapes.
struct incomplete_s { dummy: i32 }

fn memset_stub(dst: i32, val: i32, n: i32) -> i32 { return n; }

fn mt_query_for_domain(domain: i32) -> i32 {
    var query: i32 = 0;
    var obj: incomplete_s = incomplete_s { dummy: 0 };
    var r: i32 = memset_stub(query, 0, query);
    return r + obj.dummy + domain;
}

fn main() -> i32 {
    if (mt_query_for_domain(0) != 0) { return 1; }
    return 0;
}
