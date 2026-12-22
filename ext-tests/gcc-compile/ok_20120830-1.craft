// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120830-1.c
// tags: portable c89
// c-note: keyring_search is an extern "C" declaration. hdcurrent is a
// c-note: var parameter because *hdcurrent++ steps the pointer itself;
// c-note: the dereferences and the step are inside unsafe.
extern "C" {
    fn keyring_search() -> i32;
}
fn keydb_search2(hdfound: ptr i32, var hdcurrent: ptr i32, a: ptr i32) -> i32 {
    var rc: i32 = -1;
    while (rc == -1) {
        var av: i32 = 0;
        unsafe {
            av = *a;
        }
        if (av == 1) {
            rc = keyring_search();
        }
        if (rc == -1) {
            unsafe {
                hdcurrent = hdcurrent + 1;
            }
        }
        if (rc == 0) {
            var hv: i32 = 0;
            unsafe {
                hv = *hdcurrent;
                *hdfound = hv;
            }
        }
    }
    return rc;
}
