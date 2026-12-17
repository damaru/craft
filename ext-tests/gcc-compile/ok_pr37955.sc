// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37955.c
// tags: portable c89
// c-note: the anonymous enum is named conn_state_t and its member
// c-note: is qualified. The static table is a var global; writes
// c-note: to it are inside unsafe.
enum conn_state_t { NotConnected = 0 }
struct AEP_CONNECTION_ENTRY {
    conn_state: conn_state_t,
    conn_hndl: c_uint,
}
var aep_app_conn_table: [256]AEP_CONNECTION_ENTRY = [AEP_CONNECTION_ENTRY {}, ..];
fn aep_mod_exp() -> void {
    for (var count: i32 = 0; count < 256; count += 1) {
        unsafe {
            aep_app_conn_table[count as usize].conn_state = conn_state_t.NotConnected;
            aep_app_conn_table[count as usize].conn_hndl = 0;
        }
    }
}
