// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41634.c
// tags: portable c89 needs-libc
// c-note: dg stack-size line dropped. The static local outbuffer is
// c-note: lifted to a file-scope const str. _xgetw and foo are
// c-note: declaration-only extern "C" fns. Uninitialised locals are
// c-note: zero-initialised. j++ in the test body is sequenced.
const outbuffer: str = "0,1,2,3,4,5,6,7,8,9\r\n\r\nA,B,C,D,E\r\nX,Y,Z";
extern "C" {
    fn _xgetw() -> i32;
    fn foo(p: ptr c_char) -> i32;
}
fn test_readmode(ascii_mode: i32) -> void {
    var buffer: [1280]c_char = [0, ..];
    var i: i32 = 0;
    var j: i32 = 0;
    var ao: i32 = 0;
    var fp: c_uint = 0;
    foo((&buffer[0]) as ptr c_char);
    for (i = 0; i < 6; i += 1) {
        var k: usize = ((fp - (3 as c_uint) + (i as c_uint)) as usize);
        var chv: i32 = outbuffer[k] as i32;
        var cond: bool = (ao == 0) || (chv != ('\r' as i32));
        if (cond) {
            var bv: c_char = outbuffer[k] as c_char;
            unsafe {
                buffer[j as usize] = bv;
            }
            j += 1;
        }
    }
    _xgetw();
}
