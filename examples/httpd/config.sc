// config.sc: CLI flags + JSON config with bounded validation.
// 100% safe SafeC (std/json and Dyn are the only dynamic surface).
use text = include(std/str.sc);
use os = include(std/os.sc);
use io = include(std/io.sc);
use json = include(std/json.sc);
include(std/dyn.sc);
include(std/str.sc);
use limits = include("http/limits.sc");
use u = include("http/util.sc");

pub struct Config {
    pub bind_host: text.String,
    pub port: u16,
    pub root: text.String,
    pub limits: limits.Limits,
    pub tls_cert: text.String,
    pub tls_key: text.String,
    pub alpn: text.String,
    pub h2: bool,
    pub h3: bool,
    pub max_requests: u64,
    pub shutdown_after_ms: u64,
    pub log_requests: bool,
    pub config_file: text.String,
}

pub struct ConfigErr {
    pub msg: text.String,
}

pub fn ConfigErr.message(self: &ConfigErr) -> str {
    return self.msg.as_str();
}

fn err(msg: str) -> ConfigErr {
    return ConfigErr { msg: text.String.from_str(msg) };
}

pub fn Config.defaults() -> Config {
    return Config {
        bind_host: text.String.from_str("127.0.0.1"),
        port: 8080,
        root: text.String.from_str("."),
        limits: limits.Limits.defaults(),
        tls_cert: text.String.new(),
        tls_key: text.String.new(),
        alpn: text.String.from_str("http/1.1"),
        h2: false,
        h3: false,
        max_requests: 0,
        shutdown_after_ms: 0,
        log_requests: false,
        config_file: text.String.new(),
    };
}

pub fn usage() -> text.String {
    var out: text.String = text.String.new();
    out.push_str("usage: httpd [OPTIONS]\n");
    out.push_str("  --bind ADDR          bind address (default 127.0.0.1)\n");
    out.push_str("  --port N             TCP port (0 selects an ephemeral port)\n");
    out.push_str("  --root DIR           static file root (default .)\n");
    out.push_str("  --workers N          worker task count (default 4)\n");
    out.push_str("  --config FILE        JSON config file\n");
    out.push_str("  --max-body N         max request body bytes\n");
    out.push_str("  --max-connections N  max concurrent connections\n");
    out.push_str("  --timeout MS         per-connection/read/write timeout\n");
    out.push_str("  --request-timeout MS per-request scope timeout\n");
    out.push_str("  --max-requests N     shut down after N requests (0 = unlimited)\n");
    out.push_str("  --shutdown-after MS  shut down after MS milliseconds (0 = off)\n");
    out.push_str("  --tls-cert FILE      TLS certificate chain (PEM)\n");
    out.push_str("  --tls-key FILE       TLS private key (PEM)\n");
    out.push_str("  --alpn LIST          ALPN protocols, comma separated (default http/1.1)\n");
    out.push_str("  --h2                 enable HTTP/2 (ALPN h2 or h2c prior knowledge)\n");
    out.push_str("  --h3                 enable HTTP/3 (capability-gated variant)\n");
    out.push_str("  --log                log requests to stderr\n");
    out.push_str("  --help               show this help\n");
    return out;
}


fn parse_port(s: str) -> Result(u16, ConfigErr) {
    const v: u64 = match u.parse_u64(s) {
        Some(x) => { x }
        None => { return Err(err("invalid port")); }
    };
    if v > 65535 { return Err(err("port out of range")); }
    return Ok(v as u16);
}

fn parse_usize(s: str, name: str) -> Result(usize, ConfigErr) {
    const v: u64 = match u.parse_u64(s) {
        Some(x) => { x }
        None => { return Err(err("invalid numeric option")); }
    };
    const _ = name;
    return Ok(v as usize);
}

