// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980816-1.c
// tags: portable c89 gcc-ext
// c-note: the dg skip line is dropped. __SIZE_TYPE__ size_t becomes
// c-note: usize. The incomplete widget structs are concretized as
// c-note: empty structs (only pointers are used). The extern data
// c-note: commandWidgetClass and XtStrings become defined const
// c-note: globals (extern data has no SafeC form; the widget-class
// c-note: global is var because a const null pointer is E601, read
// c-note: into cls_val inside unsafe); XtStrings is sized
// c-note: 430 so the XtStrings[429] and [136] addresses are in range.
// c-note: The variadic XtVaCreateManagedWidget call is concretized to
// c-note: the exact argument list of its single call site as an extern
// c-note: declaration. Pointer-field reads/writes through Buttons are
// c-note: inside unsafe; the i ? ... : null choice is sequenced.
type XtPointer = ptr void;
type Widget = ptr _WidgetRec;
type WidgetClass = ptr _WidgetClassRec;
struct _WidgetRec {
}
struct _WidgetClassRec {
}
type XtCallbackProc = (Widget, XtPointer, XtPointer) -> void;
var commandWidgetClass: WidgetClass = null;
const XtStrings: [430]c_char = [0, ..];
extern "C" {
    fn XtVaCreateManagedWidget(name: ptr const c_char, cls: WidgetClass, parent: Widget, a1: ptr const c_char, a2: ptr const c_char, a3: ptr const c_char, a4: Widget, a5: ptr const c_char, a6: Widget, a7: ptr const c_char, a8: i32, a9: ptr void) -> Widget;
    fn XtAddCallback(name: ptr const c_char, cb: XtCallbackProc, client: XtPointer) -> void;
}
struct DialogButtonType {
    Name: ptr const c_char,
    Label: ptr const c_char,
    Callback: XtCallbackProc,
    ClientData: XtPointer,
    W: Widget
}
type DialogButtonTypePtr = ptr DialogButtonType;
fn AddButtons(Parent: Widget, Top: Widget, Buttons: DialogButtonTypePtr, Count: usize) -> Widget {
    for (var i: usize = 0; i < Count; i += 1) {
        var lbl: ptr const c_char = null;
        unsafe {
            lbl = Buttons[i].Label;
        }
        if (lbl == null) {
            continue;
        }
        var nm: ptr const c_char = null;
        var lab: ptr const c_char = null;
        var cb: XtCallbackProc = null;
        var client: XtPointer = null;
        unsafe {
            nm = Buttons[i].Name;
            lab = Buttons[i].Label;
            cb = Buttons[i].Callback;
            client = Buttons[i].ClientData;
        }
        var prev_w: Widget = null;
        if (i != 0) {
            unsafe {
                prev_w = Buttons[i - 1].W;
            }
        }
        var s429: ptr const c_char = null;
        unsafe {
            s429 = (&XtStrings[429]) as ptr const c_char;
        }
        var cls_val: WidgetClass = null;
        unsafe {
            cls_val = commandWidgetClass;
        }
        var nullp: ptr void = null;
        var w: Widget = XtVaCreateManagedWidget(nm, cls_val, Parent, s429, lab, "fromHoriz", prev_w, "fromVert", Top, "resizable", 1, nullp);
        unsafe {
            Buttons[i].W = w;
        }
        var s136: ptr const c_char = null;
        unsafe {
            s136 = (&XtStrings[136]) as ptr const c_char;
        }
        XtAddCallback(s136, cb, client);
    }
    var result: Widget = null;
    unsafe {
        result = Buttons[Count - 1].W;
    }
    return result;
}
