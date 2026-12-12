# Design records

A record is dated and describes the surface of its date. **The current surface is `SPEC.md`,
`SURFACE.txt` and `docs/model.md`**; where a record disagrees with them, they hold.

## The current one

- [openkal 0.27: convergence](2026-12-13-openkal-0.27-convergence-design.md) --- one release
  (`kal_close`), one enquiry of properties (`kal_props`), one stream view (`kal_stream_of`), one
  transport (`openkal.conn`), a file with no name; the vocabulary each word keeps (§3.7).

## Active

- [Observable process units: inventory and recovery draft](2026-11-06-observable-unit-design-draft.md)
  records the observed lifetime boundary, the required OS responsibilities and
  the fault matrix that precedes a compiler-recovery implementation.

## Names replaced since a record was written

These records name operations 0.27 replaced. Their reasoning stands; read each name through
[`docs/migration/0.27.toml`](../../docs/migration/0.27.toml) (`kal_<iface>_close` is `kal_close`,
`kal_<iface>_props()` is `kal_props`, `kal_fs_stream` and `kal_net_stream` are `kal_stream_of`,
`openkal.net` and `openkal.channel` are `openkal.conn`, `kal_process_channel` is `kal_process_pipe`).

- 2026-08-22-ecosystem-closure-design.md
- 2026-08-27-capability-completeness-across-the-ecosystem.md
- 2026-08-28-beyond-static-linking-abi-review.md
- 2026-08-30-spawn-is-one-operation-not-a-family.md
- 2026-09-17-issue-triage-and-index-openkal-compat.md
- 2026-10-02-stack-bounds-of-a-context-design.md
- 2026-10-25-three-reports-optimisation-design.md
- 2026-11-02-openkal-0.20-design.md
- 2026-11-03-openkal-0.22-design.md
- 2026-11-03-openkal-0.23-design.md
- 2026-12-06-openkal-0.26.2-secret-design.md
