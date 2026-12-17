// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010313-1.c
// tags: portable c89 gcc-ext
// c-note: __mode__(__SI__) is the signed-int mode, written i32; the
// c-note: attribute is dropped and the prototype becomes an extern decl.
extern "C" {
    fn bar(foo: i32) -> void;
}