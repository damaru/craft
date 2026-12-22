// source: refs/c-testsuite/tests/single-exec/00214.c
// flags: --lint unreachable_code=allow
// tags: portable c89
// review: ok
// run: okay
// run: okay
// c-note: __builtin_expect(!!(x), 0) is just the bool x; the do-while(0)
// idioms become their single bodies; the statement expression in bla is
// hoisted, its if(0) arm is dead and the value __ret is discarded; sizeof
// takes a type, so sizeof(__ret) is sizeof(i32); the size_t typedef is
// usize; the pointer cast (void *)_brk_end is brkEnd as ptr void; !r is
// r == null; the two & and ~ are kept apart by parentheses
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
var brkStart: usize = 0;
var brkEnd: usize = 0;
fn extendBrk(size: usize, align: usize) -> ptr void { unsafe {
    var mask: usize = align - 1;
    var ret: ptr void = null;
    if (brkStart == 0) {
        var r1: c_int = printf("wrong1\n");
    }
    brkEnd = ((brkEnd + mask) & (~mask));
    ret = brkEnd as ptr void;
    brkEnd += size;
    return ret;
} }
fn get_args(a: i32, b: i32) -> void { unsafe {
    if (a != 1) {
        var r2: c_int = printf("wrong2\n");
    } else {
        var r3: c_int = printf("okay\n");
    }
} }
fn bla() -> void { unsafe {
    var ret: i32 = 42;
    if (false) {
        if (ret != 0) {
            var r4: c_int = printf("wrong3\n");
        }
        var x: i32 = (ret != 0) as i32;
    }
    get_args((ret != 0) as i32, sizeof(i32) as i32);
} }
fn chk(addr: c_ulong, limit: c_ulong, size: c_ulong) -> bool {
    var ret: bool = false;
    if (false) {
        ret = (addr > (limit - size));
    }
    return ret;
}
fn main() -> i32 { unsafe {
    var res: ptr void = null;
    brkStart = 1024;
    brkEnd = 1024;
    res = extendBrk(4096, 16);
    if (res == null) {
        var r5: c_int = printf("wrong4\n");
    } else {
        var r6: c_int = printf("okay\n");
    }
    bla();
    return 0;
} }