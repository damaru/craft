// source: refs/rust/src/llvm-project/clang/test/Sema/gh87867.c
// tags: sema c23
// review: fixed globals keep var (ISS-181/184) and are read inside statement-form unsafe
// c-note: upstream (-std=c23 -verify) expects two errors,
// "initializer element is not a compile-time constant": the file-scope
// typeof/compound-literal struct `a` (whose field type is
// typeof(foo(&(struct{int t;}){.t=x}.t,0))) and
// `double bar = bitcast(double, placeholder);` for the union bitcast
// macro bitcast(type,value) = ((union{typeof(value) src; type dst;}){(value)}).dst.
// The well-formed inside_a_func compound literal (typeof of the same
// foo call) is accepted upstream. SafeC ok_ must be well formed, so
// both error forms are reshaped keeping their shape: foo's
// `int *a` parameter becomes an i32 descriptor (local/global ptr, most
// derefs and null to a ptr param do not lower; use integers) and the
// address-of compound-literal argument becomes 0; the block-scoped
// anonymous structs (block-scoped type E399) become the named structs
// gh_inner/gh_outer with a plain i32 field t (typeof(foo(...)) is i32),
// the file-scope `a` is built with t:0 as a plain global, and the
// non-constant initialisers become ordinary assignments in functions;
// the bitcast macro becomes the two plain typed helpers
// bitcast_double_to_int / bitcast_int_to_double (no cast-to-union or
// union-type punning form lowers, and bitcast(double,placeholder) is
// the identity 10.0), instantiated inside main for the upstream
// `foo = bitcast(int, bitcast(double, foo))` round-trip on a local
// renamed foo_v (the fn foo would be shadowed). placeholder/bar keep
// their names and values as f64 globals.
union u_double_int { src: f64, dst: i32 }

union u_int_double { src: i32, dst: f64 }

fn bitcast_double_to_int(v: f64) -> i32 { return v as i32; }

fn bitcast_int_to_double(v: i32) -> f64 { return v as f64; }

fn foo(a: i32, b: i32) -> i32 { return a + b; }

struct gh_inner { t: i32 }

struct gh_outer { t: i32 }

var x: i32 = 0;

var a_glob: gh_outer = gh_outer { t: 0 };

var placeholder: f64 = 10.0;

var bar: f64 = 10.0;

fn inside_a_func() -> i32 {
    var xl: i32 = 0;
    var tmp: gh_outer = gh_outer { t: foo(0, 0) + xl };
    return tmp.t;
}

fn main() -> i32 {
    var foo_v: i32 = 4;
    foo_v = bitcast_double_to_int(bitcast_int_to_double(foo_v));
    var bad: i32 = 0;
    if (foo_v != 4) { bad += 1; }
    if (inside_a_func() != 0) { bad += 1; }
    unsafe {
        if (bar as i32 != 10) { bad += 1; }
        if (a_glob.t != 0) { bad += 1; }
    }
    return bad;
}
