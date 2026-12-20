// source: refs/rust/src/llvm-project/clang/test/Sema/cast-to-union.c
// tags: sema
// review: fixed read the union/struct globals in a statement-form `unsafe` block (ISS-173 E401)
// c-note: upstream (-verify -pedantic) checks the GNU cast-to-union extension:
// (union u)x from int is a warning, from int*/unsigned/double are errors, a
// plain `union u x = 7` initializer is an error, and the struct s compound
// literal at the end is well formed. SafeC has no cast-to-union form, so every
// cast/initialiser becomes an explicit union construction `u { i: <int operand>
// }`; the pointer, unsigned and double error cases keep their shape as
// integer constructions (the pointer operand is an i32 because local/global
// ptr does not lower, and null to a ptr param does not lower). The anonymous
// bitfield `unsigned : 3` becomes a named c_uint field pad (bitfields have no
// SafeC form). The non-constant file-scope cast (union u)i becomes a local
// built in a function, and zz is returned from main instead of being a second
// main-shaped global. main is added for the run-mode area (upstream has none).
union u {
    i: i32,
    pad: c_uint,
}

fn f(v: u) -> void { unsafe {
    var sink: i32 = v.i;
    sink = sink;
} }

fn test_cast(x: i32) -> void {
    f(u { i: x });
    f(u { i: 0 });
    var uv: c_uint = 2;
    f(u { i: uv as i32 });
    var d: f64 = 1.0;
    f(u { i: d as i32 });
}

var w: u = u { i: 2 };

var ww: u = u { i: 1 };

var xglob: u = u { i: 7 };

var iglob: i32 = 0;

struct s {
    a: i32,
    b: i32,
}

var yglob: s = s { a: 1, b: 5 };

fn main() -> i32 {
    test_cast(3);
    var zz: u = u { i: 0 };
    var zloc: s = s { a: 1, b: 5 };
    // the union/struct globals are only readable inside `unsafe` (ISS-173)
    unsafe {
        zz = u { i: iglob };
    }
    f(zz);
    var total: i32 = 0;
    unsafe {
        total = zz.i + zloc.a + zloc.b + w.i + ww.i + xglob.i + yglob.a + yglob.b;
    }
    return total - total;
}
