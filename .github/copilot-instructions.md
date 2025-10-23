# FLoRaSat AI Guide
## Scope
- Workspace bundles `florasat` (full simulator), `florasat-v3-edu` (teaching cut), and `inet4.3`.
- Treat `florasat-v3-edu/src` as the primary customization target; scenarios live under both `florasat/simulations` and `florasat-v3-edu/simulations`.

## Layout
- Shared physical and medium logic is in `src/Global` (LoRa channel, transceiver, utilities modules).
- Actor-specific code sits in `src/Nodes/_XX_*`, mirroring OSI layers for terminals, satellites, stations, and servers.
- `src/Base/inet` vendors INET sources—only patch when absolutely necessary and keep diffs small.
- `.ned` descriptors (e.g. `simulations/package.ned`, layer-specific `.ned`) wire modules together; keep them consistent with C++ classes.

## Environment & Build
- Requires OMNeT++ 6.0.1 plus INET 4.3 checked out at `../inet4.3`.
- Run `sh setinet.sh /abs/path/inet4.3` from the `florasat` root to export `INET_ROOT` before compiling.
- Build with `make MODE=release` (or `MODE=debug`) to produce binaries under `out/<toolchain>-<mode>/florasat-v3-edu`.
- If you add top-level sources, rerun `opp_makemake -f --deep -X experimental -X obsolete`; use `make cleanall` to reset generated artifacts.

## Simulation Workflow
- Launch simulations via `opp_run -u Cmdenv -n .:../inet4.3/src -l out/<toolchain>-<mode>/florasat-v3-edu simulations/Test_Global/main.ini -c <ConfigName> -r <run>`.
- The edu configs are minimal; borrow complete `[Config]` sections from `florasat/simulations/**/omnetpp.ini` when crafting scenarios.
- `florasat/simulations/run` wraps the run command and preps library paths for scripted execution.
- Scenarios target the `Florasat` network declared in `simulations/package.ned`; adjust module parameters there before editing code.

## Coding Patterns
- Modules subclass INET bases such as `FlatReceiverBase` and `MacProtocolBase`; keep `.ned` gates/params synchronized with new members.
- Cross-layer coordination relies on OMNeT++ signals (`registerSignal`, `emit`) and sibling lookups (e.g. `SimpleLoRaApp` next to radios).
- `Global/Transceiver/LoRaReceiver` centralizes collision handling; update the `nonOrthDelta` matrix alongside `ignoreInterference` and SNIR thresholds.
- `Nodes/_10_Terminal/_20_Data_Link/LoRa/LoRaMac` drives MAC behaviour with `FSMA` state machines—extend existing states instead of adding ad-hoc timers.

## Diagnostics & Docs
- Persist KPIs inside `finish()` with `recordScalar`; results are consumed by OMNeT++ post-processing.
- Regenerate architecture diagrams with `python documentation.py --include-inet --filter-inet` from the `florasat` root (outputs to `architecture_docs/`).
- GUI bubbles and OMNeT++ inspectors wired in `LoRaMac` help debug Class B/S slot timing; reuse those hooks when adding new signals.
- Maintain ASCII-only sources and let `make msgheaders`/`opp_msgc` regenerate `_m.h` files for message changes.
