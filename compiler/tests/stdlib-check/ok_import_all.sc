// Multi-module cross-import smoke test: imports all 38 stdlib modules
// together to verify there are no cross-module coherence (E506) or symbol-name
// collisions.

use m_error    = include(std/error.sc);
use m_encoding = include(std/encoding.sc);
use m_meta    = include(std/meta.sc);
use m_target  = include(std/target.sc);
use m_mem     = include(std/mem.sc);
use m_rw      = include(std/rw.sc);
use m_fmt     = include(std/fmt.sc);
use m_assert  = include(std/assert.sc);
use m_utf8    = include(std/utf8.sc);
use m_cell    = include(std/cell.sc);
use m_slice   = include(std/slice.sc);
use m_hash    = include(std/hash.sc);
use m_num     = include(std/num.sc);
use m_rand    = include(std/rand.sc);
use m_vec     = include(std/vec.sc);
use m_str     = include(std/str.sc);
use m_map     = include(std/map.sc);
use m_arena   = include(std/arena.sc);
use m_errobj  = include(std/errobj.sc);
use m_path    = include(std/path.sc);
use m_atomic  = include(std/atomic.sc);
use m_rc      = include(std/rc.sc);
use m_sync    = include(std/sync.sc);
use m_setjmp  = include(std/setjmp.sc);
use m_math    = include(std/math.sc);
use m_time    = include(std/time.sc);
use m_io      = include(std/io.sc);
use m_os      = include(std/os.sc);
use m_fs      = include(std/fs.sc);
use m_process = include(std/process.sc);
use m_net     = include(std/net.sc);
use m_cli     = include(std/cli.sc);
use m_log     = include(std/log.sc);
use m_test    = include(std/test.sc);
use m_dyn     = include(std/dyn.sc);
use m_json    = include(std/json.sc);
use m_poll    = include(std/poll.sc);
use m_proof   = include(std/proof.sc);

pub fn smoke() -> u64 {
    const d: m_time.Duration = m_time.Duration.from_millis(10);
    const ip: m_net.Ipv4Addr = m_net.Ipv4Addr.localhost();
    const v: m_dyn.Dyn = m_dyn.Dyn.from_i64(42);
    const _ = m_os.pid();
    const _ = m_math.PI;
    const _ = ip.a;
    const _ = v.is_i64();
    const _ = m_poll.POLL_IN;
    const _ = m_proof.ring_name();
    return d.as_millis();
}
