// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43835.c
// tags: portable c89 needs-libc gcc-ext
// c-note: Pcc_cell.type is renamed ty (type is reserved); nonnull and
// c-note: noinline attributes are dropped; Parrot_gc_mark_PMC_alive_fun
// c-note: keeps its definition (it calls abort) and the forward
// c-note: declaration is dropped; reads through c are via a local copy.
struct PMC { flags: c_uint }
struct Pcc_cell { p: ptr PMC, bla: c_long, ty: c_long }
extern "C" {
    fn abort() -> void;
}
fn Parrot_gc_mark_PMC_alive_fun(interp: ptr i32, pmc: ptr PMC) -> void {
    abort();
}
fn mark_cell(interp: ptr i32, c: ptr Pcc_cell) -> void {
    var cp: ptr Pcc_cell = c;
    unsafe {
        if ((*cp).ty == 4 && (*cp).p != null && (((*(*cp).p).flags & ((1 as c_uint) << 18)) == (0 as c_uint))) {
            Parrot_gc_mark_PMC_alive_fun(interp, (*cp).p);
        }
    }
}
fn foo(interp: ptr i32, c: ptr Pcc_cell) -> void {
    mark_cell(interp, c);
}
fn main() -> i32 {
    var i: i32 = 0;
    var c: Pcc_cell = Pcc_cell { p: null, bla: 42, ty: 4 };
    foo((&i) as ptr i32, (&c) as ptr Pcc_cell);
    return 0;
}
