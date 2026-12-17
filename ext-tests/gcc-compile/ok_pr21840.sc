// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21840.c
// tags: portable c99
// c-note: the handler type is a pointer to a fn type; the table is
// c-note: a var global of null handlers (const fn-ptr tables fail
// c-note: E511). The function comparison takes the address first
// c-note: (E314) inside unsafe, and the call goes through (*fp)()
// c-note: (TI-51).
type void_fn = () -> void;
type fn_handler_fn = ptr void_fn;
var fn_handler: [1]fn_handler_fn = [null];
extern "C" {
    fn fn_show_state() -> void;
}
fn k_spec(value: c_uchar) -> void {
    var func: ptr void = null;
    unsafe {
        func = fn_handler[value as usize] as ptr void;
    }
    unsafe {
        if (func == ((&fn_show_state) as ptr void)) {
            return;
        }
    }
    unsafe {
        var fp: fn_handler_fn = fn_handler[value as usize];
        (*fp)();
    }
}
