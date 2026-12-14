// source: refs/rust/src/llvm-project/clang/test/Sema/ms-keyword-system-header.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream -verify with -D MS -isystem: the system header declares
// a transparent union WS { union w *__uptr; int *__iptr; } and fn under MS
// errors with expected identifier at ws.__uptr = 0 because __uptr is an MS
// keyword in that mode (clean without MS). SafeC has no transparent union,
// no MS keyword __uptr, and ptr locals/fields do not lower, so the union
// becomes a plain named struct WS holding the field as an i32 handle
// (renamed uptr), the inner union w and __iptr become i32 fields, and the
// error line becomes the well-formed assignment ws.uptr = 0 keeping the
// shape. main added for run mode (the C test has none), returns 0.
struct WS {
    uptr: i32,
    iptr: i32
}

fn fn_main() -> i32 {
    var ws: WS = WS { uptr: 0, iptr: 0 };
    ws.uptr = 0;
    return 0;
}

fn main() -> i32 {
    return fn_main();
}
