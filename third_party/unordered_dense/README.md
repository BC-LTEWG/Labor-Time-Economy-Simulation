# unordered_dense: hash map and set that loop in insertion order

`Map` and `Set` (`header/Containers.h`). They keep their entries in a vector, in the order they were added; the hash only finds them. So a loop runs in the same order on every run, whatever the memory addresses (rule D11).

| | |
|---|---|
| Source | `include/ankerl/unordered_dense.h`, `include/ankerl/stl.h` and `LICENSE` from github.com/martinus/unordered_dense, tag `v5.3.2` (commit `ddd49116e63be7345b448351cad153653a712fdb`), fetched 2026-10-17 |
| SHA-256 as fetched | `unordered_dense.h` `ad4e2fb7de67f8c7265028440b4250885c8a57b541565c3cd0ff9dbfaa942237`, `stl.h` `efc0170257b6148ee7655b22a34465f6ce105f1b720e557167ef27a59d6d5241` |
| License | MIT (`LICENSE`) |
| Which type | `segmented_map` / `segmented_set`: references stay valid when an entry is added, not when one is erased |
| Changes | None |

The makefile includes it as a system header, so its warnings are not shown.
