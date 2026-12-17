// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920928-4.c
// tags: portable c89
// c-note: the typedef chains are folded to the c_* types and [N]c_uchar
// c-note: array types (unsigned32 is unsigned long, signed32 is long;
// c-note: the unused error_status_t, bitset and other scalar typedefs
// c-note: are dropped). The anonymous in-struct union and its named
// c-note: member struct are named tagged_u and named_i. Each
// c-note: IDL_offset_vec entry written in C as ((unsigned char*)
// c-note: &field - (unsigned char*)0) is folded to the field offset it
// c-note: denotes for this layout; sizeof entries stay sizeof(type).
struct uuid_t {
    time_low: c_ulong,
    time_mid: c_ushort,
    time_hi_and_version: c_ushort,
    clock_seq_hi_and_reserved: c_uchar,
    clock_seq_low: c_uchar,
    node: [6]c_uchar
}
struct sec_timeval_t {
    sec: c_long,
    usec: c_long
}
struct sec_rgy_cursor_t {
    source: uuid_t,
    handle: c_long,
    valid: c_ulong
}
struct sec_rgy_unix_passwd_t {
    name: [1025]c_uchar,
    passwd: [16]c_uchar,
    uid: c_long,
    gid: c_long,
    oid: c_long,
    gecos: [292]c_uchar,
    homedir: [257]c_uchar,
    shell: [257]c_uchar
}
struct sec_rgy_unix_group_t {
    name: [1025]c_uchar,
    gid: c_long,
    members: [10250]c_uchar
}
struct rs_cache_data_t {
    site_id: uuid_t,
    person_dtm: c_long,
    group_dtm: c_long,
    org_dtm: c_long
}
enum rs_unix_query_t {
    rs_unix_query_name,
    rs_unix_query_unix_num,
    rs_unix_query_none
}
struct named_i {
    name_len: c_long,
    name: [1025]c_uchar
}
union tagged_u {
    name: named_i,
    unix_num: c_long
}
struct rs_unix_query_key_t {
    query: rs_unix_query_t,
    tagged_union: tagged_u
}
var IDL_offset_vec: [18]c_ulong = [0, sizeof(sec_rgy_unix_group_t) as c_ulong, 0, 1032, 1040, sizeof(rs_cache_data_t) as c_ulong, 0, 8, 10, sizeof(sec_rgy_unix_passwd_t) as c_ulong, 12, 13, 14, 24, 32, sizeof(named_i) as c_ulong, 0, 8];
