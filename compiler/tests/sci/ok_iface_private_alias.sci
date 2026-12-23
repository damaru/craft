(sci 3)
(@unit
  (unit "ok_iface_private_alias.craft" (src "d86b456f9664babcc685d05d90800b0b5b5223b237b42fe8497813bd0e64a388") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (hidden Int alias)
  (hidden Count alias)
  (hidden helper fn)
  (fn pub make_int (generics) (params (param v (prim i32))) (ret (name "ok_iface_private_alias.craft" Int)) (flags))
  (fn pub add (generics) (params (param a (name "ok_iface_private_alias.craft" Count)) (param b (name "ok_iface_private_alias.craft" Count))) (ret (name "ok_iface_private_alias.craft" Count)) (flags))
  (hidden-export Int alias (sig (prim i32)) (cname "__craft_ct_af2afa9fc69599a5_Int"))
  (hidden-export Count alias (sig (name "ok_iface_private_alias.craft" Int)) (cname "__craft_ct_09e5bf4e9358258e_Count"))
)
(@cexports
  (cexport make_int fn "sc_U22ok_iface_private_aliasU5craftF8make_int" pub)
  (cexport add fn "sc_U22ok_iface_private_aliasU5craftF3add" pub)
  (cexport Int alias "__craft_ct_af2afa9fc69599a5_Int" hidden)
  (cexport Count alias "__craft_ct_09e5bf4e9358258e_Count" hidden)
)
(@laws
  (prelude-sha256 "48f4b3f46336e0260adcfa00ffc00f65d5e37bc39e1d31e9ada9a275fb1210ac")
)
(@inline
  (fn "ok_iface_private_alias.craft" make_int (body (block (stmts (return (local (local v)))) (tail _))))
  (fn "ok_iface_private_alias.craft" add (body (block (stmts (return (binary 1 (local (local a)) (local (local b))))) (tail _))))
)
