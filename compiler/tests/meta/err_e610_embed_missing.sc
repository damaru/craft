// expect: E610 line 3
use m = include("../../std/meta.sc");
const data = m.embed("does_not_exist_12345.bin");
