// q: Q65 Q86
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// Q86 (spec §13.1): an unqualified `cinclude` of a header that declares a
// prelude name (C `free`) does not bring that name into scope, so `free`
// stays the SafeC prelude builtin, which takes an own(T) pointer.  The C
// function `void free(void *p)` is reached only through the qualified
// `use cf = cinclude(...)` form as `cf.free(p)`; the header's other
// declarations (`twice`) still arrive unqualified.
use cf = cinclude("funcs.h");
cinclude("funcs.h");

fn prelude_free() -> void {
    var b: own(i32) = box(1);
    free(b);
}

fn c_free(p: ptr(void)) -> void {
    unsafe {
        cf.free(p);
    }
}

fn header_call(a: c_int) -> c_int {
    return unsafe { twice(a) };
}
