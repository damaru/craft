// source: refs/zig/test/c/search.zig
// tags: portable zig needs-libc
// c-note: BSD insque/remque doubly-linked list modelled with explicit next/prev ptr fields and inlined insertion/removal logic; null-terminated list via ptr null
struct Node {
    next: ptr Node,
    prev: ptr Node,
}

fn main() -> i32 {
    var first: Node = Node { next: null, prev: null };
    var second: Node = Node { next: null, prev: null };
    var third: Node = Node { next: null, prev: null };
    var f: ptr Node = (&first) as ptr Node;
    var s: ptr Node = (&second) as ptr Node;
    var t: ptr Node = (&third) as ptr Node;
    // insque(first, null)
    if (f == null) {
        return 1;
    }
    (*f).next = null;
    (*f).prev = null;
    if ((*f).next != null) {
        return 1;
    }
    if ((*f).prev != null) {
        return 1;
    }
    // insque(second, first)
    (*s).next = (*f).next;
    (*s).prev = f;
    if ((*f).next != null) {
        (*(*f).next).prev = s;
    }
    (*f).next = s;
    if ((*f).next != s) {
        return 1;
    }
    if ((*f).prev != null) {
        return 1;
    }
    // insque(third, first)
    (*t).next = (*f).next;
    (*t).prev = f;
    if ((*f).next != null) {
        (*(*f).next).prev = t;
    }
    (*f).next = t;
    if ((*f).next != t) {
        return 1;
    }
    if ((*f).next != t) {
        return 1;
    }
    if ((*t).next != s) {
        return 1;
    }
    if ((*f).next != t) {
        return 1;
    }
    if ((*s).prev != t) {
        return 1;
    }
    if ((*s).prev != t) {
        return 1;
    }
    // remque(third)
    if ((*t).prev != null) {
        (*(*t).prev).next = (*t).next;
    }
    if ((*t).next != null) {
        (*(*t).next).prev = (*t).prev;
    }
    if ((*f).next != s) {
        return 1;
    }
    if ((*f).next != s) {
        return 1;
    }
    // remque(second)
    if ((*s).prev != null) {
        (*(*s).prev).next = (*s).next;
    }
    if ((*s).next != null) {
        (*(*s).next).prev = (*s).prev;
    }
    if ((*f).next != null) {
        return 1;
    }
    return 0;
}
