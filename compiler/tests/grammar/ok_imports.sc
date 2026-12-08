// xfail: ported prototype case; parser gap recorded for the M1c fix batch
pragma(comptime_type_args(true, 2));
include("a.sc");
cinclude("stdio.h");
include(std/vec.sc);
cinclude(sys/types.h);
include(a/b-c.d);
use io = include("std/io.sc");
use cio = cinclude(std/stdio.h);
use v = include(path_const);
use w = include(std/vec.sc);

fn @mk(n: u32) -> u32 { return n; }
mk(3);
io.setup(4);
Vec(u8).make(1);
include(path_const);

const N: u32 = 4;
when (N > 2) { const A: u32 = 1; } else when (N > 1) { const A: u32 = 2; } else { const A: u32 = 3; }
