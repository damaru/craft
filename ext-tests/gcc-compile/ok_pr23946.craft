// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23946.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_memset/__builtin_malloc/__builtin_memcpy become
// c-note: libc calls via cinclude (malloc result cast to ptr c_char
// c-note: inside unsafe). __builtin_free(data) is dropped (TI-20).
// c-note: space_left and the pointer locals are sequenced with
// c-note: temporaries; *c++ walks are explicit increments inside
// c-note: unsafe.
use st = cinclude("string.h");
use sl = cinclude("stdlib.h");
extern "C" {
    fn long2str(s: ptr c_char, k: i32) -> void;
    fn foo() -> i32;
}
fn avi_parse_comments(fd: i32, buf: ptr c_char, var space_left: i32) -> i32 {
    var len: i32 = 0;
    var readlen: i32 = 0;
    var k: i32 = 0;
    var data: ptr c_char = null;
    var c: ptr c_char = null;
    var d: ptr c_char = null;
    if ((fd <= 0) || (buf == null) || (space_left <= 0)) {
        return 0 - 1;
    }
    var bv: ptr void = null;
    unsafe {
        bv = buf as ptr void;
    }
    st.memset(bv, 0, space_left as usize);
    readlen = foo();
    var msz: usize = (readlen as usize) + (1 as usize);
    var mp: ptr void = sl.malloc(msz);
    unsafe {
        data = mp as ptr c_char;
    }
    if (data == null) {
        return 0 - 1;
    }
    c = data;
    space_left -= 1;
    while (len < space_left) {
        var ch: c_char = 0 as c_char;
        unsafe {
            if (c != null) {
                ch = *c;
            }
        }
        if ((c == null) || (ch == (0 as c_char))) {
            break;
        } else if (ch == ('I' as c_char)) {
            unsafe {
                d = c + (4 as usize);
            }
            k = 0;
            var dk: c_char = 0 as c_char;
            unsafe {
                dk = d[k];
            }
            while ((dk != ('\r' as c_char)) && (dk != ('\n' as c_char)) && (dk != (0 as c_char))) {
                k += 1;
                unsafe {
                    dk = d[k];
                }
            }
            if (k >= space_left) {
                return len;
            }
            var dst1: ptr c_char = null;
            var dst1v: ptr void = null;
            var src1v: ptr const void = null;
            unsafe {
                dst1 = buf + (len as usize);
                dst1v = dst1 as ptr void;
                src1v = c as ptr const void;
            }
            st.memcpy(dst1v, src1v, (4 as usize));
            len += 4;
            var dst2: ptr c_char = null;
            unsafe {
                dst2 = buf + (len as usize);
            }
            long2str(dst2, k + 1);
            var dst3: ptr c_char = null;
            var dst3v: ptr void = null;
            var src3v: ptr const void = null;
            unsafe {
                dst3 = buf + (len as usize);
                dst3v = dst3 as ptr void;
                src3v = d as ptr const void;
            }
            st.memcpy(dst3v, src3v, k as usize);
            unsafe {
                var wp: ptr c_char = buf + ((len + k + 1) as usize);
                *wp = 0 as c_char;
            }
            if (((k + 1) & 1) != 0) {
                k += 1;
                unsafe {
                    var wp2: ptr c_char = buf + ((len + k + 1) as usize);
                    *wp2 = 0 as c_char;
                }
            }
            len += k + 1;
            var cc: c_char = 0 as c_char;
            unsafe {
                cc = *c;
            }
            while ((cc != ('\n' as c_char)) && (cc != (0 as c_char))) {
                unsafe {
                    c = c + (1 as usize);
                    cc = *c;
                }
            }
            if (cc != (0 as c_char)) {
                unsafe {
                    c = c + (1 as usize);
                }
            } else {
                break;
            }
        }
    }
    return len;
}
