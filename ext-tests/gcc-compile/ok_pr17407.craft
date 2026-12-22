// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17407.c
// tags: portable c89
// c-note: The unsized-array typedef libxml_xpathCallbackArray[] is
// c-note: concretised: the global becomes ptr ptr libxml_xpathCallback
// c-note: (only element 3 is read, through (*_callbacks)[3]).
struct libxml_xpathCallback {
    ns_uri: ptr void
}
var libxml_xpathCallbacks: ptr ptr libxml_xpathCallback = null;
extern "C" {
    fn foo1() -> void;
}
fn foo() -> void {
    var uri: ptr void = null;
    unsafe {
        uri = (*libxml_xpathCallbacks)[3].ns_uri;
    }
    if (uri != null) {
        foo1();
    }
}
