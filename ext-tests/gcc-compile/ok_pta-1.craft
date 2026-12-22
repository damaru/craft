// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pta-1.c
// tags: portable c89
// c-note: the JSNewObjectMapOp/JSGetMethodOp typedefs are inlined
// c-note: as function-pointer field types (a fn-type alias here is
// c-note: a finite-size cycle, E300); forward pointer references
// c-note: to later structs resolve. obj is a var parameter because
// c-note: the C body reassigns it.
struct JSObjectOps { newObjectMap: (ptr JSObject) -> ptr JSObject }
struct JSXMLObjectOps { base: JSObjectOps, getMethod: (ptr JSObject) -> ptr JSObject }
struct JSObjectMap { ops: ptr JSObjectOps }
struct JSObject { map: ptr JSObjectMap }
var js_XMLObjectOps: JSXMLObjectOps = JSXMLObjectOps { base: JSObjectOps { newObjectMap: null }, getMethod: null };
fn JS_GetMethod(var obj: ptr JSObject) -> ptr JSObject {
    unsafe {
        if (((*((*obj).map)).ops) == ((&js_XMLObjectOps.base) as ptr JSObjectOps)) {
            var ops: ptr JSXMLObjectOps = ((*((*obj).map)).ops) as ptr JSXMLObjectOps;
            obj = (*ops).getMethod(obj);
        }
    }
    return obj;
}
