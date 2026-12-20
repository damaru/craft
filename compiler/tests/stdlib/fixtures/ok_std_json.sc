// Runtime coverage for the P2 std/json surface: parser options, errors,
// stringification (compact/pretty), try_stringify and write_into.
use j = include(std/json.sc);
use d = include(std/dyn.sc);
use text = include(std/str.sc);
use io = cinclude("stdio.h");

fn noop(args: []d.Dyn) -> d.Dyn { const _ = args; return d.Dyn.nil(); }

fn kind_of(s: str) -> i32 {
    match j.parse_str(s) {
        Ok(v) => { return v.tag() as i32; }
        Err(e) => { return 100 + (e.kind as i32); }
    }
}

fn kind_with(s: str, o: j.ParseOpts) -> i32 {
    match j.parse_str_with(s, o) {
        Ok(_) => { return 0; }
        Err(e) => { return e.kind as i32; }
    }
}

fn err_note(tag: str, s: str) -> void {
    match j.parse_str(s) {
        Ok(_) => { unsafe { io.printf("%s=ok\n", tag); } }
        Err(e) => { unsafe { io.printf("%s=%d:%zu:%u:%u\n", tag, e.kind as i32, e.offset, e.line, e.col); } }
    }
}

fn main() -> i32 {
    match j.parse_str("{\"b\":true,\"a\":[1,-2,3.5,null,\"x\"],\"c\":false,\"b\":0}") {
        Err(_) => { return 1; }
        Ok(v) => {
            const n: usize = v.len();
            const has_a: bool = v.has(d.Dyn.str_copy("a"));
            const bv: i64 = v.get(d.Dyn.str_copy("b")).as_i64();
            const cv: bool = v.get(d.Dyn.str_copy("c")).as_bool();
            const a: d.Dyn = v.get(d.Dyn.str_copy("a"));
            var first_key: str = "";
            match v.keys().at(d.Dyn.from(0 as i64)) {
                Some(k) => { first_key = k.as_str(); }
                None => { return 2; }
            }
            unsafe {
                io.printf("obj=%zu %d %lld %d %lld %s\n", n, has_a as i32, bv as c_longlong, cv as i32, a.len() as c_longlong, first_key);
                io.printf("compact=%s\n", j.stringify(v).as_str());
                io.printf("pretty=[%s]\n", j.stringify_pretty(v, 2).as_str());
            }
        }
    }
    match j.parse_str("\"a\\n\\u0041\\u00e9\\uD83D\\uDE00\"") {
        Ok(v) => { unsafe { io.printf("str=%zu\n", v.as_str().len); } }
        Err(_) => { return 3; }
    }
    unsafe {
        io.printf("tags=%d %d %d %d %d %d\n", kind_of("true"), kind_of("false"), kind_of("null"),
                  kind_of("[]"), kind_of("{}"), kind_of("42"));
        io.printf("nums=%d %d %d %d %d\n", kind_of("-0"), kind_of("1e2"), kind_of("1.5"),
                  kind_of("-2.5E-1"), kind_of("\"\\u0000\""));
        io.printf("write=%d %d %d %d %d\n",
                  (j.stringify(d.Dyn.from_i64(0)).as_str() == "0") as i32,
                  (j.stringify(d.Dyn.from_f64(-0.0)).as_str() == "-0.0") as i32,
                  (j.stringify(d.Dyn.from_f64(1.0)).as_str() == "1.0") as i32,
                  (j.stringify(d.Dyn.from_f64(1e-7)).as_str() == "1e-7") as i32,
                  (j.stringify(d.Dyn.from_f64(1e21)).as_str() == "1e21") as i32);
        io.printf("strwrite=%s\n", j.stringify(d.Dyn.str_copy("a\"\\\n")).as_str());
    }
    const def: j.ParseOpts = j.default_opts();
    const err: j.ParseOpts = j.ParseOpts { max_depth: 2, int_overflow: j.IntOverflow.Error };
    const def0: j.ParseOpts = j.ParseOpts { max_depth: 0, int_overflow: j.IntOverflow.Float };
    unsafe {
        io.printf("default=%u %d\n", def.max_depth as c_uint, (def.int_overflow == j.IntOverflow.Float) as i32);
        io.printf("opts=%d %d %d\n", kind_with("184467440737095516160000", err),
                  kind_with("[1]", err), kind_with("[[[1]]]", err));
        io.printf("depth0=%d %d\n", kind_with("[1]", def0), kind_with("[[1]]", def0));
        err_note("eof", "");
        err_note("wseof", "  ");
        err_note("trail", "1 2");
        err_note("trailnl", "{\"a\":\n 1} 2");
        err_note("comma", "[1,]");
        err_note("escape", "\"\\q\"");
        err_note("hi_sur", "\"\\uD800\"");
        err_note("lo_sur", "\"\\uDC00\"");
        err_note("zero", "01");
        err_note("plus", "+1");
        err_note("dot", ".5");
        err_note("badutf8", "\"\xFF\"");
    }
    const bytes: [2]u8 = [91, 93];
    match j.parse(bytes[..]) { Ok(_) => { unsafe { io.printf("bytes=ok\n"); } } Err(_) => { return 4; } }
    match j.parse_with(bytes[..], def) { Ok(_) => { } Err(_) => { return 5; } }

    var obj: d.Dyn = d.Dyn.map();
    obj.set(d.Dyn.str_copy("k"), d.Dyn.from(5 as i64));
    var out: text.String = text.String.new();
    out.push_str("pre:");
    match j.write_into(obj, ^out) {
        Ok(_) => { unsafe { io.printf("into=%s\n", out.as_str()); } }
        Err(_) => { return 6; }
    }
    match j.try_stringify(d.Dyn.from_fn(noop)) {
        Err(e) => { unsafe { io.printf("trierr=%d %zu %u %u\n", e.kind as i32, e.offset, e.line, e.col); } }
        Ok(_) => { return 7; }
    }
    var cyc: d.Dyn = d.Dyn.list();
    cyc.push(cyc);
    match j.try_stringify(cyc) {
        Err(e) => { unsafe { io.printf("cycle=%d\n", e.kind as i32); } }
        Ok(_) => { return 8; }
    }
    return 0;
}
