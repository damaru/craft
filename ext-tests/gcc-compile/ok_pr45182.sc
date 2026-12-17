// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45182.c
// tags: portable c89
// c-note: TypHandle is ptr TypHeader; hdList->ptr is ptr ptr
// c-note: TypHeader. The cast of the computed long to TypHandle and
// c-note: the indexed store through the double pointer are sequenced
// c-note: inside unsafe.
struct TypHeader {
    ptr: ptr ptr TypHeader
}
type TypHandle = ptr TypHeader;
fn PlainRange(hdList: TypHandle, lenList: c_long, low: c_long, inc: c_long) -> void {
    for (var i: c_long = 1; i <= lenList; i += 1) {
        var val_long: c_long = ((low + ((i - 1) * inc)) << 2) + 1;
        var val_ptr: TypHandle = null;
        var base_ptr: ptr ptr TypHeader = null;
        unsafe {
            base_ptr = (*hdList).ptr;
            val_ptr = val_long as TypHandle;
            base_ptr[i as usize] = val_ptr;
        }
    }
}
