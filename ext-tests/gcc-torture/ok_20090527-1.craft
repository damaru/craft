// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090527-1.c
// tags: portable c89 needs-libc
// c-note: switch becomes match; field access through the ptr parameter uses a
// c-note: local copy inside unsafe.
enum unit_position { POSITION_ASIS, POSITION_UNSPECIFIED }
enum unit_status { STATUS_UNKNOWN, STATUS_UNSPECIFIED }
struct unit_flags { position: unit_position, status: unit_status }
extern "C" {
    fn abort() -> void;
}
fn new_unit(flags: ptr unit_flags) -> void {
    var fp: ptr unit_flags = flags;
    unsafe {
        if ((*fp).status == unit_status.STATUS_UNSPECIFIED) {
            (*fp).status = unit_status.STATUS_UNKNOWN;
        }
        if ((*fp).position == unit_position.POSITION_UNSPECIFIED) {
            (*fp).position = unit_position.POSITION_ASIS;
        }
        match ((*fp).status) {
            unit_status.STATUS_UNKNOWN => { }
            default => { abort(); }
        }
    }
    return;
}
fn main() -> i32 {
    var f: unit_flags = unit_flags { position: unit_position.POSITION_UNSPECIFIED, status: unit_status.STATUS_UNSPECIFIED };
    new_unit((&f) as ptr unit_flags);
    return 0;
}
