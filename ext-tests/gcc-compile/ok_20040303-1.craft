// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040303-1.c
// tags: portable c89
// c-note: (input_t*)0 spelled null; (input_t*)id cast sequenced in
// c-note: unsafe. Uninitialized ip/prev zero-initialized to null.
struct input {
    next: ptr input
}
type input_t = input;
var inputs: ptr input_t = null;
fn RemoveInput(id: c_ulong) -> void {
    var ip: ptr input_t = null;
    var prev: ptr input_t = null;
    var idp: ptr input_t = null;
    unsafe {
        idp = (id as ptr input_t);
    }
    while (true) {
        if (ip == idp) {
            break;
        }
    }
    if (ip == null) {
        return;
    }
    unsafe {
        (*prev).next = (*ip).next;
    }
}
