// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991026-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ annotations are dropped. printf/exit come
// c-note: from cinclude; the extern int errno declaration is dropped
// c-note: (only *__errno_location is used). The octal mode 02 is
// c-note: spelled decimal 2. switch becomes an if chain (negative
// c-note: match patterns are avoided); myname is a c_char array.
use io = cinclude("stdio.h");
use std = cinclude("stdlib.h");
extern "C" {
    fn fork() -> c_int;
    fn strerror(errnum: c_int) -> ptr c_char;
    fn __errno_location() -> ptr i32;
    fn _exit(status: c_int) -> void;
    fn close(fd: c_int) -> c_int;
    fn dup(fd: c_int) -> c_int;
    fn open(path: ptr const c_char, oflag: c_int, ...) -> c_int;
}
var myname: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
fn detach() -> void {
    var pid: c_int = fork();
    if (pid == (-1 as c_int)) {
        var errp: ptr i32 = __errno_location();
        var errv: i32 = 0;
        unsafe {
            errv = *errp;
        }
        var es: ptr c_char = strerror(errv as c_int);
        var nm: ptr const c_char = null;
        unsafe {
            nm = (&myname[0]) as ptr const c_char;
        }
        io.printf("%s: Error: fork - %s\n", nm, es);
        std.exit(255);
    } else if (pid == (0 as c_int)) {
        close(0);
        close(1);
        close(2);
        var fd: c_int = open("/dev/null", 2);
        var fd2: c_int = dup(fd);
        var fd3: c_int = dup(fd2);
        return;
    } else {
        _exit(0);
    }
}
