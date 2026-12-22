// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65735.c
// tags: portable c89
// c-note: foo is an extern C declaration because forward prototypes are
// c-note: rejected. bar parameters are var because the body assigns them.
// c-note: The b++ value is sequenced through a temp.
extern "C" {
    fn foo() -> i32;
}
fn bar(var a: i32, var b: i32, var c: i32) -> void {
    while (a == 0) {
        c = foo();
        if (c == 7) {
            c = b;
        }
        match (c) {
            1 => {
                var oldb: i32 = b;
                b = b + 1;
                a = oldb;
                if (b != 0) {
                    b = 1;
                }
            }
            default => {
            }
        }
    }
}
