// Brotli adapter self-test: round-trip and strict-limit rejection.
// 100% safe SafeC (FFI isolated in ffi/compress_brotli.sc).
use io = include(std/io.sc);
use text = include(std/str.sc);
use br = include("ffi/compress_brotli.sc");

fn main() -> i32 {
    const input: text.String = text.String.from_str("hello brotli brotli brotli brotli");
    const compressed: text.String = match br.compress(input.as_bytes(), 64 * 1024) {
        Ok(c) => { c }
        Err(_) => { return 1; }
    };
    const roundtrip: text.String = match br.decompress(compressed.as_bytes(), 64 * 1024) {
        Ok(d) => { d }
        Err(_) => { return 2; }
    };
    if roundtrip.as_str() != input.as_str() { return 3; }
    match br.compress(input.as_bytes(), 4) {
        Ok(_) => { return 4; }
        Err(_) => { }
    }
    io.println("brotli roundtrip ok");
    return 0;
}
