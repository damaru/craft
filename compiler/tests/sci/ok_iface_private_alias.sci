(sci 3)
(@unit
  (unit "ok_iface_private_alias.sc" (src "d86b456f9664babcc685d05d90800b0b5b5223b237b42fe8497813bd0e64a388") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (hidden Int alias)
  (hidden Count alias)
  (hidden helper fn)
  (fn pub make_int (generics) (params (param v (prim i32))) (ret (name "ok_iface_private_alias.sc" Int)) (flags))
  (fn pub add (generics) (params (param a (name "ok_iface_private_alias.sc" Count)) (param b (name "ok_iface_private_alias.sc" Count))) (ret (name "ok_iface_private_alias.sc" Count)) (flags))
  (hidden-export Int alias (sig (prim i32)) (cname "__safec_ct_5b00a8e2a8bf7017_Int"))
  (hidden-export Count alias (sig (name "ok_iface_private_alias.sc" Int)) (cname "__safec_ct_beceeb306b690abf_Count"))
)
(@cexports
  (cexport make_int fn "sc_U22ok_iface_private_aliasU2scF8make_int" pub)
  (cexport add fn "sc_U22ok_iface_private_aliasU2scF3add" pub)
  (cexport Int alias "__safec_ct_5b00a8e2a8bf7017_Int" hidden)
  (cexport Count alias "__safec_ct_beceeb306b690abf_Count" hidden)
)
(@laws
  (prelude-sha256 "00372d74fba766fc99b2311e3df059bac0cd15aba9370421eebdd96827b47047")
)
(@inline
  (fn "ok_iface_private_alias.sc" make_int (body (block (stmts (return (local (local v)))) (tail _))))
  (fn "ok_iface_private_alias.sc" add (body (block (stmts (return (binary 1 (local (local a)) (local (local b))))) (tail _))))
)
