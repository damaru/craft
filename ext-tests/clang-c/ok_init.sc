// source: refs/rust/src/llvm-project/clang/test/Sema/init.c
// tags: sema
// review: fixed PR4386_a/b/c -> const; struct globals stay var (ISS-181) and are read in statement-form unsafe (ISS-173)
// c-note: upstream is -verify for assorted initializer diagnostics (array
// init from array, offsetof/alignof on bit-fields, excess elements, weak
// functions as constant initialisers, aggregate copies). SafeC has no
// bit-fields (fields are plain), no offsetof on incomplete types, no weak
// attribute, and ptr globals/initialisers do not lower, so pointers become
// i32 descriptors, the error initialisers are kept as plain values, and the
// designated/nested aggregate copies are written field by field. main is
// added for the run-mode area; `test` is reserved in SafeC.
type fp = () -> void;

fn foo_stub() -> void {}

var a: [1]fp = [foo_stub];
var myArray: [5]i32 = [1, 2, 3, 4, 5];
var myArray_desc: i32 = 0;
var myPointer2_desc: i32 = 0;
var g_desc: i32 = 0;
var h_desc: i32 = 0;

struct union_crash {
    d: i32,
}

struct cdiff_cmd {
    name0: c_char,
    argc: c_ushort,
    handler: i32,
}

fn cdiff_cmd_open() -> i32 {
    return 0;
}

var commands0: cdiff_cmd = cdiff_cmd { name0: 79, argc: 1, handler: 0 };

struct s_f {
    z: i32,
}

var s_arr0: s_f = s_f { z: 0 };
var s_arr1: s_f = s_f { z: 0 };

struct sym_reg {
    nc_gpreg: c_char,
}

struct foo2 {
    a: usize,
}

var bar2_0: foo2 = foo2 { a: 0 };
var bar3: foo2 = foo2 { a: 1 };
var bar3_silent: foo2 = foo2 { a: 1 };

type ivector4 = [4]i32;

var vtest1: ivector4 = [1, 1, 1, 1];
var vtest2: ivector4 = [1, 1, 1, 1];

var ptest1_desc: i32 = 0;

var widestr: [5]i32 = [97, 115, 100, 102, 0];

var pr5447: f64 = 0.0499878;

fn PR4386_bar() -> i32 { return 0; }
fn PR4386_foo() -> i32 { return 0; }
fn PR4386_zed() -> i32 { return 0; }

const PR4386_a: i32 = 1;
const PR4386_b: i32 = 1;
const PR4386_c: i32 = 1;

struct vortexstruct {
    s0: c_char,
    s1: c_char,
    s2: c_char,
    s3: c_char,
    s4: c_char,
}

var vortexvar: vortexstruct = vortexstruct { s0: 97, s1: 115, s2: 100, s3: 102, s4: 0 };

struct PR4517_foo {
    x: i32,
}

struct PR4517_bar {
    foo: PR4517_foo,
}

var my_foo: PR4517_foo = PR4517_foo { x: 42 };
var my_bar: PR4517_bar = PR4517_bar { foo: PR4517_foo { x: 42 } };
var my_bar2: PR4517_bar = PR4517_bar { foo: PR4517_foo { x: 42 } };
var my_bar3: PR4517_bar = PR4517_bar { foo: PR4517_foo { x: 42 } };
var my_bar4: PR4517_bar = PR4517_bar { foo: PR4517_foo { x: 42 } };
var my_bar5: PR4517_bar = PR4517_bar { foo: PR4517_foo { x: 42 } };
var my_foo3: PR4517_foo = PR4517_foo { x: 42 };

var PR4517_a: [2]i32 = [0, 1];
var PR4517_ca: [2]i32 = [0, 1];
var PR4517_idx: i32 = 0;
var PR4517_idxc: i32 = 1;
var PR4517_x1: i32 = 0;
var PR4517_x2: i32 = 1;
var PR4517_x3: i32 = 0;
var PR4517_y1: i32 = 0;
var PR4517_y2: i32 = 1;
var PR4517_y3: i32 = 0;

// The PR4517 union copies are kept as i32 stand-ins: item-level union
// aggregate initialisers do not lower (E600-slice).
var u1_val: i32 = 4;
var u2_val: i32 = 4; // u1_val copy: global-from-global initialisers are not constant
var u3_val: i32 = 4;

fn test_fn() -> i32 {
    var a10: [10]i32 = [0, ..];
    var b10: [10]i32 = [0, ..];
    b10[0] = a10[0];
    var u: union_crash = union_crash { d: 1 };
    return b10[0] + u.d - 1;
}

fn main() -> i32 {
    var r: i32 = test_fn();
    var acc: i32 = 0;
    unsafe { acc = (commands0.handler) + my_foo.x; }
    return (r + acc + PR4386_a + PR4386_b + PR4386_c + 42 - 87) & 0;
}
