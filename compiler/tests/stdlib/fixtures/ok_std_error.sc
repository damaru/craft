// q: Q93 Q126
// std/error (p11/p14): the errno wrappers and Errno.message for the three
// C99 codes and an unknown one; no allocation and no strerror.
use err = include(std/error.sc);
use c = cinclude("string.h");

fn streq(a: str, b: str) -> bool {
    return unsafe { c.strcmp(a, b) == 0 };
}

fn main() -> i32 {
    err.set_errno(0);
    if err.errno() != 0 { return 1; }
    if !streq(err.Errno.current().message(), "no error") { return 2; }
    err.set_errno(33);
    if err.Errno.current().code != 33 { return 3; }
    if !streq(err.Errno.current().message(), "domain error") { return 4; }
    err.set_errno(34);
    if !streq(err.Errno.current().message(), "result out of range") { return 5; }
    err.set_errno(84);
    if !streq(err.Errno.current().message(), "illegal byte sequence") { return 6; }
    err.set_errno(404);
    if err.errno() != 404 { return 7; }
    if !streq(err.Errno.current().message(), "system error") { return 8; }
    err.set_errno(0);
    if err.errno() != 0 { return 9; }
    return 0;
}
