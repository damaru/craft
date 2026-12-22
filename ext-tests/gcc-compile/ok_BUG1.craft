// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG1.c
// tags: portable c89
// c-note: K&R definition normalised; register is dropped. The
// c-note: void (*)() field becomes a () -> void function-pointer
// c-note: field, and the nullProc local is a null function pointer.
// c-note: The typedef pointer aliases XtTextSource/TextWidget
// c-note: become type aliases to ptr. Field chains through pointers
// c-note: are inside unsafe. The undeclared foo() call is declared
// c-note: extern "C" returning c_int (the implicit int).
struct _XtTextSource {
    SetSelection: () -> void
}
type XtTextSource = ptr _XtTextSource;
struct _TextPart {
    source: XtTextSource
}
type TextPart = _TextPart;
struct _TextRec {
    text: TextPart
}
type TextWidget = ptr _TextRec;
extern "C" {
    fn foo() -> c_int;
}
fn XtTextUnsetSelection(w: TextWidget) -> void {
    var ctx: TextWidget = w;
    var nullProc: () -> void = null;
    var src: XtTextSource = null;
    var sel: () -> void = null;
    unsafe {
        src = (*ctx).text.source;
        sel = (*src).SetSelection;
    }
    if (sel != nullProc) {
        foo();
    }
}
