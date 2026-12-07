# kppnet: the registry's store format

kpp.net's service has a repository of its own since 2026-12-07,
[kovarex/kpp-net](https://github.com/kovarex/kpp-net): kppsite, the site generator in kpp, the runbook
for the hosting at NearlyFreeSpeech.NET, the hook that mirrors kpp.net's repositories to GitHub and the
daily backup pull moved there from this directory, with their history.

What stays here is the format of the registry's store, which kpp's own commands write and read (`kpp
publish --store`, `--registry`, build.lock, `kpp update`: [docs/build.md](../docs/build.md), "Publishing a
library" and "build.lock and the copies") and kpp.net serves. The design is in
[docs/library-registry.md](../docs/library-registry.md), "Hosting on kpp.net".

| Path | What |
|---|---|
| [registry/layout.md](registry/layout.md) | the hash-addressed store under https://kpp.net/registry/, and a store in a directory |
| [registry/tree_hash.py](registry/tree_hash.py) | the reference tree hash that build.lock records, which kpp's must agree with byte for byte (tests/project.ps1 checks it); kpp-net keeps a copy for its backup script, and its CI fails when the copy is not this one |
