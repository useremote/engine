[← Build, CI & Testing](11-Build-CI-Testing.md) · **Roadmap & Constraints** · [Next: Conclusion →](14-Conclusion.md)

---

# 13. Roadmap, Constraints & Improvement Leads

Upstream's roadmap tracked the web server, the frontend, the installers and the rendezvous infrastructure. Those items left with the code. What remains for this fork:

## 13.1 Known remaining work

| Area | Item |
|---|---|
| Upstream sync | Review and backport upstream changes under `backend/native-host` and the retained JavaScript, see [docs/upstream](../upstream/review-2026-12-23.md) |
| Probe | The probe reports the encoder every display would use; per-display differences are not reported |
| Statistics | Input timing stops at the encode; transport and display are outside the measurement |
| Touch | A host that cannot create a touch screen drops the lines silently |
| Platforms | CI builds Windows only; the Linux and macOS native host code is kept but not exercised by this fork's CI |

## 13.2 Structural constraints

| Constraint | Consequence |
|---|---|
| One session per process | A new stream means a new child, except for `display <id>` which restarts capture inside the session |
| No listener, no authentication | Anyone who holds the pipes controls the machine; the controller must authorize |
| Display IDs are DXGI order | They can differ from Windows Settings numbers and change with topology |
| Native host stays separable | No GPL dependency in `backend/native-host`, enforced at build time |

## 13.3 Improvement leads

Upstream's design notes in [docs/design](../design/) still describe the capture, encode and latency work and remain the best source for leads.
