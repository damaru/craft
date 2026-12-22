# Verified Binary TLV Packet Parser & Accounting Ledger

A **zero-`unsafe`** Craft showcase demonstrating the **rules and proofs engine** (`theorem`, `by proof`, `by test(all())`, `by test(sample(...))`, `requires`, `ensures`, `decreases`, `requirement`/`satisfy`, `--require=tested --judge --proof-report=text`) applied to two historically bug-prone C systems domains:

| Classic C Failure Mode | How Craft Hardens It Here |
|---|---|
| **Heartbleed / length over-read** (`pos + len` wraparound) | `safe_advance` contract (`requires(pos <= total && len <= total - pos)`) + bounds-checked slices `buf[body_start..next_pos]`. |
| **Infinite parser loop (DoS)** on malformed/zero-length frames | `while pos < buf.len decreases(buf.len - pos)` statically enforces strict progress (`>= HEADER_LEN`) on every frame. |
| **Wire tag validation bugs** | `tag_id_proved` (`by proof`, verified by Core `--judge`) + `valid_tags_exhaustive` / `invalid_tags_rejected` (`by test(all())` over all 256 `u8` values). |
| **Access-control policy regressions** | `admin_can_exec_all`, `guest_cannot_mutate`, `operator_cannot_credit` (`by test(all())`). |
| **Integer underflow / money creation** | `checked_debit` & `checked_credit` contracts + `transfer_conserves_supply` theorem (`by test(sample(4096))`). |
| **Checksum algebraic laws** | `requirement XorChecksum` / `satisfy XorChecksum(u8)` with `theorem self_cancel by test(all())`. |

## Check Proofs, Build & Run

```sh
# 1. Verify all theorems, contracts, and Core proofs with the independent judge
compiler/build/craft check --require=tested --judge --proof-report=text \
    examples/verified_packet/verified_packet.craft

# 2. Build and run the hardened binary (valid stream + 5 adversarial packets)
compiler/build/craft build examples/verified_packet/verified_packet.craft -o /tmp/verified_packet
/tmp/verified_packet
```
