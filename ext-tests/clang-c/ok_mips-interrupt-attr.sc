// source: refs/rust/src/llvm-project/clang/test/Sema/mips-interrupt-attr.c
// tags: sema
// review: fixed the read of the struct global test_var moved into a statement-form unsafe block (E401)
// c-note: upstream (-triple mips-img-elf -verify) checks the MIPS interrupt
// attribute: on a struct variable it warns, foo0 errors (non-string arg),
// foo1 warns (unsupported "EIC"), foo2 errors (too many args), the
// vector=sw0/hw0..hw5/eic/empty forms are accepted, foob warns (int return),
// fooc warns (has a parameter), and fooe/foof/foo10/foo11 error on
// mips16+interrupt incompatibility. SafeC has no attributes, so every
// declaration keeps its name as a plain fn (the pattern in
// ok_arm-interrupt-attr.sc): the struct variable test becomes a plain struct
// var, foo0's bad argument is dropped, foob keeps an i32 return (its warning
// shape), fooc keeps its i32 parameter, and the mips16 conflicts are dropped
// with the attributes. main is added (upstream has none) and calls them.
struct a { b: i32 }

var test_var: a = a { b: 0 };

fn foo0() -> void { }
fn foo1() -> void { }
fn foo2() -> void { }
fn foo3() -> void { }
fn foo4() -> void { }
fn foo5() -> void { }
fn foo6() -> void { }
fn foo7() -> void { }
fn foo8() -> void { }
fn foo9() -> void { }
fn fooa() -> void { }
fn food() -> void { }
fn foob() -> i32 { return 0; }
fn fooc(arg_a: i32) -> void { }
fn fooe() -> void { }
fn foof() -> void { }
fn foo10() -> void { }
fn foo11() -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    foo0();
    foo1();
    foo2();
    foo3();
    foo4();
    foo5();
    foo6();
    foo7();
    foo8();
    foo9();
    fooa();
    food();
    if (foob() != 0) { bad += 1; }
    fooc(0);
    fooe();
    foof();
    foo10();
    foo11();
    var t: i32 = 0;
    unsafe { t = test_var.b; }
    return bad + t;
}
