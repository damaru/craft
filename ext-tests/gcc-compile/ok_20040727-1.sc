// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040727-1.c
// tags: portable c89
// c-note: anonymous struct given the name GC_old_exc_ports_s; the
// c-note: typedef'd handler/flavor arrays are the element pointer
// c-note: types. GC_old_exc_ports made a named var global; element
// c-note: pointers formed inside unsafe.
struct GC_old_exc_ports_s {
    count: c_uint,
    masks: [16]c_uint,
    ports: [16]c_uint,
    flavors: [16]i32
}
type exception_handler_array_t = ptr c_uint;
type exception_flavor_array_t = ptr i32;
var GC_old_exc_ports: GC_old_exc_ports_s = GC_old_exc_ports_s { count: 0, masks: [0, ..], ports: [0, ..], flavors: [0, ..] };
extern "C" {
    fn task_get_exception_ports(masksCnt: ptr c_uint, old_handlers: exception_handler_array_t, old_flavors: exception_flavor_array_t) -> i32;
}
fn GC_dirty_init() -> void {
    var pm: ptr c_uint = null;
    var pp: ptr c_uint = null;
    var pf: ptr i32 = null;
    unsafe {
        pm = (&GC_old_exc_ports.masks[0]) as ptr c_uint;
        pp = (&GC_old_exc_ports.ports[0]) as ptr c_uint;
        pf = (&GC_old_exc_ports.flavors[0]) as ptr i32;
    }
    task_get_exception_ports(pm, pp, pf);
}
