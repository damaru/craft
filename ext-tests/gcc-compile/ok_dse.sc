// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dse.c
// tags: portable c89 needs-libc
// c-note: dg -fpermissive dropped. The pointer arithmetic through
// c-note: (void *)p->stack is spelled with a usize intermediate
// c-note: (8192 is 1 << 13) plus a -1 pointer step, all inside unsafe.
// c-note: memset is declared extern "C". copy_thread falls off the
// c-note: end in C; a return 0 is added.

type microblaze_reg_t = c_ulong;
struct pt_regs {
    msr: microblaze_reg_t,
    pt_mode: i32
}
struct task_struct {
    stack: ptr void
}
extern "C" {
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
fn copy_thread(p: ptr task_struct) -> i32 {
    var childregs: ptr pt_regs = null;
    unsafe {
        var stk: ptr void = (*p).stack;
        var addr: usize = (stk as usize) + 8192;
        childregs = (addr as ptr pt_regs) - 1;
        var mr: ptr void = memset(childregs as ptr void, 0, sizeof(pt_regs));
        (*childregs).pt_mode = 1;
    }
    return 0;
}