fn apply_pair(cfg: ^Config, key: str, val: str) -> Result(void, ConfigErr) {
    if key == "--bind" {
        cfg.bind_host = text.String.from_str(val);
        return Ok();
    }
    if key == "--port" {
        cfg.port = parse_port(val) or else (e) { return Err(e); };
        return Ok();
    }
    if key == "--root" {
        cfg.root = text.String.from_str(val);
        return Ok();
    }
    if key == "--config" {
        cfg.config_file = text.String.from_str(val);
        return Ok();
    }
    if key == "--workers" {
        const n: usize = parse_usize(val, key) or else (e) { return Err(e); };
        if n == 0 || n > 256 { return Err(err("workers out of range")); }
        cfg.limits.workers = n;
        return Ok();
    }
    if key == "--max-body" {
        cfg.limits.max_body_bytes = parse_usize(val, key) or else (e) { return Err(e); };
        return Ok();
    }
    if key == "--max-connections" {
        cfg.limits.max_connections = parse_usize(val, key) or else (e) { return Err(e); };
        return Ok();
    }
    if key == "--timeout" {
        const n: u64 = match u.parse_u64(val) { Some(x) => { x } None => { return Err(err("invalid timeout")); } };
        cfg.limits.read_timeout_ms = n;
        cfg.limits.write_timeout_ms = n;
        cfg.limits.idle_timeout_ms = n;
        return Ok();
    }
    if key == "--request-timeout" {
        cfg.limits.request_timeout_ms = match u.parse_u64(val) { Some(x) => { x } None => { return Err(err("invalid timeout")); } };
        return Ok();
    }
    if key == "--max-requests" {
        cfg.max_requests = match u.parse_u64(val) { Some(x) => { x } None => { return Err(err("invalid max-requests")); } };
        return Ok();
    }
    if key == "--shutdown-after" {
        cfg.shutdown_after_ms = match u.parse_u64(val) { Some(x) => { x } None => { return Err(err("invalid shutdown-after")); } };
        return Ok();
    }
    if key == "--tls-cert" {
        cfg.tls_cert = text.String.from_str(val);
        return Ok();
    }
    if key == "--tls-key" {
        cfg.tls_key = text.String.from_str(val);
        return Ok();
    }
    if key == "--alpn" {
        cfg.alpn = text.String.from_str(val);
        return Ok();
    }
    return Err(err("unknown option"));
}

fn dyn_get_str(cfg: &Dyn, key: str) -> Option(text.String) {
    const k: Dyn = Dyn.str_copy(key);
    if !Dyn.has(cfg, k) { return None; }
    const v: Dyn = Dyn.get(cfg, k);
    return match v.try_as_str() {
        Some(s) => { Some(text.String.from_str(s)) }
        None => { None }
    };
}

fn dyn_get_i64(cfg: &Dyn, key: str) -> Option(i64) {
    const k: Dyn = Dyn.str_copy(key);
    if !Dyn.has(cfg, k) { return None; }
    const v: Dyn = Dyn.get(cfg, k);
    return v.try_as_i64();
}

fn dyn_get_bool(cfg: &Dyn, key: str) -> Option(bool) {
    const k: Dyn = Dyn.str_copy(key);
    if !Dyn.has(cfg, k) { return None; }
    const v: Dyn = Dyn.get(cfg, k);
    return v.try_as_bool();
}

