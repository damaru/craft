// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44831.c
// tags: portable c89
// c-note: Windows typedefs map to c_uchar/ptr void aliases. The
// c-note: while condition and the advance through ncb_reserve are
// c-note: sequenced per iteration inside unsafe; sizeof(HANDLE) is
// c-note: sizeof(ptr void).
type UCHAR = c_uchar;
type PUCHAR = ptr UCHAR;
type HANDLE = ptr void;
struct _NCB {
    ncb_reserve: [10]UCHAR
}
type NCB = _NCB;
type PNCB = ptr NCB;
struct NBCmdQueue {
    head: PNCB
}
fn NBCmdQueueFindNBC(queue: ptr NBCmdQueue, ncb: PNCB) -> ptr PNCB {
    var ret: ptr PNCB = null;
    unsafe {
        ret = (&(*queue).head) as ptr PNCB;
    }
    while (true) {
        var cond: bool = false;
        unsafe {
            if (ret == null) {
                cond = false;
            } else {
                cond = *ret != ncb;
            }
        }
        if (!cond) {
            break;
        }
        var cur: PNCB = null;
        unsafe {
            cur = *ret;
            ret = ((&(*cur).ncb_reserve[0 as usize]) as ptr c_uchar + sizeof(ptr void)) as ptr PNCB;
        }
    }
    return ret;
}
