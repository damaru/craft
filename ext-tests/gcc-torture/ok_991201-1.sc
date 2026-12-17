// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991201-1.c
// tags: portable c89 needs-libc
// c-note: the file-scope pointer initializer &a_con cannot borrow the var
// c-note: global a_con at item level (E401), so vc_cons[0].d is set in main
// c-note: inside unsafe; bar is defined before reset_palette (the extern
// c-note: forward declaration is dropped); k++ stores are sequenced as
// c-note: store then k += 1.
struct vc_data { space: c_ulong, vc_palette: [48]c_uchar }
struct vc { d: ptr vc_data }
var a_con: vc_data = vc_data { space: 0, vc_palette: [0, ..] };
var vc_cons: [63]vc = [vc { d: null }, ..];
var default_red: [16]i32 = [0, ..];
var default_grn: [16]i32 = [0, ..];
var default_blu: [16]i32 = [0, ..];
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn bar(k: i32) -> void {
    if (k != 16 * 3) {
        abort();
    }
}
fn reset_palette(currcons: i32) -> void {
    var j: i32 = 0;
    var k: i32 = 0;
    for (var jj: i32 = 0; jj < 16; jj += 1) {
        j = jj;
        unsafe {
            var dp: ptr vc_data = vc_cons[currcons].d;
            (*dp).vc_palette[k] = default_red[j] as c_uchar;
            k += 1;
            (*dp).vc_palette[k] = default_grn[j] as c_uchar;
            k += 1;
            (*dp).vc_palette[k] = default_blu[j] as c_uchar;
            k += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        vc_cons[0].d = (&a_con) as ptr vc_data;
    }
    reset_palette(0);
    exit(0);
    return 0;
}
