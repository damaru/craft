// ISS-666 item 2: exported comptime fn using an import alias in its defining unit.
use m = include(std/meta.sc);

pub comptime fn tname(e: expr) -> str(static) {
    return m.type_name(m.type_of(e));
}
