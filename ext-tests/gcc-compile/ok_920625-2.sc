// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920625-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R definitions normalised; implicit-int returns become
// c-note: void. The typedefs are kept as type aliases (Cursor, String,
// c-note: caddr_t, Boolean, Cardinal, Widget); the opaque _WidgetRec
// c-note: pointee gets a dummy field. Local extern declarations inside
// c-note: the C functions move to a file-scope extern "C" block; the
// c-note: extern data busy, left_ptr and cwd become defined vars.
// c-note: XtDisplay returns an opaque ptr i32. The strcmp-style
// c-note: ternary on "rm -fr" != NULL is constant true, so only its
// c-note: strcpy branch is kept. String literals passed to String
// c-note: (ptr c_char) parameters are spelled as local c_char arrays.
// c-note: All var-global reads and tmp-> field accesses are in unsafe.
// c-note: The (void*)0 execute argument is a typed String null local
// c-note: (a bare null argument does not infer, E311).
use st = cinclude("string.h");
use io = cinclude("stdio.h");
type Cursor = c_uint;
type String = ptr c_char;
type caddr_t = ptr c_char;
type Boolean = c_char;
type Cardinal = c_uint;
struct _WidgetRec {
    dummy: i32
}
type Widget = ptr _WidgetRec;
struct XedwListReturnStruct {
    string: String,
    xedwList_index: i32,
    next: ptr XedwListReturnStruct
}
var return_list: ptr XedwListReturnStruct = null;
var srcdir: String = null;
var dstdir: String = null;
var busy: Cursor = 0;
var left_ptr: Cursor = 0;
var cwd: String = null;
extern "C" {
    fn setCursor(c: Cursor) -> void;
    fn query_dialog(s: String, b: Boolean) -> void;
    fn directoryManagerNewDirectory(s: String) -> Boolean;
    fn destroy_button_dialog() -> void;
    fn changestate(b: Boolean) -> void;
    fn execute(a: String, b: String, c: String, d: Boolean) -> i32;
    fn XBell(d: ptr i32, n: i32) -> void;
    fn XtDisplay(w: Widget) -> ptr i32;
    fn XtMalloc(n: c_uint) -> String;
    fn XtRealloc(p: String, n: usize) -> String;
    fn XtFree(p: String) -> void;
}
fn trashQueryResult(w: Widget, delete: Boolean, call_data: caddr_t) -> void {
    var rmstring: String = null;
    var status: i32 = 0;
    var tmp: ptr XedwListReturnStruct = null;
    var busyv: Cursor = 0;
    unsafe {
        busyv = busy;
    }
    setCursor(busyv);
    destroy_button_dialog();
    if (delete == 1 as Boolean) {
        var rmlit: [7]c_char = ['r' as c_char, 'm' as c_char, ' ' as c_char, '-' as c_char, 'f' as c_char, 'r' as c_char, 0 as c_char];
        var rmcmd: [3]c_char = ['r' as c_char, 'm' as c_char, 0 as c_char];
        var fmt1: [8]c_char = ['%' as c_char, 's' as c_char, ' ' as c_char, 39 as c_char, '%' as c_char, 's' as c_char, 39 as c_char, 0 as c_char];
        var msg: [18]c_char = ['C' as c_char, 'a' as c_char, 'n' as c_char, 39 as c_char, 't' as c_char, ' ' as c_char, 'r' as c_char, 'e' as c_char, 'm' as c_char, 'o' as c_char, 'v' as c_char, 'e' as c_char, ' ' as c_char, 'f' as c_char, 'i' as c_char, 'l' as c_char, 'e' as c_char, 0 as c_char];
        rmstring = st.strcpy(XtMalloc((st.strlen((&rmlit[0]) as ptr const c_char) as c_uint) + 1), (&rmlit[0]) as ptr const c_char);
        unsafe {
            tmp = return_list;
        }
        while (tmp != null) {
            var tstr: String = null;
            unsafe {
                tstr = (*tmp).string;
            }
            rmstring = XtRealloc(rmstring, sizeof(c_char) * (st.strlen(rmstring) + st.strlen(tstr) + 5));
            io.sprintf(rmstring, (&fmt1[0]) as ptr const c_char, rmstring, tstr);
            unsafe {
                tmp = (*tmp).next;
            }
        }
        var nullstr: String = null;
        status = execute(nullstr, (&rmcmd[0]) as ptr c_char, rmstring, 1 as Boolean);
        if (status != 0) {
            XBell(XtDisplay(w), 100);
            query_dialog((&msg[0]) as ptr c_char, 0 as Boolean);
        }
        XtFree(rmstring);
        var cwdv: String = null;
        unsafe {
            cwdv = cwd;
        }
        directoryManagerNewDirectory(cwdv);
    } else {
        changestate(1 as Boolean);
    }
    var leftv: Cursor = 0;
    unsafe {
        leftv = left_ptr;
    }
    setCursor(leftv);
    freeReturnStruct();
}
fn copyQueryResult(w: Widget, copy: Boolean, call_data: caddr_t) -> void {
    var copystring: String = null;
    var status: i32 = 0;
    var srclen: Cardinal = 0;
    var dstlen: Cardinal = 0;
    var tmp: ptr XedwListReturnStruct = null;
    var srcv: String = null;
    var dstv: String = null;
    destroy_button_dialog();
    var busyv: Cursor = 0;
    unsafe {
        busyv = busy;
        srcv = srcdir;
        dstv = dstdir;
    }
    setCursor(busyv);
    if (copy == 1 as Boolean) {
        srclen = st.strlen(srcv) as Cardinal;
        dstlen = st.strlen(dstv) as Cardinal;
        var cplit: [6]c_char = ['c' as c_char, 'p' as c_char, ' ' as c_char, '-' as c_char, 'r' as c_char, 0 as c_char];
        var cpcmd: [3]c_char = ['c' as c_char, 'p' as c_char, 0 as c_char];
        var fmt1: [8]c_char = ['%' as c_char, 's' as c_char, ' ' as c_char, 39 as c_char, '%' as c_char, 's' as c_char, 39 as c_char, 0 as c_char];
        var fmt2: [11]c_char = ['%' as c_char, 's' as c_char, ' ' as c_char, 39 as c_char, '%' as c_char, 's' as c_char, '/' as c_char, '%' as c_char, 's' as c_char, 39 as c_char, 0 as c_char];
        var msg: [17]c_char = ['C' as c_char, 'a' as c_char, 'n' as c_char, 39 as c_char, 't' as c_char, ' ' as c_char, 'c' as c_char, 'o' as c_char, 'p' as c_char, 'y' as c_char, ' ' as c_char, 'f' as c_char, 'i' as c_char, 'l' as c_char, 'e' as c_char, '!' as c_char, 0 as c_char];
        copystring = st.strcpy(XtMalloc((st.strlen((&cplit[0]) as ptr const c_char) as c_uint) + 1), (&cplit[0]) as ptr const c_char);
        unsafe {
            tmp = return_list;
        }
        while (tmp != null) {
            var tstr: String = null;
            unsafe {
                tstr = (*tmp).string;
            }
            copystring = XtRealloc(copystring, sizeof(c_char) * (st.strlen(copystring) + st.strlen(tstr) + (srclen as usize) + 6));
            io.sprintf(copystring, (&fmt2[0]) as ptr const c_char, copystring, srcv, tstr);
            unsafe {
                tmp = (*tmp).next;
            }
        }
        copystring = XtRealloc(copystring, sizeof(c_char) * (st.strlen(copystring) + (dstlen as usize) + 5));
        io.sprintf(copystring, (&fmt1[0]) as ptr const c_char, copystring, dstv);
        var nullstr: String = null;
        status = execute(nullstr, (&cpcmd[0]) as ptr c_char, copystring, 1 as Boolean);
        if (status != 0) {
            XBell(XtDisplay(w), 100);
            query_dialog((&msg[0]) as ptr c_char, 0 as Boolean);
        }
        XtFree(copystring);
        var cwdv: String = null;
        unsafe {
            cwdv = cwd;
        }
        directoryManagerNewDirectory(cwdv);
    } else {
        changestate(1 as Boolean);
    }
    XtFree(srcv);
    XtFree(dstv);
    var leftv: Cursor = 0;
    unsafe {
        leftv = left_ptr;
    }
    setCursor(leftv);
    freeReturnStruct();
}
fn freeReturnStruct() -> void {
}
