// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030224-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((packed)) is dropped (layout is not measured here);
// c-note: typedef anonymous struct jint16_t becomes struct Jint16; struct node
// c-note: renamed Node because SafeC types and values share one namespace and
// c-note: the global variable is named node; node is const (never written)
// c-note: so its item-level address can be taken without unsafe; compound
// c-note: literals become struct literals; pointer field read is in unsafe.
struct Jint16 {
    v16: c_short,
}
struct Node {
    magic: Jint16,
    nodetype: Jint16,
    totlen: i32,
}
const node: Node = Node { magic: Jint16 { v16: 0 }, nodetype: Jint16 { v16: 0 }, totlen: 0 };
var node_p: ptr Node = (&node) as ptr Node;
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    unsafe {
        var marker: Node = Node {
            magic: Jint16 { v16: 0x1985 as c_short },
            nodetype: Jint16 { v16: 0x2003 as c_short },
            totlen: (*node_p).totlen,
        };
        if ((marker.magic.v16 as i32) != 0x1985) {
            abort();
        }
        if ((marker.nodetype.v16 as i32) != 0x2003) {
            abort();
        }
        return 0;
    }
}
