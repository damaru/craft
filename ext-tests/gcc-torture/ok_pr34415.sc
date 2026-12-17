// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34415.c
// tags: portable c89 gcc-ext
// c-note: the noinline attribute is dropped. The string literal
// c-note: becomes a local [5]c_char array whose first element is
// c-note: passed as ptr c_char. The uninitialized end pointer is
// c-note: initialized to p (both uses set end before reading it).
// c-note: do { p++ } while (*p == '+') becomes a while (true) loop
// c-note: with an explicit break test; *p reads and p increments
// c-note: are inside unsafe. The ternary uppercase conversion
// c-note: becomes an if expression.
fn foo(var p: ptr const c_char) -> ptr const c_char {
    var endp: ptr const c_char = p;
    var len: i32 = 1;
    while (true) {
        var cv: i32 = 0;
        unsafe {
            cv = (*p) as i32;
        }
        var c2: i32 = if (cv >= ('a' as i32) && cv <= ('z' as i32)) { cv - ('a' as i32) + ('A' as i32) } else { cv };
        if (c2 == ('B' as i32)) {
            endp = p;
        } else if (c2 == ('A' as i32)) {
            endp = p;
            while (true) {
                unsafe {
                    p = p + 1;
                }
                var pv: i32 = 0;
                unsafe {
                    pv = (*p) as i32;
                }
                if (pv != ('+' as i32)) {
                    break;
                }
            }
        } else {
            break;
        }
        unsafe {
            p = p + 1;
        }
        len += 1;
    }
    var last: i32 = 0;
    unsafe {
        last = (*p) as i32;
    }
    if (len > 2 && last == (':' as i32)) {
        p = endp;
    }
    return p;
}
fn main() -> i32 {
    var input: [5]c_char = ['B' as c_char, 'b' as c_char, 'b' as c_char, ':' as c_char, 0];
    var ip: ptr const c_char = (&input[0 as usize]) as ptr const c_char;
    var ip2: ptr const c_char = ip;
    unsafe {
        ip2 = ip2 + 2;
    }
    var res: ptr const c_char = foo(ip);
    var neq: bool = false;
    unsafe {
        neq = res != ip2;
    }
    if (neq) {
        return 1;
    }
    return 0;
}
