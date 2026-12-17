# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project state

Design phase only: there is no source code, build system or tests yet. The `.gitignore` is the C++/CMake template, so the expected stack is C++ with CMake. That is not confirmed. Once a build exists, add its build, test and single-test commands here.

The design lives in `service-metadata/` and is the source of truth:
- `hld.md`: problem statement, ground rules, components, the design decisions still open, how to prove it works, and the milestones.
- `lld.md`: low-level design. So far it covers only the Sequencer.

Read both before writing or changing a component.

**Never edit `hld.md` or `lld.md` without explicit human approval first.** This includes small fixes and formatting. If an implementation needs to depart from the design, or a doc looks wrong or out of date, describe the proposed change and wait for approval before touching the file.

Put specs and implementation plans in `implementation-plans/`, not in `service-metadata/`.

## What the system is

A fault-tolerant, distributed market data system. A Nasdaq ITCH 5.0 file is replayed over UDP multicast (MoldUDP64 framing) on two redundant lines, A and B, and treated as a live feed. Several feed-handler replicas each build an order book, and every replica's book must match a single-node reference replay of the same file.

Components: Publisher/Sequencer, Feed handler (merges lines A/B, detects gaps, builds the book), Retransmission (fills small gaps from history), Snapshots (catch-up without a full replay), Consumers, and Control plane (chooses which replica's output reaches consumers).

## Ground rules (non-negotiable)

1. **Hot path stays fast and simple.** No consensus, locks or allocation on the per-message path. If one seems necessary, write down why before adding it.
2. **One source of order.** Only the Sequencer assigns sequence numbers and decides order. Nothing downstream may re-decide it.
3. **Determinism.** Replicas given the same input must reach identical state. Avoid anything that makes book state depend on wall-clock time, thread scheduling, hash-iteration order and so on.

Out of scope: order entry and matching, strategies, kernel-bypass networking, real exchange connectivity.

## Naming

Names of files, directories, functions, classes, types, variables, constants and build targets must be descriptive and specific: a reader should know what the thing is or does from its name alone.

- Say what it holds or does in domain terms: `detectSequenceGap`, not `check`; `PacketRecord`, not `Data`.
- Avoid catch-all words such as `utils`, `helpers`, `common`, `manager`, `handler`, `process` or `info` unless qualified enough to be unambiguous (`FeedHandler` is a named component and is fine).
- Avoid abbreviations, except established domain terms (`seq`, `ts`, `ITCH`, `UDP`) and conventional short loop indices.
- Include units where they could be confused: `sendLagNanos`, `packetSizeCapBytes`.

## Sequencer invariants (from `lld.md`)

- Single-threaded loop. Seqs are gapless from 1, and seq N always maps to the same message.
- Lines A and B are byte-identical. Send on A, then B, then record the `PacketRecord`. This emit step is the seam for a future log append.
- Packet boundaries are deterministic for a given file, Δ and size cap (default 1400 bytes).
- Send times are absolute: `anchor + (ts − ts₀) / speed`, never relative to the previous send. When late, send at once and record the lag.
- A packet with count 0 is a heartbeat that carries the next seq. Count 0xFFFF ends the session. Heartbeats run on wall-clock time.

## Expected evidence

Any feature should come with proof. Correctness is a comparison with the reference replay. Fault tolerance is shown by repeatable injection of loss, reordering, crashes and partitions, each run ending in an automatic pass/fail. Performance is a latency distribution, not an average, measured with coordinated omission in mind, with before/after numbers for each optimization. Major choices get a short decision record (the options, the choice, the tradeoff), following the decision list in `hld.md`.
