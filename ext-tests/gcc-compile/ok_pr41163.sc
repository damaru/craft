// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41163.c
// tags: portable c89
// c-note: parse_options is a declaration-only extern "C" fn. The
// c-note: self-referential initializer { &options } is sequenced: the
// c-note: element starts null and is set to &options[0] in unsafe.
struct option {
    value: ptr void
}
extern "C" {
    fn parse_options(o: ptr option) -> void;
}
fn cmd_grep() -> void {
    var options: [1]option = [option { value: null }];
    unsafe {
        options[0].value = (&options[0]) as ptr void;
    }
    parse_options((&options[0]) as ptr option);
}
