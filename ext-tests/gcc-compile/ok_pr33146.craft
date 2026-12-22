// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33146.c
// tags: portable c89
// c-note: the struct field end is renamed endv. termpass is uninitialised
// c-note: in C; it is spelled null here. The for loop becomes a while loop
// c-note: in unsafe (pass steps by +1); the pointer subtraction
// c-note: termpass - pass is spelled as a c_long subtraction of the cast
// c-note: pointers.
struct jpc_enc_pass_t { endv: i32, term: i32 }
fn foo(numpasses: i32, var pass: ptr jpc_enc_pass_t) -> void {
    var termpass: ptr jpc_enc_pass_t = null;
    unsafe {
        while (pass != termpass) {
            if ((*pass).term == 0) {
                termpass = pass;
                while (((termpass as c_long) - (pass as c_long)) < (numpasses as c_long) && ((*termpass).term == 0)) {
                    termpass = termpass + 1;
                }
                (*pass).endv = (*termpass).endv;
            }
            pass = pass + 1;
        }
    }
}
