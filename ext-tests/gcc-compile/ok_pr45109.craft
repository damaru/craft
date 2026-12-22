// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45109.c
// tags: portable c89
// c-note: forward struct declarations are given empty/real definitions
// c-note: here as needed (o_fsm_event_t is only pointed to). The
// c-note: forward declaration of plist_parser_state_start is dropped
// c-note: and the definition ordered first. o_fsm_state's
// c-note: *(o_fsm_state_t*)&dispatch_fcn type-pun is spelled as a
// c-note: struct holding the same function pointer. The fn_t alias is
// c-note: inlined at each use (a named alias cycles through pointers).
struct o_fsm_event_t {
}
struct o_fsm_t {
    dispatch: (ptr o_fsm_t, ptr const o_fsm_event_t) -> void
}
struct o_fsm_state_t {
    dispatch: (ptr o_fsm_t, ptr const o_fsm_event_t) -> void
}
extern "C" {
    fn o_fsm_tran(fsm: ptr o_fsm_t, next_state: o_fsm_state_t) -> o_fsm_state_t;
}
fn plist_parser_state_start(fsm: ptr o_fsm_t, fsm_event: ptr const o_fsm_event_t) -> void {
}
fn o_fsm_state(dispatch_fcn: (ptr o_fsm_t, ptr const o_fsm_event_t) -> void) -> o_fsm_state_t {
    var res: o_fsm_state_t = o_fsm_state_t { dispatch: dispatch_fcn };
    return res;
}
struct _o_plist_parser_t {
    fsm: o_fsm_t
}
type o_plist_parser_t = _o_plist_parser_t;
fn o_plist_deserialize_xml(fin: i32) -> void {
    var parser: o_plist_parser_t = o_plist_parser_t { fsm: o_fsm_t { dispatch: null } };
    o_fsm_tran((&parser.fsm) as ptr o_fsm_t, o_fsm_state(plist_parser_state_start));
}
