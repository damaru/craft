// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33382.c
// tags: portable c99 needs-cpp needs-libc gcc-ext
// c-note: __SIZE_TYPE__ size_t becomes usize. The flexible array
// c-note: searchconfig[] is widened to [1]ptr c_char. arglist[i].lng in C
// c-note: points at config.searchconfig[0]; that address cannot be an item
// c-note: initializer, so it is set inside unsafe at show_configuration
// c-note: entry. i is uninitialised in C and is spelled 0. The
// c-note: __extension__ statement-expression implementing
// c-note: __builtin_strcmp is concretised to a plain strcmp call: the C
// c-note: condition is !strcmp(arg, arglist lng), so equality returns.
use strm = cinclude("string.h");
struct config_s { disable: i32, searchconfig: [1]ptr c_char }
type config_t = config_s;
struct arglist_s { lng: ptr void }
type arglist_t = arglist_s;
var config: config_t = config_s { disable: 0, searchconfig: [null] };
var arglist: [1]arglist_t = [arglist_s { lng: null }];
const arglistsize: i32 = (sizeof([1]arglist_t) / sizeof(arglist_t)) as i32;
fn show_configuration(arg: ptr c_char) -> void {
    var i: i32 = 0;
    var lngp: ptr const c_char = null;
    var eq: bool = false;
    unsafe {
        arglist[0 as usize].lng = (&config.searchconfig[0 as usize]) as ptr void;
        lngp = arglist[i as usize].lng as ptr const c_char;
        eq = (strm.strcmp(lngp, arg as ptr const c_char) == 0);
    }
    if (eq) { return; }
}
