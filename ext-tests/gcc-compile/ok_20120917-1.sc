// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120917-1.c
// tags: portable c89
// c-note: curl_off_t is spelled c_longlong directly. The ternary for
// c-note: step is sequenced as an if/else. The function falls off the
// c-note: end in C; a return 0 is added.
fn tool_seek_cb(userdata: ptr void, offset: c_longlong, whence: i32) -> i32 {
    var thresh: c_longlong = 2147483646;
    if (offset > thresh) {
        var left: c_longlong = offset;
        while (left != (0 as c_longlong)) {
            var step: c_longlong = 0;
            if (left > thresh) {
                step = 2147483646;
            } else {
                step = left;
            }
            left = left - step;
        }
    }
    return 0;
}
