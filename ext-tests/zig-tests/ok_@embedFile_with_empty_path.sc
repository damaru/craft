// source: refs/zig/test/errors/@embedFile_with_empty_path
// tags: portable zig
// skip: @embedFile with empty path is a Zig compile-time error with no SafeC equivalent
fn entry() -> usize {
    return 0;
}
