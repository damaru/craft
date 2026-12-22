// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49886.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone, __nonnull__(1))) are dropped.
// c-note: Pcc_cell field type is renamed typ (type is reserved) and
// c-note: globals gi/cond are renamed gi_g/cond_g, accessed in unsafe.
// c-note: the nine repeated flag tests become a loop over shifts
// c-note: 18..10; getnull returns null directly.
struct PMC_s { flags: c_uint }
struct Pcc_cell { p: ptr PMC_s, bla: c_long, typ: c_long }
var gi_g: i32 = 0;
var cond_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn never_ever(interp: i32, pmc: ptr PMC_s) -> void {
    abort();
}
fn mark_cell(interp: ptr i32, c: ptr Pcc_cell) -> void {
    var condv: i32 = 0;
    unsafe {
        condv = cond_g;
    }
    if (condv == 0) {
        return;
    }
    for (var k: i32 = 18; k >= 10; k -= 1) {
        unsafe {
            if (c != null && (*c).typ == (4 as c_long) && (*c).p != null) {
                var pmc: ptr PMC_s = (*c).p;
                if (((*pmc).flags & ((1 << k) as c_uint)) == (0 as c_uint)) {
                    never_ever(gi_g + (19 - k), pmc);
                }
            }
        }
    }
}
fn foo(interp: ptr i32, c: ptr Pcc_cell) -> void {
    mark_cell(interp, c);
}
fn getnull() -> ptr Pcc_cell {
    return null;
}
fn main() -> i32 {
    var gp: ptr i32 = null;
    unsafe {
        cond_g = 1;
        gp = (&gi_g) as ptr i32;
    }
    for (var i: i32 = 0; i < 100; i += 1) {
        foo(gp, getnull());
    }
    return 0;
}
fn bar_1(interp: ptr i32, c: ptr Pcc_cell) -> void {
    unsafe {
        (*c).bla = (*c).bla + (1 as c_long);
    }
    mark_cell(interp, c);
}
fn bar_2(interp: ptr i32, c: ptr Pcc_cell) -> void {
    unsafe {
        (*c).bla = (*c).bla + (2 as c_long);
    }
    mark_cell(interp, c);
}
