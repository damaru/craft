// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr79210.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat -Wformat-signedness; __attribute__((format(printf,3,4))) dropped (SafeC has none). Token-pasting macros expanded by hand: LPFC_VPORT_ATTR_R(peer_port_login, ...) yields the file-scope variable lpfc_peer_port_login and lpfc_peer_port_login_init calling dev_printk with the stringized "#attr" ("0423 lpfc_peer_port_login attribute cannot be set to %d, allowed range is [0, 1]\n") by adjacent-literal concatenation. The %d/unsigned int mismatch is kept verbatim (checker does not format-check variadics). main added (compile-only file).
extern "C" {
    fn dev_printk(level: ptr const c_char, dev: ptr void, fmt: ptr const c_char, ...) -> c_int;
}
var lpfc_peer_port_login: c_uint = 0;
fn lpfc_peer_port_login_init(vport: ptr void, val: c_uint) -> void {
    var level: str = "3";
    var dev: ptr void = null;
    var fmt: str = "0423 lpfc_peer_port_login attribute cannot be set to %d, allowed range is [0, 1]\n";
    dev_printk(raw_ptr(level) as ptr const c_char, dev, raw_ptr(fmt) as ptr const c_char, val);
}
fn main() -> i32 {
    return 0;
}
