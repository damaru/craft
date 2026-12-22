// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52306.c
// tags: portable c89
// c-note: the prototypes become extern "C" declarations; xmlMalloc
// c-note: is declared returning ptr void (the C long return is cast
// c-note: at the call site). Bare 0 pointer arguments become typed
// c-note: null locals (TI-24). Pointer field accesses and the
// c-note: malloc cast are inside unsafe; the C while loop has no
// c-note: node advance and is translated as written.
struct xmlNs {
    prefix: ptr const c_uchar
}
struct xmlNode {
    name: ptr const c_uchar,
    ns: ptr xmlNs,
    nsDef: ptr xmlNs
}
struct xsltTemplate {
    name: ptr const c_uchar,
    inheritedNsNr: i32,
    inheritedNs: ptr void
}
extern "C" {
    fn xsltNewTemplate() -> ptr xsltTemplate;
    fn xsltGetQNameURI(p: ptr ptr c_uchar) -> void;
    fn xmlMalloc(n: c_ulong) -> ptr void;
    fn xsltGenericDebug() -> void;
    fn xmlStrEqual(a: ptr const c_uchar, b: ptr const c_uchar) -> i32;
}
fn xsltGetInheritedNsList(template: ptr xsltTemplate, node: ptr xmlNode) -> void {
    var cur: ptr xmlNs = null;
    var ret: ptr ptr xmlNs = null;
    var nbns: i32 = 0;
    var maxns: i32 = 10;
    var i: i32 = 0;
    var nul: ptr const c_uchar = null;
    unsafe {
        if ((template == null) || ((*template).inheritedNsNr != 0) || ((*template).inheritedNs != null)) {
            return;
        }
    }
    while (node != null) {
        unsafe {
            cur = (*node).nsDef;
            ret = (xmlMalloc(((maxns + 1) as c_ulong) * (sizeof(ptr xmlNs) as c_ulong))) as ptr ptr xmlNs;
        }
        for (i = 0; i < nbns; i += 1) {
            var same: bool = false;
            unsafe {
                same = ((*cur).prefix == (*ret[i as usize]).prefix) || (xmlStrEqual((*cur).prefix, nul) != 0);
            }
            if (same) {
                break;
            }
        }
        if (i >= nbns) {
            if (nbns >= maxns) {
                return;
            }
            unsafe {
                ret[nbns as usize] = cur;
            }
            nbns += 1;
        }
    }
}
fn xsltParseStylesheetTemplate(template: ptr xmlNode) -> void {
    var ret: ptr xsltTemplate = null;
    var prop: ptr c_uchar = null;
    ret = xsltNewTemplate();
    if (ret == null) {
        return;
    }
    xsltGetInheritedNsList(ret, template);
    xsltGenericDebug();
    xsltGetQNameURI((&prop) as ptr ptr c_uchar);
    var nul: ptr const c_uchar = null;
    var nm: ptr const c_uchar = null;
    unsafe {
        nm = (*ret).name;
    }
    var t: i32 = xmlStrEqual(nul, nm);
}
fn xsltParseStylesheetTop(cur: ptr xmlNode) -> void {
    var nul: ptr const c_uchar = null;
    var t: i32 = xmlStrEqual(nul, nul);
    while (cur != null) {
        var nm: ptr const c_uchar = null;
        unsafe {
            nm = (*cur).name;
        }
        if (xmlStrEqual(nm, nul) != 0) {
        } else if (xmlStrEqual(nm, nul) != 0) {
        } else if (xmlStrEqual(nm, nul) != 0) {
            xsltParseStylesheetTemplate(cur);
        }
    }
}