fn apply_json(cfg: ^Config, root: &Dyn) -> Result(void, ConfigErr) {
    match dyn_get_str(root, "bind") {
        Some(s) => { cfg.bind_host = s; }
        None => { }
    }
    match dyn_get_i64(root, "port") {
        Some(v) => {
            if v < 0 || v > 65535 { return Err(err("config: port out of range")); }
            cfg.port = v as u16;
        }
        None => { }
    }
    match dyn_get_str(root, "root") {
        Some(s) => { cfg.root = s; }
        None => { }
    }
    match dyn_get_i64(root, "workers") {
        Some(v) => {
            if v <= 0 || v > 256 { return Err(err("config: workers out of range")); }
            cfg.limits.workers = v as usize;
        }
        None => { }
    }
    match dyn_get_i64(root, "max_body") {
        Some(v) => {
            if v < 0 { return Err(err("config: max_body out of range")); }
            cfg.limits.max_body_bytes = v as usize;
        }
        None => { }
    }
    match dyn_get_i64(root, "max_connections") {
        Some(v) => {
            if v < 0 { return Err(err("config: max_connections out of range")); }
            cfg.limits.max_connections = v as usize;
        }
        None => { }
    }
    match dyn_get_i64(root, "read_timeout_ms") {
        Some(v) => {
            if v < 0 { return Err(err("config: read_timeout_ms out of range")); }
            cfg.limits.read_timeout_ms = v as u64;
        }
        None => { }
    }
    match dyn_get_i64(root, "write_timeout_ms") {
        Some(v) => {
            if v < 0 { return Err(err("config: write_timeout_ms out of range")); }
            cfg.limits.write_timeout_ms = v as u64;
        }
        None => { }
    }
    match dyn_get_i64(root, "request_timeout_ms") {
        Some(v) => {
            if v < 0 { return Err(err("config: request_timeout_ms out of range")); }
            cfg.limits.request_timeout_ms = v as u64;
        }
        None => { }
    }
    match dyn_get_i64(root, "max_requests") {
        Some(v) => {
            if v < 0 { return Err(err("config: max_requests out of range")); }
            cfg.max_requests = v as u64;
        }
        None => { }
    }
    match dyn_get_i64(root, "shutdown_after_ms") {
        Some(v) => {
            if v < 0 { return Err(err("config: shutdown_after_ms out of range")); }
            cfg.shutdown_after_ms = v as u64;
        }
        None => { }
    }
    match dyn_get_str(root, "tls_cert") {
        Some(s) => { cfg.tls_cert = s; }
        None => { }
    }
    match dyn_get_str(root, "tls_key") {
        Some(s) => { cfg.tls_key = s; }
        None => { }
    }
    match dyn_get_str(root, "alpn") {
        Some(s) => { cfg.alpn = s; }
        None => { }
    }
    match dyn_get_bool(root, "h2") {
        Some(b) => { cfg.h2 = b; }
        None => { }
    }
    match dyn_get_bool(root, "h3") {
        Some(b) => { cfg.h3 = b; }
        None => { }
    }
    match dyn_get_bool(root, "log") {
        Some(b) => { cfg.log_requests = b; }
        None => { }
    }
    return Ok();
}

fn load_config_file(cfg: ^Config) -> Result(void, ConfigErr) {
    if cfg.config_file.len() == 0 { return Ok(); }
    const raw: text.String = match io.read_file(cfg.config_file.as_str()) {
        Ok(s) => { s }
        Err(_) => { return Err(err("cannot read config file")); }
    };
    const parsed: Dyn = match json.parse_str(raw.as_str()) {
        Ok(d) => { d }
        Err(_) => { return Err(err("config file is not valid JSON")); }
    };
    if !parsed.is_map() {
        return Err(err("config root must be a JSON object"));
    }
    return apply_json(cfg, &parsed);
}

pub fn parse_args() -> Result(Config, ConfigErr) {
    var cfg: Config = Config.defaults();
    const args: os.Args = os.args();
    var i: usize = 1;
    while i < args.len() {
        const a: str = match args.get(i) {
            Some(s) => { s }
            None => { break; }
        };
        if a == "--help" || a == "-h" {
            return Err(err("help"));
        }
        if a == "--log" {
            cfg.log_requests = true;
            i = i + 1;
            continue;
        }
        if a == "--h2" {
            cfg.h2 = true;
            i = i + 1;
            continue;
        }
        if a == "--h3" {
            cfg.h3 = true;
            i = i + 1;
            continue;
        }
        // Support --key=value and --key value.
        var key: str = a;
        var val: str = "";
        var have_val: bool = false;
        var eq: usize = a.len;
        var k: usize = 0;
        while k < a.len {
            if a[k] == 61 { eq = k; break; }
            k = k + 1;
        }
        if eq < a.len {
            key = a[0..eq];
            val = a[eq + 1..a.len];
            have_val = true;
        }
        if u.str_starts_with(key, "--") {
            if !have_val {
                if i + 1 >= args.len() {
                    return Err(err("missing value for option"));
                }
                i = i + 1;
                val = match args.get(i) {
                    Some(s) => { s }
                    None => { return Err(err("missing value for option")); }
                };
            }
            match apply_pair(^cfg, key, val) {
                Err(e) => { return Err(e); }
                Ok(_) => { }
            }
            i = i + 1;
            continue;
        }
        return Err(err("unexpected argument"));
    }
    match load_config_file(^cfg) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    return Ok(cfg);
}
