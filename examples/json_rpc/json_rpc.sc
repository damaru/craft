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
    const req = map{
        "jsonrpc": "2.0",
        "id": id,
        "method": method,
        "params": params,
    };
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

    const n: i64 = cfg["retries"].as_i64();
    cfg["retries"] = n + 1;
    var limits = cfg["limits"];
    limits["last_retries"] = n;
    io.write_file("config.json", json.stringify(cfg).as_bytes()) or else (e) {
        io.eprintln("cannot write config.json");
        return 2;
    };

    const params = map{
        "host": cfg["host"],
        "retries": n + 1,
        "tags": list["ping", "v1"],
    };
    const endpoint = cfg["endpoint"];            // a named Dyn handle, not a temporary (Q140, Q196)
    const url: str = endpoint.as_str();          // borrows endpoint; valid while it is reachable

    match rpc_call(url, 1, "status.ping", params) {
        Option.Some(res) => {
            if !Dyn.has(&res, Dyn.str_copy("error")) || res["error"].is_null() {
                const ok_v = res["result"];
                io.println(ok_v.as_str());
                return 0;
            }
            const err_v = res["error"];
            const msg_v = err_v["message"];
            io.eprintln(msg_v.as_str());
            return 1;
        }
        Option.None => {
            io.eprintln("rpc failed");
            return 1;
        }
    }
}
