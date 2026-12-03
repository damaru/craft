// err_error_runtime.sc: error() outside compile-time code is a diagnostic.
fn main() -> void {
    error("boom");
}
