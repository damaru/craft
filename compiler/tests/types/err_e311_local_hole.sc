// expect: E311 line 11 col 16
// expect: E311 line 12 col 21
// expect: E311 line 13 col 18
// expect: E311 line 14 col 19
// ISS-198: a hole in a local annotation has no source to infer from, so it
// must be E311 at the hole.  It used to stay an unconstrained scheme variable
// that report_vars skipped, and hir_verify_core aborted on the non-ground
// type.  All four shapes are HT_HOLE from the same elaborator: a pointer
// pointee, a function result, a pointer to a slice and a generic argument.
fn main() -> i32 {
    var p: ptr _ = null;
    var f: (i32) -> _ = null;
    var s: ptr([]_) = null;
    var o: Option(_) = Option.None;
    return 0;
}
