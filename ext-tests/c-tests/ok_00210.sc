// source: refs/c-testsuite/tests/single-exec/00210.c
// tags: portable c89 needs-cpp
// review: ok
// run: 42
// run: 42
// c-note: the packed attribute becomes pragma(packed) on the union; the
// stdcall and noinline attributes have no SafeC spelling and are dropped,
// foo's extern declaration merging into its definition; the uint16_t and
// uint8_t typedefs are kept as aliases; the ATTR macro is dropped; the
// two calls cast the void* function pointer to a function pointer and
// call through it, the second spelling int(ATTR *)(void) being the same
// type
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type uint16_t = c_ushort;
type uint8_t = c_uchar;
pragma(packed) union Unaligned16a { u: uint16_t, b: [2]uint8_t }
pragma(packed) union Unaligned16b { u: uint16_t, b: [2]uint8_t }
fn foo() -> void {
}
fn actual_function() -> i32 {
    return 42;
}
fn main() -> i32 { unsafe {
    var function_pointer: ptr void = (&actual_function) as ptr void;
    var a: i32 = (*(((function_pointer) as ptr (() -> i32))))();
    var r1: c_int = printf("%i\n", a);
    var b: i32 = (*(((function_pointer) as ptr (() -> i32))))();
    var r2: c_int = printf("%i\n", b);
    return 0;
} }