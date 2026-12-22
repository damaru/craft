// source: refs/zig/test/errors/invalid_switch_expr_result_location_coercion
// tags: portable zig needs-libc
// c-note: 256 does not fit result type u8 in each switch prong kept as explicit range check on the prong values (256 as c_uint fits check before truncating assign); exit(0) on that panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

enum Enum { first, second }

fn check(v: c_uint) -> void {
    if (v > 255) {
        exit(0);
    }
}

fn invalidFirstProng(enum_value: Enum) -> c_uchar {
    check(256);
    var result: c_uchar = 0;
    match (enum_value) {
        Enum.first => {
            result = 0;
        }
        Enum.second => {
            result = 0;
        }
    }
    return result;
}

fn invalidSecondProng(enum_value: Enum) -> c_uchar {
    check(256);
    var result: c_uchar = 0;
    match (enum_value) {
        Enum.first => {
            result = 0;
        }
        Enum.second => {
            result = 0;
        }
    }
    return result;
}

fn invalidElseProng(enum_value: Enum) -> c_uchar {
    check(256);
    var result: c_uchar = 0;
    match (enum_value) {
        Enum.first => {
            result = 0;
        }
        Enum.second => {
            result = 0;
        }
    }
    return result;
}

fn invalidNonExhaustiveProng(enum_value: Enum) -> c_uchar {
    check(256);
    var result: c_uchar = 0;
    match (enum_value) {
        Enum.first => {
            result = 0;
        }
        Enum.second => {
            result = 0;
        }
    }
    return result;
}

fn main() -> i32 {
    var unused: c_uchar = invalidFirstProng(Enum.first);
    return 1;
}
