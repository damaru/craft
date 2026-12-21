(sci 3)
(@unit
  (unit "ok_dropck_sci_dump.sc" (src "2db6b94dc245ef976c14118e9db90aaa3fe6d04b241b12a91318a2effa314331") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (hidden Box struct)
  (hidden box_drop fn)
  (hidden main fn)
  (satisfy (req (ref "core.sc" Drop)) (args (name "ok_dropck_sci_dump.sc" Box (name "ok_dropck_sci_dump.sc" T))) (generics (tparam T)) (may-dangle 1))
)
(@cexports
  (cexport main fn "main")
)
(@laws
  (prelude-sha256 "00372d74fba766fc99b2311e3df059bac0cd15aba9370421eebdd96827b47047")
)
(@sats
  (sat "Drop" (args "Box(T)") (may-dangle 1) (bind box_drop drop) unsafe)
)
