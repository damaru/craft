// source: refs/zig/test/errors/non_void_error_union_payload_ignored
// tags: portable zig
// skip: if/while on an error union discarding its non-void payload is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
