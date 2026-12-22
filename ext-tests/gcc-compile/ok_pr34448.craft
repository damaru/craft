// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34448.c
// tags: portable c89 gcc-ext
// c-note: the field ptr is renamed ptrf and the parameter type is renamed
// c-note: typev (both reserved). asn1_wrap is variadic in C but every call
// c-note: passes exactly one chunk_t, so it is declared with that single
// c-note: argument. The address of ASN1_group_oid_str cannot be in the
// c-note: ASN1_group_oid item initializer, so the chunk is filled (ptr =
// c-note: the string bytes, len = sizeof = 1) inside unsafe in
// c-note: build_attributes before use. groups is a defined var global.
// c-note: linked_list_t is an incomplete type spelled as an empty struct.
struct chunk_s { ptrf: ptr c_uchar, len: c_ulong }
type chunk_t = chunk_s;
struct linked_list_s { }
type linked_list_t = linked_list_s;
extern "C" {
    fn asn1_wrap(c: chunk_s) -> chunk_s;
    fn ietfAttr_list_encode(list: ptr linked_list_t) -> chunk_s;
}
var groups: ptr linked_list_t = null;
var ASN1_group_oid_str: [1]c_uchar = [6];
var ASN1_group_oid: chunk_s = chunk_s { ptrf: null, len: 0 };
fn build_attribute_type(typev: chunk_s, content: chunk_s) -> chunk_s {
    return typev;
}
fn build_attributes() -> chunk_s {
    var oid: chunk_s = chunk_s { ptrf: null, len: 0 };
    var gp: ptr linked_list_t = null;
    unsafe {
        ASN1_group_oid.ptrf = (&ASN1_group_oid_str[0]) as ptr c_uchar;
        ASN1_group_oid.len = 1;
        oid = ASN1_group_oid;
        gp = groups;
    }
    return asn1_wrap(build_attribute_type(oid, ietfAttr_list_encode(gp)));
}
fn build_attr_cert() -> void {
    asn1_wrap(build_attributes());
}
