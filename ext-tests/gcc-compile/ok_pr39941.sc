// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39941.c
// tags: portable c89 gcc-ext
// c-note: the dg indirect_calls line is dropped. The noreturn
// c-note: attribute on entry_func is dropped. The extern entry_addr
// c-note: global is a defined var global, null initialised, written
// c-note: and called inside unsafe. stop is declared in an extern block.
type entry_func = () -> void;
var entry_addr: entry_func = null;
extern "C" {
    fn stop() -> void;
}
fn bsd_boot_entry() -> void {
    stop();
}
fn bsd_boot() -> void {
    unsafe {
        entry_addr = bsd_boot_entry;
        entry_addr();
    }
}
