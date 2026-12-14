// source: refs/rust/src/llvm-project/clang/test/Sema/address_space_print_macro.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `test4_array` became const; 1 access wrapped in the statement form `unsafe { ... }`; var global `test_array` kept mutable
// c-note: every interesting line upstream is an expected-error/warning about
// address-space attributes: assigning or passing a pointer between address
// spaces, a conditional between non-overlapping address spaces, and the
// noderef attribute. SafeC has no address_space/noderef attributes and its
// ptr type cannot be lowered by the C emitter (E600), so the attribute macros
// are dropped, every pointer is modelled as a plain i32 handle, and the
// declarations/calls/assignments are kept well formed (the address-space
// diagnostics are not reproduced). The `#define ATTRS ...` redefinition warning
// and the macro-expansion text in the messages are likewise dropped. main is
// added for the run-mode area.
var test_array: [10]c_char = [0, ..];
const test4_array: i32 = 0;

fn test3_helper(p: i32) -> void {}

fn normal_case() -> void {
    var p: i32 = 0;
    var q: i32 = p;
    q = q;
}

fn cmp(x: i32, y: i32) -> i32 {
    if (x < y) {
        return x;
    }
    return y;
}

fn test3() -> void {
    unsafe { test3_helper(test_array[0] as i32); }
}

fn test4() -> void {
    test3_helper(test4_array);
}

fn func() -> void {
    var x: i32 = 0;
    var x2: i32 = 0;
    var x3: i32 = 0;
    var y: i32 = 0;
    y = x;
    y = x2;
    y = x3;
}

fn multiple_attrs(x: i32) -> void {
    var y: i32 = x;
    y = y;
}

fn override_macro_name() -> void {
    var x: i32 = 0;
    var y: i32 = x;
    y = y;
}

fn partial_macro_declaration() -> void {
    var x: i32 = 0;
    var y: i32 = x;
    var x2: i32 = 0;
    var y2: i32 = x2;
    y = y;
    y2 = y2;
}

fn main() -> i32 {
    normal_case();
    var r: i32 = cmp(1, 2);
    test3();
    test4();
    func();
    multiple_attrs(r);
    override_macro_name();
    partial_macro_declaration();
    return 0;
}
