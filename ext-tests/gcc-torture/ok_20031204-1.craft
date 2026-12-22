// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031204-1.c
// tags: portable c89 needs-libc
// c-note: typedef unsigned long u32 is renamed u32t (u32 is a primitive
// c-note: type name); pointer subtraction cp-cq casts both to usize inside
// c-note: the single unsafe body; strcpy comes from string.h; the static
// c-note: buffer becomes a local c_char array with the same contents.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
type u32t = c_ulong;
fn in_aton(x: ptr const c_char) -> u32t {
    return 168496141 as u32t;
}
fn root_nfs_parse_addr(var name: ptr c_char) -> u32t {
    var addr: u32t = 0 as u32t;
    var octets: i32 = 0;
    var cp: ptr c_char = null;
    var cq: ptr c_char = null;
    unsafe {
        cp = name;
        cq = name;
        while (octets < 4) {
            while ((*cp) >= ('0' as c_char) && (*cp) <= ('9' as c_char)) {
                cp = cp + 1;
            }
            if (cp == cq || (cp as usize) - (cq as usize) > (3 as usize)) {
                break;
            }
            if ((*cp) == ('.' as c_char) || octets == 3) {
                octets += 1;
            }
            if (octets < 4) {
                cp = cp + 1;
            }
            cq = cp;
        }
        if (octets == 4 && (((*cp) == (':' as c_char)) || ((*cp) == (0 as c_char)))) {
            if ((*cp) == (':' as c_char)) {
                *cp = 0 as c_char;
                cp = cp + 1;
            }
            addr = in_aton(name as ptr const c_char);
            cs.strcpy(name, cp as ptr const c_char);
        } else {
            addr = (0 - 1) as u32t;
        }
        return addr;
    }
}
fn main() -> i32 {
    var buf: [19]c_char = [('1' as c_char), ('0' as c_char), ('.' as c_char), ('1' as c_char), ('1' as c_char), ('.' as c_char), ('1' as c_char), ('2' as c_char), ('.' as c_char), ('1' as c_char), ('3' as c_char), (':' as c_char), ('/' as c_char), ('h' as c_char), ('e' as c_char), ('l' as c_char), ('l' as c_char), ('o' as c_char), (0 as c_char)];
    var result: u32t = root_nfs_parse_addr((&buf[0]) as ptr c_char);
    if (result != (168496141 as u32t)) {
        abort();
    }
    return 0;
}
