// xfail: `fn @kind_of(T: type)` and `fn @type_name(T: type)` keep their declarations, but the `T: type` parameter is written as `(params _)` in the .sci record and `exports.c` does not rebuild it, so an imported call is E601 "expects 0 arguments"
use m = include("../../std/meta.sc");

fn main() -> i32 {
    const k = m.kind_of(i32);
    const s = m.type_name(i32);
    return 0;
}
