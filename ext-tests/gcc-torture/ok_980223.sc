// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980223.c
// tags: portable c89 needs-libc
// c-note: object is a struct with a ptr c_char addr field; its
// c-note: type field is renamed typev (type is reserved) . The
// c-note: (object *) casts of char pointers and dereferences of
// c-note: them are inside unsafe; z.addr + sizeof(object) is char*
// c-note: arithmetic by sizeof(object) (type form) before the cast.
// c-note: The cons1/cons2 link initialisers take addresses of
// c-note: globals, which cannot appear in item initialisers, so the
// c-note: globals start zeroed and main wires the links inside
// c-note: unsafe before calling foo. bar calls the diverging abort.
struct object { addr: ptr c_char, typev: c_long }
var nil_g: i32 = 0;
var cons1: [2]object = [object { addr: null, typev: 0 }, object { addr: null, typev: 0 }];
var cons2: [2]object = [object { addr: null, typev: 0 }, object { addr: null, typev: 0 }];
extern "C" {
    fn abort() diverges;
}
fn bar(blah: object) -> object {
    abort();
}
fn foo(x: object, var y: object) -> object {
    unsafe {
        var xp: ptr object = x.addr as ptr object;
        var z: object = *xp;
        if ((z.typev & (64 as c_long)) != (0 as c_long)) {
            var bc: ptr c_char = z.addr + sizeof(object);
            var y2: object = *(bc as ptr object);
            y = y2;
            var zc: ptr object = z.addr as ptr object;
            z = *zc;
            if ((z.typev & (64 as c_long)) != (0 as c_long)) {
                y = bar(y);
            }
        }
        return y;
    }
}
fn main() -> i32 {
    var x: object = object { addr: null, typev: 0 };
    var y: object = object { addr: null, typev: 0 };
    unsafe {
        cons1[(0 as usize)].addr = (&nil_g) as ptr c_char;
        cons1[(0 as usize)].typev = 0;
        cons1[(1 as usize)].addr = (&nil_g) as ptr c_char;
        cons1[(1 as usize)].typev = 0;
        cons2[(0 as usize)].addr = (&cons1[0]) as ptr c_char;
        cons2[(0 as usize)].typev = 64;
        cons2[(1 as usize)].addr = (&nil_g) as ptr c_char;
        cons2[(1 as usize)].typev = 0;
        x.addr = (&cons2[0]) as ptr c_char;
        x.typev = 64;
        y.addr = (&nil_g) as ptr c_char;
        y.typev = 0;
        var three: object = foo(x, y);
    }
    return 0;
}
