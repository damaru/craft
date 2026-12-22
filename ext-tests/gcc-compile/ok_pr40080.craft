// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40080.c
// tags: portable c89
// c-note: the dg indirect_calls line is dropped. ff is declared in an
// c-note: extern block. The parameter named fn is reserved and renamed
// c-note: fnv. The K&R xfn type () gets the i32 return the typedef
// c-note: declares. The void* foo global holds the function in C; at
// c-note: item level it is stored as the fn type itself. Bare 0
// c-note: arguments are typed null locals.
type xfn = () -> i32;
struct lpgl {
    next: ptr lpgl
}
struct lpgd {
    first: ptr lpgl
}
extern "C" {
    fn ff(a: ptr void, b: i32) -> ptr void;
}
fn xDP_IF_EnumGroupsInGroup(a: ptr void, b: i32, fnv: xfn) -> void {
    var lpGData: ptr lpgd = null;
    var lpGList: ptr lpgl = null;
    unsafe {
        lpGData = ff(a, b) as ptr lpgd;
    }
    if (lpGData == null) {
        return;
    }
    var first0: ptr lpgl = null;
    unsafe {
        first0 = (*lpGData).first;
    }
    if (first0 == null) {
        return;
    }
    lpGList = first0;
    while (true) {
        if (fnv() == 0) {
            return;
        }
        var nxt: ptr lpgl = null;
        unsafe {
            nxt = (*lpGList).next;
        }
        if (nxt == null) {
            break;
        }
        lpGList = nxt;
    }
}
fn xcbDeletePlayerFromAllGroups() -> i32 {
    var dummy: ptr void = null;
    var fnnull: xfn = null;
    xDP_IF_EnumGroupsInGroup(dummy, 0, fnnull);
    return 1;
}
fn xDP_IF_EnumGroups(fnv: xfn) -> void {
    var dummy: ptr void = null;
    xDP_IF_EnumGroupsInGroup(dummy, 0, fnv);
}
fn xDP_IF_DestroyPlayer() -> void {
    xDP_IF_EnumGroups(xcbDeletePlayerFromAllGroups);
}
var foo: () -> void = xDP_IF_DestroyPlayer;
