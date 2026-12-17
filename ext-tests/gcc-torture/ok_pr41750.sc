// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41750.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals hash/link_info/abfd are renamed hash_g etc.;
// c-note: __attribute__((noinline,noclone)) is dropped. Field
// c-note: accesses through pointer parameters (copied to var
// c-note: locals, E003) and global accesses are in unsafe; main
// c-note: builds the global pointers in unsafe and compares locals.
extern "C" {
    fn abort() -> void;
}
struct bfd_link_hash_table {
    hash: i32
}
struct foo_link_hash_table {
    root: bfd_link_hash_table,
    dynobj: ptr i32,
    sgot: ptr i32
}
struct foo_link_info {
    hash: ptr foo_link_hash_table
}
fn foo_create_got_section(abfd: ptr i32, info: ptr foo_link_info) -> i32 {
    var ip2: ptr foo_link_info = info;
    unsafe {
        (*((*ip2).hash)).sgot = abfd;
    }
    return 1;
}
fn get_got(abfd: ptr i32, info: ptr foo_link_info, hash: ptr foo_link_hash_table) -> ptr i32 {
    var hp: ptr foo_link_hash_table = hash;
    var got: ptr i32 = null;
    var dynobj: ptr i32 = null;
    unsafe {
        got = (*hp).sgot;
    }
    if (got == null) {
        unsafe {
            dynobj = (*hp).dynobj;
            if (dynobj == null) {
                (*hp).dynobj = abfd;
                dynobj = abfd;
            }
        }
        if (foo_create_got_section(dynobj, info) == 0) {
            return null;
        }
        unsafe {
            got = (*hp).sgot;
        }
    }
    return got;
}
fn elf64_ia64_check_relocs(abfd: ptr i32, info: ptr foo_link_info) -> ptr i32 {
    var ip3: ptr foo_link_info = info;
    var hp2: ptr foo_link_hash_table = null;
    unsafe {
        hp2 = (*ip3).hash;
    }
    return get_got(abfd, info, hp2);
}
var link_info_g: foo_link_info = foo_link_info { hash: null };
var hash_g: foo_link_hash_table = foo_link_hash_table { root: bfd_link_hash_table { hash: 0 }, dynobj: null, sgot: null };
var abfd_g: i32 = 0;
fn main() -> i32 {
    var ap: ptr i32 = null;
    var lp: ptr foo_link_info = null;
    var rp: ptr i32 = null;
    unsafe {
        link_info_g.hash = (&hash_g) as ptr foo_link_hash_table;
        ap = (&abfd_g) as ptr i32;
        lp = (&link_info_g) as ptr foo_link_info;
        rp = elf64_ia64_check_relocs(ap, lp);
    }
    if (rp != ap) {
        abort();
    }
    return 0;
}
