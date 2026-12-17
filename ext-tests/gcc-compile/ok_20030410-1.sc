// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030410-1.c
// tags: portable c89
// c-note: static inline becomes a plain fn; the extern globals
// c-note: compiler_globals and executor_globals become var globals
// c-note: (the latter is the C definition); reads of it are in unsafe.
struct _zend_compiler_globals { }
struct _zend_ptr_stack {
    top: i32,
    top_element: ptr ptr void
}
struct _zend_executor_globals {
    uninitialized_zval_ptr: ptr i32,
    argument_stack: _zend_ptr_stack
}
type zend_executor_globals = _zend_executor_globals;
var compiler_globals: _zend_compiler_globals = _zend_compiler_globals {};
var executor_globals: zend_executor_globals = zend_executor_globals { uninitialized_zval_ptr: null, argument_stack: _zend_ptr_stack { top: 0, top_element: null } };
fn safe_free_zval_ptr(p: ptr i32) -> void {
    var ep: ptr i32 = null;
    unsafe {
        ep = executor_globals.uninitialized_zval_ptr;
    }
    if (p != ep) {
    }
}
fn zend_ptr_stack_clear_multiple() -> void {
    unsafe {
        executor_globals.argument_stack.top = executor_globals.argument_stack.top - 2;
    }
}
