// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr86659-2.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the little-endian scalar_storage_order attribute is dropped and
// c-note: the 29/4/31-bit fields become plain c_ulonglong fields:
// c-note: only field0 is ever assigned (23) and read for truthiness,
// c-note: so the storage layout is not observed.
extern "C" {
    fn abort() -> void;
}
struct struct1 { field0: c_ulonglong, field1: c_ulonglong, field2: c_ulonglong }
fn main() -> i32 {
    var value1: i32 = 0;
    var value2: i32 = 0;
    var value3: i32 = 0;
    var flag: c_uint = 0 as c_uint;
    var var1: struct1 = struct1 { field0: 0 as c_ulonglong, field1: 0 as c_ulonglong, field2: 0 as c_ulonglong };
    var1.field0 = 23 as c_ulonglong;
    flag = var1.field0 as c_uint;
    value1 = if (var1.field0 != (0 as c_ulonglong)) { 10 } else { 20 };
    if (var1.field0 != (0 as c_ulonglong)) {
        value2 = 10;
    } else {
        value2 = 20;
    }
    value3 = if (flag != (0 as c_uint)) { 10 } else { 20 };
    if (value1 != 10) {
        abort();
    }
    if (value2 != 10) {
        abort();
    }
    if (value3 != 10) {
        abort();
    }
    return 0;
}
