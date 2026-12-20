// Runtime test for std/errobj: constructors, accessors and Error satisfaction.
use e = include(std/errobj.sc);
use err = include(std/error.sc);

pub fn main() -> i32 {
    const obj = e.ErrObj.new(7, "boom");
    const o: &e.ErrObj = &*obj;
    if o.code() != 7 { return 1; }
    const m: str = o.message();
    if m.len != 4 { return 2; }
    if m[0] != 98 || m[1] != 111 || m[2] != 111 || m[3] != 109 { return 3; }
    if o.file().len != 0 { return 4; }
    if o.line() != 0 { return 5; }

    const low = e.ErrObj.from_errno(2);
    const l: &e.ErrObj = &*low;
    if l.code() != 2 { return 6; }
    if l.message().len == 0 { return 7; }

    const zero = err.Errno { code: 0 };
    const from_e = e.ErrObj.from_error(&zero);
    const fe: &e.ErrObj = &*from_e;
    if fe.code() != 0 { return 8; }
    if fe.message().len != 8 { return 9; }

    const base = e.ErrObj.new(1, "outer");
    const cause = e.ErrObj.new(2, "inner");
    const chained = base.with_cause(cause);
    const ch: &e.ErrObj = &*chained;
    if ch.code() != 1 { return 10; }
    if ch.message().len != 5 { return 11; }
    return 0;
}
