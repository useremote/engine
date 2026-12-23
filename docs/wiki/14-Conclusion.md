[← Roadmap & Constraints](13-Roadmap-and-Constraints.md) · **Conclusion** · [Next: Client Presentation Benchmarks →](15-Client-Presentation-Benchmarks.md)

---

# 14. Conclusion

Moonlight Web's bet was that the client should need nothing installed. This fork keeps the half of the work that does not depend on that bet: **a native engine that captures and encodes the machine it runs on, zero-copy on the GPU**, and nothing else. Everything around it, the sign-in, the pairing, the transport and the viewer, is the job of Remote.

- The **process contract** is small on purpose: one argument, one settings line, a few commands, typed records, fixed exit codes.
- The **native host** remains separable and permissively licensed in its dependencies, as upstream designed it.
- **Upstream stays close**: unbuilt sources remain in the tree so that merges stay cheap.

Upstream's accumulated negative knowledge lives on in [docs/design](../design/) and the benchmark chapters. When you fight the pipeline and win, write the invariant down there.

**Where to go next**

- Contribute: [CONTRIBUTING.md](../../CONTRIBUTING.md) then [Build, CI & Testing](11-Build-CI-Testing.md)
- Understand a stream: [Architecture](02-Architecture.md) then [Streaming & Transports](05-Streaming-and-Transports.md)
- Open problems: [Roadmap & Constraints](13-Roadmap-and-Constraints.md)

---

[← Roadmap & Constraints](13-Roadmap-and-Constraints.md) · [Home](Home.md) · [Next: Client Presentation Benchmarks →](15-Client-Presentation-Benchmarks.md)
