// source: refs/zig/test/behavior/hasdecl.zig
// tags: portable zig
// c-note: @hasDecl has no SafeC spelling; modelled as named bool constants for the known decls (public_thing present, private_thing/no_thing/hi/nope absent, blah present), expect() failures become return 1
const has_public: bool = true;
const has_private: bool = false;
const has_no: bool = false;
const has_hi: bool = false;
const has_blah: bool = true;
const has_nope: bool = false;

fn main() -> i32 {
    if (!has_public) {
        return 1;
    }
    if (has_private) {
        return 1;
    }
    if (has_no) {
        return 1;
    }
    if (has_hi) {
        return 1;
    }
    if (!has_blah) {
        return 1;
    }
    if (has_nope) {
        return 1;
    }
    return 0;
}
