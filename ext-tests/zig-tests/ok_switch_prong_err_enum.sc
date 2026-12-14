// source: refs/zig/test/behavior/switch_prong_err_enum.zig
// tags: portable zig needs-libc
// c-note: error union switch prong modelled with i32 codes: doThing(17) returns Address payload from readOnce()=1, read_count checked ==1
var read_count: c_ulonglong = 0;
fn readOnce() -> c_ulonglong {
    read_count = read_count + 1;
    return read_count;
}
fn main() -> i32 {
    var form_id: c_ulonglong = 17;
    var payload: c_ulonglong = 0;
    var is_addr: i32 = 0;
    if (form_id == 17) {
        payload = readOnce();
        is_addr = 1;
    }
    if (is_addr == 0) { return 1; }
    if (payload != 1) { return 1; }
    if (read_count != 1) { return 1; }
    return 0;
}
