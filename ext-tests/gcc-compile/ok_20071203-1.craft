// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071203-1.c
// tags: portable c89
// c-note: user->username pointer formation and the username[0] == '~'
// c-note: test are inside unsafe. The assignment in the while
// c-note: condition while ((ch = *d++) != '\0') is sequenced as read,
// c-note: step d, then test ch == 0 as the loop exit, with a c-note:
// c-note: here the exit test is if (ch == 0) break after the step.
struct User {
    username: [10]c_char
}
fn auth_set_username(user: ptr User) -> void {
    var d: ptr c_char = null;
    var ch: c_char = 0;
    var tilde: bool = false;
    unsafe {
        d = (&((*user).username[0 as usize])) as ptr c_char;
        tilde = ((*user).username[0 as usize] == ('~' as c_char));
    }
    if (tilde) {
        unsafe {
            d = d + 1;
        }
    }
    while (true) {
        unsafe {
            ch = *d;
            d = d + 1;
        }
        if (ch == (0 as c_char)) {
            break;
        }
    }
}
