// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69999.c
// tags: portable c89
// c-note: The goto ts into the inner loop body is kept inside unsafe with
// c-note: its label before the uh %= uh statement. % is spelled out from %=
// c-note: and the global is read and written inside unsafe.
var uh: i32 = 0;
fn ha() -> void {
    while (true) {
        var uv: i32 = 0;
        unsafe {
            uv = uh;
        }
        if (uv == 0) {
            break;
        }
        unsafe {
            uh = 0;
        }
        while (true) {
            var uv2: i32 = 0;
            unsafe {
                uv2 = uh;
            }
            if (!(uv2 < 1)) {
                break;
            }
            unsafe {
                uh = 0;
            }
            var uv3: i32 = 0;
            unsafe {
                uv3 = uh;
            }
            if (uv3 != 0) {
                ts:
                unsafe {
                    uh = uh % uh;
                }
            }
            unsafe {
                uh = uh + 1;
            }
        }
        unsafe {
            uh = uh + 1;
        }
    }
    unsafe {
        goto ts;
    }
}
