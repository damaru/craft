// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr67143.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_expect(b, 0) is incidental and becomes b != 0.
// c-note: __sync_add_and_fetch is spelled as a plain add inside unsafe with
// c-note: a c-note here: atomicity is not observed in check mode. The
// c-note: noreturn attribute on ut_dbg_assertion_failed is dropped. The
// c-note: uninitialised e starts at null. The empty string binds to the
// c-note: extern C parameter.
extern "C" {
    fn ut_dbg_assertion_failed() -> void;
    fn dict_index_is_spatial(p: ptr i32) -> c_long;
    fn btr_block_get_func(p: ptr const c_char) -> void;
    fn btr_page_get_level_low(p: ptr c_uchar) -> c_long;
}
var a: c_long = 0 as c_long;
var c: c_long = 0 as c_long;
var b: i32 = 0;
var d: i32 = 0;
fn btr_validate_level(p1: c_long) -> void {
    var e: ptr c_uchar = null;
    while (true) {
        var lvl: c_long = btr_page_get_level_low(e);
        if (p1 == lvl) {
            break;
        }
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        if (bv != 0) {
            ut_dbg_assertion_failed();
        }
        var hit: c_long = 0 as c_long;
        unsafe {
            hit = dict_index_is_spatial((&d) as ptr i32);
        }
        if (hit != (0 as c_long)) {
            while (true) {
                var cv: c_long = 0 as c_long;
                unsafe {
                    cv = c;
                }
                if (cv == (5535 as c_long)) {
                    break;
                }
                unsafe {
                    a = a + (536870912 as c_long);
                }
                btr_block_get_func("");
            }
        }
    }
    var j: c_long = 0 as c_long;
    while (j != (0 as c_long)) {
        btr_validate_level((0 as c_long) - j);
        j = j + (1 as c_long);
    }
}
