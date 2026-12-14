// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3254.c
// tags: conformance c2y
// review: ok
// c-note: upstream is FileCheck/LLVM-IR only: byte buffers
// DECL_BUFFER(Ty,Name)=alignas(Ty) unsigned char Name[sizeof(Ty)] cast to
// struct S*/T* and fields x/c/f accessed through the cast (foo/bar/baz/
// quux/quibble/quorble). SafeC has no reinterpret cast between byte array
// and struct, no ptr deref lowering (local/global ptr, most derefs and
// null to a ptr param do not lower; use integers), `sizeof` does not
// lower (E600-slice), and struct-of-array / array-of-struct fields are
// E600-slice, so the byte buffer is flattened: struct S {int x; char c;
// float f} is S3254 {x:i32, c:i32, f:f32} (char as i32 value 97='a' since
// `x as c_char`/char lit does not unify, E300/E314 family) and struct T
// { DECL_BUFFER(struct S,buffer) } is T3254 keeping S's three lanes as
// scalar fields buf_x/buf_c/buf_f. Each cast `(struct S*)buffer` becomes
// using the buffer value directly (identity, the reinterpret the C does);
// assignments and returns keep their C values (0 for zero-init foo/quux/
// quibble, 'a'=97 for bar, 3.0f for baz, 12 for quorble). char returns
// become i32 descriptors, float stays f32. main is added (C has none)
// and checks foo==0, bar==97, baz==3.0, quux==0, quibble==0.0,
// quorble==12.
struct S3254 {
    x: i32,
    c: i32,
    f: f32,
}

struct T3254 {
    buf_x: i32,
    buf_c: i32,
    buf_f: f32,
}

fn foo() -> i32 {
    var s_ptr: S3254 = S3254 { x: 0, c: 0, f: 0.0 };
    return s_ptr.x;
}

fn bar() -> i32 {
    var s_view: S3254 = S3254 { x: 0, c: 0, f: 0.0 };
    s_view.c = 97;
    return s_view.c;
}

fn baz() -> f32 {
    var s_view: S3254 = S3254 { x: 0, c: 0, f: 0.0 };
    s_view.f = 3.0;
    return s_view.f;
}

fn quux() -> i32 {
    var t: T3254 = T3254 { buf_x: 0, buf_c: 0, buf_f: 0.0 };
    var s_ptr: S3254 = S3254 { x: t.buf_x, c: t.buf_c, f: t.buf_f };
    return s_ptr.c;
}

fn quibble() -> f32 {
    var t_ptr: T3254 = T3254 { buf_x: 0, buf_c: 0, buf_f: 0.0 };
    var s_ptr: S3254 = S3254 { x: t_ptr.buf_x, c: t_ptr.buf_c, f: t_ptr.buf_f };
    return s_ptr.f;
}

fn quorble() -> i32 {
    var buffer: T3254 = T3254 { buf_x: 0, buf_c: 0, buf_f: 0.0 };
    buffer.buf_x = 12;
    var s_ptr: S3254 = S3254 { x: buffer.buf_x, c: buffer.buf_c, f: buffer.buf_f };
    return s_ptr.x;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 0) { bad += 1; }
    if (bar() != 97) { bad += 1; }
    if (baz() != 3.0) { bad += 1; }
    if (quux() != 0) { bad += 1; }
    if (quibble() != 0.0) { bad += 1; }
    if (quorble() != 12) { bad += 1; }
    return bad;
}
