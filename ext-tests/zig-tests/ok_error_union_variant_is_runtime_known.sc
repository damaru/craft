// source: refs/zig/test/errors/error_union_variant_is_runtime_known
// tags: portable zig
// c-note: runtime-known error union variant kept as runtime branch on payload/error flag; @compileError probes dropped
fn foo() -> void {
    var runtime_payload: u8 = 0;
    var is_err: bool = false;
    if (is_err) {
        runtime_payload = 1;
    } else {
        runtime_payload = 0;
    }
}

fn bar() -> void {
    var is_err: bool = true;
    var runtime_payload: u8 = 0;
    if (is_err) {
        runtime_payload = 1;
    } else {
        runtime_payload = 0;
    }
    if (runtime_payload != 1) { runtime_payload = 0; }
}
