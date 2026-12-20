// Repro: ngtcp2 public API entry points are function-like macros, which
// cinclude does not translate (Q67): E200: module has no item
// 'ngtcp2_conn_server_new'. The underlying *_versioned functions require
// structs (ngtcp2_settings, ngtcp2_callbacks) that cinclude cannot use as
// struct types or construct because they contain function-pointer fields.
use q = cinclude("ngtcp2/ngtcp2.h");
fn main() -> i32 {
    var conn: ptr q.ngtcp2_conn = null;
    const _ = conn;
    unsafe { const _ = q.ngtcp2_conn_server_new(null, null, null, null, 0, null, null, null, null, null, null, null); }
    return 0;
}
