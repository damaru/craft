// source: refs/c-testsuite/tests/single-exec/00211.c
// tags: portable c99 needs-cpp
// review: ok
// run: n+1 = 15
// c-note: the macros ACPI_TYPE_INVALID and n become consts; NUM_NS_TYPES
// is ACPI_TYPE_INVALID + 1, which evaluates to 31, so the global int array
// becomes [31]i32 zero-filled and the const names the array length; n + 1
// is 15 and reaches the variadic printf as i32
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const ACPI_TYPE_INVALID: i32 = 0x1E;
const NUM_NS_TYPES: i32 = ACPI_TYPE_INVALID + 1;
const n: i32 = 0xE;
var array: [NUM_NS_TYPES]i32 = [0, ..];
fn main() -> i32 { unsafe {
    var r1: c_int = printf("n+1 = %d\n", n + 1);
    return 0;
} }