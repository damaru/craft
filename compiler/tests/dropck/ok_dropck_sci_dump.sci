(sci 3)
(@unit
  (unit "ok_dropck_sci_dump.craft" (src "2db6b94dc245ef976c14118e9db90aaa3fe6d04b241b12a91318a2effa314331") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (hidden Box struct)
  (hidden box_drop fn)
  (hidden main fn)
  (satisfy (req (ref "core.craft" Drop)) (args (name "ok_dropck_sci_dump.craft" Box (name "ok_dropck_sci_dump.craft" T))) (generics (tparam T)) (may-dangle 1))
)
(@cexports
  (cexport main fn "main")
)
(@laws
  (prelude-sha256 "8e86e84c49fa953c075ae4b02a47add7882da23ce0eec0caf8d3de608695ed72")
)
(@sats
  (sat "Drop" (args "Box(T)") (may-dangle 1) (bind box_drop drop) unsafe)
)
