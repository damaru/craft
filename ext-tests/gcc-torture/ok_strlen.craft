// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strlen.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strlen call becomes the plain extern strlen
// c-note: already used. The hello-world literal becomes a const
// c_char array; x is a var global read/incremented inside
// c-note: unsafe, with x++ sequenced before the strlen call;
// c-note: ptr[i] stores are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
var x_g: i32 = 6;
fn main_test() -> void {
    var strv: [8]c_char = [0, ..];
    var ptr: ptr c_char = null;
    unsafe {
        var foo: ptr const c_char = (&helloworld[0]) as ptr const c_char;
        var xi: i32 = x_g;
        x_g = x_g + 1;
        if (strlen(foo) != (11 as usize)) { abort(); }
        if (strlen(foo + 4) != (7 as usize)) { abort(); }
        if (strlen(foo + ((xi & 7) as usize)) != (5 as usize)) { abort(); }
        if (x_g != 7) { abort(); }
        ptr = (&strv[0]) as ptr c_char;
        ptr[0] = 'n' as c_char; ptr[1] = 't' as c_char; ptr[2] = 's' as c_char; ptr[3] = 0 as c_char;
        if (strlen(ptr) == (0 as usize)) { abort(); }
        ptr[0] = 'n' as c_char; ptr[1] = 't' as c_char; ptr[2] = 's' as c_char; ptr[3] = 0 as c_char;
        if (strlen(ptr) < (1 as usize)) { abort(); }
        ptr[0] = 'n' as c_char; ptr[1] = 't' as c_char; ptr[2] = 's' as c_char; ptr[3] = 0 as c_char;
        if (strlen(ptr) <= (0 as usize)) { abort(); }
        ptr[0] = 'n' as c_char; ptr[1] = 't' as c_char; ptr[2] = 's' as c_char; ptr[3] = 0 as c_char;
        if (strlen(ptr + 3) != (0 as usize)) { abort(); }
        ptr[0] = 'n' as c_char; ptr[1] = 't' as c_char; ptr[2] = 's' as c_char; ptr[3] = 0 as c_char;
        if (strlen(ptr + 3) > (0 as usize)) { abort(); }
        ptr[0] = 'n' as c_char; ptr[1] = 't' as c_char; ptr[2] = 's' as c_char; ptr[3] = 0 as c_char;
        if (strlen((&strv[0]) as ptr const c_char + 3) >= (1 as usize)) { abort(); }
        if (strlen(foo) != (11 as usize)) { abort(); }
    }
}
