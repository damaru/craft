// source: refs/rust/src/llvm-project/clang/test/Sema/init-struct-qualified.c
// tags: sema
// review: fixed read of var global NSZeroPoint moved into statement-form unsafe (ISS-181/173); added the missing main so the file links
// c-note: expected-no-diagnostics upstream. The C test initialises a const
// struct from a const global and a function call. `extern const NSPoint
// NSZeroPoint` has no definition in the C file; SafeC has no bodiless
// declarations outside compiler-provided units, so it is a zero-valued item
// var. A const aggregate initialiser is E601 today, so the global is a var. CGFloat is float (f32).
struct NSPoint { x: f32, y: f32 }
struct NSSize { width: f32, height: f32 }
struct NSRect { origin: NSPoint, size: NSSize }

type CGFloat = f32;

var NSZeroPoint: NSPoint = NSPoint { x: 0.0, y: 0.0 };

fn canvasSize() -> NSSize {
    return NSSize { width: 0.0, height: 0.0 };
}

fn func() -> void {
    var canvasRect: NSRect = NSRect { origin: NSPoint { x: 0.0, y: 0.0 }, size: NSSize { width: 0.0, height: 0.0 } };
    unsafe { canvasRect = NSRect { origin: NSZeroPoint, size: canvasSize() }; }
}

fn main() -> i32 {
    func();
    return 0;
}
