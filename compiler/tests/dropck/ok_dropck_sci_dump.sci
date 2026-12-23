(sci 3)
(@unit
  (unit "ok_dropck_sci_dump.craft" (src "21151bffaeba4de875412909e019f19028838e5dcab8743adf8c67657975496a") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (hidden Box struct)
  (hidden box_drop fn)
  (hidden main fn)
  (implement (req (ref "core.craft" Drop)) (args (name "ok_dropck_sci_dump.craft" Box (name "ok_dropck_sci_dump.craft" T))) (generics (tparam T)) (may-dangle 1))
)
(@cexports
  (cexport main fn "main")
)
(@laws
  (prelude-sha256 "8b8ffbb61f52011dbefc2caf5856fa6d57291be667706343dd73ee6b641d0151")
)
(@sats
  (sat "Drop" (args "Box(T)") (may-dangle 1) (bind box_drop drop) unsafe)
)
