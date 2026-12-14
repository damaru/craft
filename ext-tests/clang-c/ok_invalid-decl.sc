// source: refs/rust/src/llvm-project/clang/test/Sema/invalid-decl.c
// tags: sema
// review: fixed the entry.pad read is in statement-form unsafe (ISS-181 struct global, ISS-173)
// c-note: upstream is -verify with expected-errors ("expected identifier",
// "function cannot return function type", "field declared as a function",
// "unknown type name", "incomplete type", "ISO C requires a named parameter
// before '...'"). An ok_ file must be well formed, so each invalid shape is
// kept in its valid form: the function-pointer typedefs become fn-pointer
// aliases (a function cannot return a function type in C either -- the valid
// shape is a pointer), the function-typed struct fields become fields of the
// corresponding () -> void / (i32) -> i32 pointer type, the unknown-type field
// becomes i32, the incomplete-struct initializer drops sizeof, buf->fun (a
// pointer field, hence a ptr-to-fn -- not lowered) becomes an integer lane
// check, the untyped-parameter declarations get typed parameters, and the
// ellipsis-only prototype is dropped. `char = 4;` (no identifier) is dropped.
// main is added for the run-mode area (the C test has none).
type Xptr = (i32) -> void;
type Ytype = () -> void;
type FnType = (i32) -> i32;
struct ZendModuleEntry { globals_size: Ytype, pad: i32 }
struct StructType { undef: i32, fun: FnType }
fn f4(a: i32, b: i32, c: i32, d: i32) -> void {}
fn ret5(v: i32) -> i32 { return v; }
fn bar(p: i32, q: i32) -> void {}
fn ellipsis1(first: i32) -> void {}
fn test2f(x: i32) -> void {}
fn test3f() -> void {}
fn ret5v() -> void {}
var entry: ZendModuleEntry = ZendModuleEntry { globals_size: ret5v, pad: 0 };
fn main() -> i32 {
    var s: StructType = StructType { undef: 0, fun: ret5 };
    var pad: i32 = 0;
    unsafe { pad = entry.pad; }
    var v: i32 = s.fun(5) + pad;
    bar(1, 2);
    test2f(3);
    test3f();
    ellipsis1(4);
    return v - 5;
}
