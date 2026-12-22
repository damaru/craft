// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040121-1.c
// tags: portable c89
// c-note: uninitialized locals zero-initialized; char* lines and int
// c-note: globals read/written inside unsafe. The for loop has no
// c-note: increment in C, so it is a while(true) with a bottom guard
// c-note: on isymBase. Pointer ordering (line_ptr < line_end) done in
// c-note: unsafe. p() returns void* in C; casts to char* sequenced
// c-note: inside unsafe. *fdp read into a temp before the call.
extern "C" {
    fn f(fmt: ptr const c_char, ...) -> void;
    fn g() -> i32;
    fn p() -> ptr void;
}
var isymBase: i32 = 0;
var ilineBase: i32 = 0;
var sym_hdr: i32 = 0;
var want_line: i32 = 0;
var proc_desc: i32 = 0;
var lines: ptr c_char = null;
fn print_file_desc(fdp: ptr i32) -> void {
    var str_base: ptr c_char = null;
    var symi: i32 = 0;
    var pdi: i32 = g();
    unsafe {
        str_base = (p() as ptr c_char);
    }
    while (true) {
        var ib: i32 = 0;
        unsafe {
            ib = isymBase;
        }
        if (ib == 0) {
            break;
        }
        var proc_ptr: i32 = 0;
        var fdpv: i32 = 0;
        var wl: i32 = 0;
        var pdv: i32 = 0;
        unsafe {
            proc_ptr = proc_desc + pdi;
            fdpv = *fdp;
            wl = want_line;
            pdv = proc_desc;
        }
        f("1", ib, proc_ptr + fdpv, str_base);
        if ((wl != 0) && (fdpv != 0)) {
            var cur_line: c_long = proc_ptr as c_long;
            var line_ptr: ptr c_char = null;
            var line_end: ptr c_char = null;
            unsafe {
                line_ptr = lines + (proc_ptr as usize);
                line_end = (p() as ptr c_char);
            }
            var shv: i32 = 0;
            unsafe {
                shv = sym_hdr;
            }
            f("2", shv);
            var cont: bool = false;
            unsafe {
                cont = line_ptr < line_end;
            }
            while (cont) {
                var delta: i32 = 0;
                unsafe {
                    delta = *line_ptr as i32;
                }
                if (delta != 0) {
                    unsafe {
                        line_ptr = line_ptr + 1;
                    }
                } else {
                    unsafe {
                        delta = (line_ptr[1 as usize] as i32) ^ 32768;
                    }
                }
                f("3", cur_line, delta);
                unsafe {
                    cont = line_ptr < line_end;
                }
            }
        }
    }
}
