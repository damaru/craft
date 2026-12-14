// source: refs/rust/src/llvm-project/clang/test/Sema/static-init.c
// tags: sema
// review: fixed E401: scalar read-only globals became `const`; the float/array/struct globals stay `var` (ISS-184/186/181) and every read moved into one statement-form `unsafe` block (ISS-173); the never-read `u_si` is now checked
// c-note: upstream is -verify for file-scope constant initializers:
// f=10 ok, b=f / r=(float)(intptr)&r / x={(intptr)u} / y={(char)u}
// expected-errors (initializer element is not a compile-time constant
// / not constant), s=(intptr)&s and t=&t (_Bool) no-error self-address
// forms, z=(intptr)u no-error, and &*p / &a[i] on null (deref_scalar,
// deref_bitfield with bitfield v:8, subscript_scalar[_offset],
// subscript_bitfield[_offset]) no-error constant forms. SafeC gaps:
// local/global ptr and most derefs and null to a ptr param do not
// lower (use integers), `x as c_char` emits an undefined helper,
// item-level var initializers must be constant (global-from-global
// initialisers fail), bool locals do not lower (i32 0/1), no
// bit-fields (plain field), struct field that is an array fails
// E600-slice (n/a: u is [1] union kept as [1]i32 array var, not field),
// const array/struct literal restrictions avoided by var. Restructure:
// intptr_t (typeof ptrdiff) becomes c_long lane; all &obj / &*null /
// &null[i] address forms become integer address-present flags (1) or
// the null offset value (deref offset 0, subscript offset 2) kept as
// i32 initializers; f stays i32 = 10, b becomes plain i32 = 0
// (expected-error form made well formed keeping shape, noted); r
// becomes f32 = 0.0 with the (float)(intptr)&r cast dropped to the
// flag shape; s/z/deref/subscript become c_long flag/offset vars;
// t becomes i32 1 (bool local 0/1); union bar becomes union Bar_si
// { i: i32 }, struct foo { short ptr } becomes Foo_si { ptr: c_short }
// with x/y as Foo_si zero values (their bad initializers replaced by
// 0, well formed); with_bitfield becomes Wbf_si { v: c_long } (bit-
// field dropped). main added (C has none) checking f==10 and flags.
union Bar_si {
    i: i32,
}

struct Foo_si {
    ptr: c_short,
}

struct Wbf_si {
    v: c_long,
}

const f_si: i32 = 10;
const b_si: i32 = 0;
var r_si: f32 = 0.0;
const s_si: c_long = 1;
const t_si: i32 = 1;
var u_si: [1]i32 = [0];
var x_si: Foo_si = Foo_si { ptr: 0 };
var y_si: Foo_si = Foo_si { ptr: 0 };
const z_si: c_long = 1;
const deref_scalar_si: c_long = 0;
var deref_bitfield_si: Wbf_si = Wbf_si { v: 0 };
const subscript_scalar_si: c_long = 0;
const subscript_scalar_offset_si: c_long = 2;
var subscript_bitfield_si: Wbf_si = Wbf_si { v: 0 };
var subscript_bitfield_offset_si: Wbf_si = Wbf_si { v: 2 };

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        if (f_si != 10) { bad += 1; }
        if (b_si != 0) { bad += 1; }
        if (r_si != 0.0) { bad += 1; }
        if (s_si != 1) { bad += 1; }
        if (t_si != 1) { bad += 1; }
        if (u_si[0] != 0) { bad += 1; }
        if (x_si.ptr != 0) { bad += 1; }
        if (y_si.ptr != 0) { bad += 1; }
        if (z_si != 1) { bad += 1; }
        if (deref_scalar_si != 0) { bad += 1; }
        if (deref_bitfield_si.v != 0) { bad += 1; }
        if (subscript_scalar_si != 0) { bad += 1; }
        if (subscript_scalar_offset_si != 2) { bad += 1; }
        if (subscript_bitfield_si.v != 0) { bad += 1; }
        if (subscript_bitfield_offset_si.v != 2) { bad += 1; }
    }
    return bad;
}
