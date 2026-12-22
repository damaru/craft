// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020314-1.c
// tags: portable c89
// c-note: the forward typedef is reordered: socket becomes an empty
// c-note: struct socket_s defined first; tux_req_struct is the struct,
// c-note: aliased by the type Req. The fields named private and
// c-note: error are renamed priv and error_v. The repeat: goto loop becomes a while (true) loop with
// c-note: a done flag (continue on goto repeat); switch becomes match
// c-note: on ret + 11 (case -11 is pattern 0, avoiding negative-pattern
// c-note: warnings); the do-while (0) is dropped. ret is uninitialised
// c-note: in C and zero-initialised here. The three helpers are extern
// c-note: "C" declarations.
struct socket_s {
}
struct tux_req_struct {
    sock: ptr socket_s,
    usermode: c_char,
    userbuf: ptr c_char,
    userlen: c_uint,
    error_v: c_char,
    priv: ptr void
}
type Req = tux_req_struct;
extern "C" {
    fn add_output_space_event(req: ptr Req, sock: ptr socket_s) -> i32;
    fn del_tux_atom(req: ptr Req) -> void;
    fn add_req_to_workqueue(req: ptr Req) -> void;
}
fn user_send_buffer(req: ptr Req, cachemiss: i32) -> void {
    var ret: i32 = 0;
    var done: bool = false;
    while (!done) {
        match (ret + 11) {
            0 => {
                var sockp: ptr socket_s = null;
                unsafe {
                    sockp = (*req).sock;
                }
                if (add_output_space_event(req, sockp) != 0) {
                    del_tux_atom(req);
                } else {
                    done = true;
                }
            }
            default => {
                add_req_to_workqueue(req);
                done = true;
            }
        }
    }
}
