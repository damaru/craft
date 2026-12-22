// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000224-1.c
// tags: portable c99
// c-note: bit-field members of the anonymous gu struct become plain
// c-note: fields (widths 3/1/32 are not preserved as layout; the 32-bit
// c-note: val store is masked instead). The field named type is renamed
// c-note: ty (type is reserved). The do-while(0) initializer runs once
// c-note: and becomes a plain assignment. Designated initializers become
// c-note: named-field aggregates.
enum Lisp_Type { Lisp_Int, Lisp_Record, Lisp_Cons, Lisp_String, Lisp_Vector, Lisp_Symbol, Lisp_Char }
struct gu_s {
    ty: Lisp_Type,
    markbit: c_ulong,
    val: c_ulong
}
union Lisp_Object {
    gu: gu_s,
    i: c_long
}
var initialized: i32 = 0;
extern "C" {
    fn call_critical_lisp_code(v: Lisp_Object) -> void;
}
fn init_device_faces(d: ptr i32) -> void {
    var inited: i32 = 0;
    unsafe {
        inited = initialized;
    }
    if (inited != 0) {
        var dv: c_ulong = 0;
        var mask32: c_ulong = 4294967295;
        unsafe {
            dv = d as c_ulong;
        }
        var tdevice: Lisp_Object = Lisp_Object { gu: gu_s { ty: Lisp_Type.Lisp_Record, markbit: 0, val: dv & mask32 } };
        call_critical_lisp_code(tdevice);
    }
}
