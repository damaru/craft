// apps/dynamic_app.sc: dynamic-config app layer (pragma(dynamic)).
// Reads a JSON config into Dyn, iterates its route list with dynamic indexing
// and operators, and registers statically typed handlers through the same
// Router API as static apps. 100% safe SafeC (no unsafe, no foreign calls).
pragma(dynamic);
include(std/dyn.sc);
include(std/str.sc);
use io = include(std/io.sc);
use text = include(std/str.sc);
use json = include(std/json.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use router = include("router.sc");

fn dyn_info(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    var m: Dyn = Dyn.map();
    Dyn.set(^m, Dyn.str_copy("dynamic"), Dyn.from_bool(true));
    Dyn.set(^m, Dyn.str_copy("method"), Dyn.str_copy(req.method.as_str()));
    Dyn.set(^m, Dyn.str_copy("path"), Dyn.str_copy(req.path.as_str()));
    Dyn.set(^m, Dyn.str_copy("query"), Dyn.str_copy(req.query.as_str()));
    const out: text.String = json.stringify(m);
    return resp.Response.json(200, out.as_str());
}

fn dyn_echo(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    const parsed = json.parse_str(req.body.as_str()) or else (e) {
        const _ = e;
        return resp.Response.json(400, "{\"error\":\"invalid json\"}");
    };
    const out: text.String = json.stringify(parsed);
    return resp.Response.json(200, out.as_str());
}

pub fn register(r: ^router.Router, config_path: str) -> Result(void, router.RouteErr) {
    if config_path.len == 0 { return Ok(); }
    const raw: text.String = match io.read_file(config_path) {
        Ok(s) => { s }
        Err(_) => { return Err(router.RouteErr { kind: router.RouteErrKind.InvalidPattern }); }
    };
    var cfg = json.parse_str(raw.as_str()) or else (e) {
        const _ = e;
        return Err(router.RouteErr { kind: router.RouteErrKind.InvalidPattern });
    };
    if !cfg.is_map() {
        return Err(router.RouteErr { kind: router.RouteErrKind.InvalidPattern });
    }
    const routes_key = Dyn.str_copy("routes");
    if !Dyn.has(&cfg, routes_key) { return Ok(); }
    const routes = cfg["routes"];
    if !routes.is_list() {
        return Err(router.RouteErr { kind: router.RouteErrKind.InvalidPattern });
    }
    for entry in routes {
        if !entry.is_map() { continue; }
        const path: str = entry["path"].as_str();
        const method: str = entry["method"].as_str();
        const handler_name: str = entry["handler"].as_str();
        if handler_name == "info" {
            match r.register(method, path, dyn_info) {
                Err(e) => { return Err(e); }
                Ok(_) => { }
            }
        } else if handler_name == "echo" {
            match r.register(method, path, dyn_echo) {
                Err(e) => { return Err(e); }
                Ok(_) => { }
            }
        }
    }
    return Ok();
}
