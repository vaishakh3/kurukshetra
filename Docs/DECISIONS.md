# Durable decisions

| Date | Decision | Reason |
|---|---|---|
| 2026-12-03 | Campaign rules live in `Source/KurukshetraCore`, plain C++17 with no engine headers. | UE5 is not yet available; the same sources compile standalone for tests and inside the UE runtime module, so there is one authority and no parallel implementation. |
| 2026-12-03 | Blender 4.5 LTS pinned for art sources. | Latest LTS line; non-preview. |
| 2026-12-03 | Reference art stored in Git LFS under `ArtSource/Reference`, private. | Brief: private concept studies; keep a usage record. |
