// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-10.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; exercises the GCC
// c-note: internal diagnostic formats: quoting directives
// c-note: (%< ... %>), colour directives (%r/%R), %@, and the
// c-note: warned-about unterminated/unmatched/nested forms, across
// c-note: diag/cdiag/tdiag/cxxdiag/dump. SafeC has no GCC
// c-note: attributes, no ## token pasting (FORMAT(kind) is resolved
// c-note: by hand) and no format checking, so the five functions
// c-note: become bodiless variadic extern "C" fns and every call is
// c-note: kept, the warned-about forms type-checking as written.
// c-note: The dummy typedef types are named structs (tree is
// c-note: ptr tree_node, the forward-declared union; gimple,
// c-note: cgraph_node and diagnostic_event_id_t are empty structs
// c-note: kept by name); "" arguments become
// c-note: raw_ptr(estr) as ptr const c_char with estr bound per
// c-note: function, and 1.0 stays an f64 literal. The global
// c-note: __gcc_host_wide_int__ typedef is kept as a type alias.
// c-note: main is added (compile-only C file, no main).
extern "C" {
    fn diag(fmt: ptr const c_char, ...) -> c_int;
    fn cdiag(fmt: ptr const c_char, ...) -> c_int;
    fn tdiag(fmt: ptr const c_char, ...) -> c_int;
    fn cxxdiag(fmt: ptr const c_char, ...) -> c_int;
    fn dump(fmt: ptr const c_char, ...) -> c_int;
}
type __gcc_host_wide_int__ = c_longlong;
type tree = ptr tree_node;
struct gimple {
    x: i32,
}
struct cgraph_node {
    x: i32,
}
struct diagnostic_event_id_t {
    x: i32,
}
union tree_node {
    x: i32,
}
fn test_diag(t: ptr tree_node, gc: ptr gimple, event_id_ptr: ptr diagnostic_event_id_t) -> void {
    var estr: str = "";
    var r0: c_int = diag("%<");
    var r1: c_int = diag("%>");
    var r2: c_int = diag("%<foo%<bar%>%>");
    var r3: c_int = diag("%G", gc);
    var r4: c_int = diag("%K", t);
    var r5: c_int = diag("%@", event_id_ptr);
    var r6: c_int = diag("%R");
    var r7: c_int = diag("%r", raw_ptr(estr) as ptr const c_char);
    var r8: c_int = diag("%r%r", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r9: c_int = diag("%r%R", raw_ptr(estr) as ptr const c_char);
    var r10: c_int = diag("%r%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r11: c_int = diag("%r%R%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r12: c_int = diag("%<%R%>");
    var r13: c_int = diag("%<%r%>", raw_ptr(estr) as ptr const c_char);
    var r14: c_int = diag("%<%r%R%>", raw_ptr(estr) as ptr const c_char);
    return;
}
fn test_cdiag(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    var r15: c_int = cdiag("%<");
    var r16: c_int = cdiag("%>");
    var r17: c_int = cdiag("%<foo%<bar%>%>");
    var r18: c_int = cdiag("%D", t);
    var r19: c_int = cdiag("%E", t);
    var r20: c_int = cdiag("%F", t);
    var r21: c_int = cdiag("%G", gc);
    var r22: c_int = cdiag("%K", t);
    var r23: c_int = cdiag("%R");
    var r24: c_int = cdiag("%r", raw_ptr(estr) as ptr const c_char);
    var r25: c_int = cdiag("%r%r", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r26: c_int = cdiag("%r%R", raw_ptr(estr) as ptr const c_char);
    var r27: c_int = cdiag("%r%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r28: c_int = cdiag("%r%R%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r29: c_int = cdiag("%T", t);
    var r30: c_int = cdiag("%V", t);
    var r31: c_int = cdiag("%<%D%>", t);
    var r32: c_int = cdiag("%<%E%>", t);
    var r33: c_int = cdiag("%<%F%>", t);
    var r34: c_int = cdiag("%<%G%>", gc);
    var r35: c_int = cdiag("%<%K%>", t);
    var r36: c_int = cdiag("%<%R%>");
    var r37: c_int = cdiag("%<%r%>", raw_ptr(estr) as ptr const c_char);
    var r38: c_int = cdiag("%<%r%R%>", raw_ptr(estr) as ptr const c_char);
    var r39: c_int = cdiag("%<%T%>", t);
    var r40: c_int = cdiag("%<%V%>", t);
    var r41: c_int = cdiag("%<%qD%>", t);
    var r42: c_int = cdiag("%<%qE%>", t);
    var r43: c_int = cdiag("%<%qT%>", t);
    return;
}
fn test_tdiag(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    var r44: c_int = tdiag("%<");
    var r45: c_int = tdiag("%>");
    var r46: c_int = tdiag("%<foo%<bar%>%>");
    var r47: c_int = tdiag("%D", t);
    var r48: c_int = tdiag("%E", t);
    var r49: c_int = tdiag("%G", gc);
    var r50: c_int = tdiag("%K", t);
    var r51: c_int = tdiag("%R");
    var r52: c_int = tdiag("%r", raw_ptr(estr) as ptr const c_char);
    var r53: c_int = tdiag("%r%r", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r54: c_int = tdiag("%r%R", raw_ptr(estr) as ptr const c_char);
    var r55: c_int = tdiag("%r%R", raw_ptr(estr) as ptr const c_char);
    var r56: c_int = tdiag("%r%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r57: c_int = tdiag("%r%R%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r58: c_int = tdiag("%T", t);
    var r59: c_int = tdiag("%<%D%>", t);
    var r60: c_int = tdiag("%<%E%>", t);
    var r61: c_int = tdiag("%<%G%>", gc);
    var r62: c_int = tdiag("%<%K%>", t);
    var r63: c_int = tdiag("%<%R%>");
    var r64: c_int = tdiag("%<%r%>", raw_ptr(estr) as ptr const c_char);
    var r65: c_int = tdiag("%<%r%R%>", raw_ptr(estr) as ptr const c_char);
    var r66: c_int = tdiag("%<%T%>", t);
    var r67: c_int = tdiag("%<%qD%>", t);
    var r68: c_int = tdiag("%<%qE%>", t);
    var r69: c_int = tdiag("%<%qT%>", t);
    return;
}
fn test_cxxdiag(t: ptr tree_node, gc: ptr gimple) -> void {
    var estr: str = "";
    var r70: c_int = cxxdiag("%A", t);
    var r71: c_int = cxxdiag("%D", t);
    var r72: c_int = cxxdiag("%E", t);
    var r73: c_int = cxxdiag("%F", t);
    var r74: c_int = cxxdiag("%G", gc);
    var r75: c_int = cxxdiag("%K", t);
    var r76: c_int = cxxdiag("%R");
    var r77: c_int = cxxdiag("%r", raw_ptr(estr) as ptr const c_char);
    var r78: c_int = cxxdiag("%r%r", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r79: c_int = cxxdiag("%r%R", raw_ptr(estr) as ptr const c_char);
    var r80: c_int = cxxdiag("%r%R", raw_ptr(estr) as ptr const c_char);
    var r81: c_int = cxxdiag("%r%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r82: c_int = cxxdiag("%r%R%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r83: c_int = cxxdiag("%S", t);
    var r84: c_int = cxxdiag("%T", t);
    var r85: c_int = cxxdiag("%V", t);
    var r86: c_int = cxxdiag("%X", t);
    var r87: c_int = cxxdiag("%<%A%>", t);
    var r88: c_int = cxxdiag("%<%D%>", t);
    var r89: c_int = cxxdiag("%<%E%>", t);
    var r90: c_int = cxxdiag("%<%F%>", t);
    var r91: c_int = cxxdiag("%<%R%>");
    var r92: c_int = cxxdiag("%<%r%R%>", raw_ptr(estr) as ptr const c_char);
    var r93: c_int = cxxdiag("%<%S%>", t);
    var r94: c_int = cxxdiag("%<%T%>", t);
    var r95: c_int = cxxdiag("%<%V%>", t);
    var r96: c_int = cxxdiag("%<%X%>", t);
    return;
}
fn test_dump(t: ptr tree_node, stmt: ptr gimple, node: ptr cgraph_node) -> void {
    var estr: str = "";
    var r97: c_int = dump("%<");
    var r98: c_int = dump("%>");
    var r99: c_int = dump("%<foo%<bar%>%>");
    var r100: c_int = dump("%R");
    var r101: c_int = dump("%r", raw_ptr(estr) as ptr const c_char);
    var r102: c_int = dump("%r%r", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r103: c_int = dump("%r%R", raw_ptr(estr) as ptr const c_char);
    var r104: c_int = dump("%r%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r105: c_int = dump("%r%R%r%R", raw_ptr(estr) as ptr const c_char, raw_ptr(estr) as ptr const c_char);
    var r106: c_int = dump("%<%R%>");
    var r107: c_int = dump("%<%r%>", raw_ptr(estr) as ptr const c_char);
    var r108: c_int = dump("%<%r%R%>", raw_ptr(estr) as ptr const c_char);
    var r109: c_int = dump("%E", stmt);
    var r110: c_int = dump("%T", t);
    var r111: c_int = dump("%G", stmt);
    var r112: c_int = dump("%C", node);
    var r113: c_int = dump("%f", 1.0);
    var r114: c_int = dump("%4.2f", 1.0);
    return;
}
fn main() -> i32 {
    return 0;
}
