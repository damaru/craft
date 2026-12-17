// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43987.c
// tags: portable c89 needs-libc gcc-ext
// c-note: FILE (void *) is renamed Filep and struct globals T becomes
// c-note: Globals; the may_alias attribute is dropped; sizeof(void *)
// c-note: is 8 so B has 2048 bytes; casts of &B to ptr Globals and the
// c-note: (void *)-1 sentinel are built inside unsafe.
type Filep = ptr void;
struct Globals { c: i32, l: ptr Filep }
var b: [2048]c_char = [0, ..];
extern "C" {
    fn abort() -> void;
}
fn add_input_file(file: Filep) -> void {
    unsafe {
        var bp: ptr Globals = ((&b[0]) as ptr c_char) as ptr Globals;
        var lp: ptr Filep = (*bp).l;
        *lp = file;
    }
}
fn main() -> i32 {
    var x: Filep = null;
    var sent: Filep = null;
    unsafe {
        sent = ((0 - 1) as usize) as ptr void;
        var bp: ptr Globals = ((&b[0]) as ptr c_char) as ptr Globals;
        (*bp).l = (&x) as ptr Filep;
    }
    add_input_file(sent);
    unsafe {
        var bp2: ptr Globals = ((&b[0]) as ptr c_char) as ptr Globals;
        var lp2: ptr Filep = (*bp2).l;
        if (*lp2 != sent) {
            abort();
        }
    }
    return 0;
}
