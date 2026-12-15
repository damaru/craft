use meta = include(std/meta.sc);
use derive = include(std/derive.sc);

struct Header {
    magic: u32,
    len: u32,
    flags: u16,
    kind: u8,
}

meta.static_assert(sizeof(Header) <= 16, "Header grew past 16 bytes");

derive.derive_eq(Header);

comptime fn field_count(T: type) -> usize {
    return meta.fields_of(T).len;
}

const N: usize = field_count(Header);

comptime fn must(cond: expr) -> stmt {
    const msg = meta.concat(
        "check failed: ", meta.text_of(cond),
        " (line ", meta.to_text(line()), ", column ", meta.to_text(meta.column()), ")"
    );
    return quote {
        if !($cond) {
            trap($msg);
        }
    };
}

fn main() -> i32 {
    const a = Header { magic: 7, len: 4, flags: 0, kind: 1 };
    const b = Header { magic: 7, len: 4, flags: 0, kind: 1 };
    must(a == b);
    must(N == 4);
    return 0;
}
