// main_tls_h2.sc: TLS + HTTP/2 server entry point (OpenSSL + nghttp2).
// 100% safe SafeC; protocol FFI is isolated under ffi/.
use io = include(std/io.sc);
use config = include("config.sc");
use router = include("router.sc");
use server_tls = include("server_tls.sc");
use static_files = include("static_files.sc");
use hello = include("apps/hello.sc");
use api = include("apps/api.sc");
use dynapp = include("apps/dynamic_app.sc");

fn main() -> i32 {
    var cfg: config.Config = match config.parse_args() {
        Ok(c) => { c }
        Err(e) => {
            if e.message() == "help" {
                const u = config.usage();
                io.println(u.as_str());
                return 0;
            }
            io.eprintln(e.message());
            return 2;
        }
    };
    if cfg.h3 {
        io.eprintln("httpd: HTTP/3 variant is unavailable (see PORTING-REPORT.md)");
        return 2;
    }
    var r: router.Router = router.Router.create();
    match hello.register(^r) {
        Err(e) => { io.eprintln(e.describe()); return 1; }
        Ok(_) => { }
    }
    match api.register(^r) {
        Err(e) => { io.eprintln(e.describe()); return 1; }
        Ok(_) => { }
    }
    match static_files.register(^r, cfg.root.as_str(), cfg.limits.max_static_bytes) {
        Err(e) => { io.eprintln(e.describe()); return 1; }
        Ok(_) => { }
    }
    match dynapp.register(^r, cfg.config_file.as_str()) {
        Err(e) => { io.eprintln(e.describe()); return 1; }
        Ok(_) => { }
    }
    const shared: router.SharedRouter = router.SharedRouter.wrap(r);
    return server_tls.serve(&shared, &cfg);
}
