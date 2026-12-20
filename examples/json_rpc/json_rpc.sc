pragma(dynamic);

// json_rpc.sc: a JSON-RPC client written as a dynamic file (spec/dyn.md §3, Q101).
// Untyped bindings and parameters are Dyn; list[...] and map{...} are Dyn literals;
// literals in Dyn positions are boxed with Dyn.from. Typed bindings stay static.
// http_client.sc is an example-local module, not part of libsafec:
//   pub fn post(url: str, body: []u8) -> Result(String, HttpErr)

use io   = include(std/io.sc);
use json = include(std/json.sc);
use http = include("http_client.sc");
// pragma(dynamic) does not auto-import Dyn (spec/lib/dyn.md: a dynamic file
// imports it like any file), so Dyn and String are imported explicitly.
include(std/dyn.sc);
include(std/str.sc);

// Errors are turned into None with r.ok() (spec/errors.md §2, Q126), so `?` stays on Option.
fn rpc_call(url: str, id: i64, method: str, params: Dyn) -> Option(Dyn) {
    var req: Dyn = Dyn.map();
    Dyn.set(^req, Dyn.str_copy("jsonrpc"), Dyn.str_copy("2.0"));
    Dyn.set(^req, Dyn.str_copy("id"), Dyn.from_i64(id));
    Dyn.set(^req, Dyn.str_copy("method"), Dyn.str_copy(method));
    Dyn.set(^req, Dyn.str_copy("params"), params);
    const body: String = json.stringify(req);
    const resp: String = http.post(url, body.as_bytes()).ok()?;
    return json.parse(resp.as_bytes()).ok();
}

fn main() -> i32 {
    const raw: String = io.read_file("config.json") or else (e) {
        io.eprintln("cannot read config.json");
        return 2;
    };
    var cfg = json.parse(raw.as_bytes()) or else (e) {
        io.eprintln("config.json is not valid JSON");
        return 2;
    };

    const k_retries = Dyn.str_copy("retries");
    const k_limits = Dyn.str_copy("limits");
    const k_last_retries = Dyn.str_copy("last_retries");
    const k_host = Dyn.str_copy("host");
    const k_endpoint = Dyn.str_copy("endpoint");

    const n: i64 = Dyn.get(&cfg, k_retries).as_i64();
    Dyn.set(^cfg, k_retries, Dyn.from_i64(n + 1));
    var limits = Dyn.get(&cfg, k_limits);
    Dyn.set(^limits, k_last_retries, Dyn.from_i64(n));
    io.write_file("config.json", json.stringify(cfg).as_bytes()) or else (e) {
        io.eprintln("cannot write config.json");
        return 2;
    };

    var tags: Dyn = Dyn.list();
    tags.push(Dyn.str_copy("ping"));
    tags.push(Dyn.str_copy("v1"));
    var params: Dyn = Dyn.map();
    Dyn.set(^params, Dyn.str_copy("host"), Dyn.get(&cfg, k_host));
    Dyn.set(^params, Dyn.str_copy("retries"), Dyn.from_i64(n + 1));
    Dyn.set(^params, Dyn.str_copy("tags"), tags);
    const endpoint = Dyn.get(&cfg, k_endpoint);  // a named Dyn handle, not a temporary (Q140, Q196)
    const url: str = endpoint.as_str();          // borrows endpoint; valid while it is reachable

    match rpc_call(url, 1, "status.ping", params) {
        Option.Some(res) => {
            const k_error = Dyn.str_copy("error");
            if !Dyn.has(&res, k_error) || Dyn.get(&res, k_error).is_null() {
                const ok_v = Dyn.get(&res, Dyn.str_copy("result"));
                io.println(ok_v.as_str());
                return 0;
            }
            const err_v = Dyn.get(&res, k_error);
            const msg_v = Dyn.get(&err_v, Dyn.str_copy("message"));
            io.eprintln(msg_v.as_str());
            return 1;
        }
        Option.None => {
            io.eprintln("rpc failed");
            return 1;
        }
    }
}
