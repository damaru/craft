// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120913-1.c
// tags: portable c89
// c-note: slot is formed from &table[0] and e from slot->next with a
// c-note: cast, both inside unsafe. The for loop becomes a while loop
// c-note: testing &e->hash_list != slot each iteration. The function
// c-note: falls off the end in C; a return null is added.
struct list_head {
    next: ptr list_head,
    prev: ptr list_head
}
struct dm_exception {
    hash_list: list_head,
    old_chunk: c_ulonglong,
    new_chunk: c_ulonglong
}
fn dm_lookup_exception(table: ptr list_head, chunk: c_ulonglong) -> ptr dm_exception {
    var slot: ptr list_head = null;
    var e: ptr dm_exception = null;
    unsafe {
        slot = (&table[0]) as ptr list_head;
        e = (*slot).next as ptr dm_exception;
    }
    while (true) {
        var hl_addr: ptr list_head = null;
        unsafe {
            hl_addr = (&(*e).hash_list) as ptr list_head;
        }
        if (hl_addr == slot) {
            break;
        }
        var nc: c_ulonglong = 0;
        unsafe {
            nc = (*e).new_chunk;
        }
        if (chunk <= (nc >> (56 as c_ulonglong))) {
            return e;
        }
    }
    return null;
}
