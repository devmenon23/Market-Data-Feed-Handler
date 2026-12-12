# Market Data Feed Handler - Low-Level Design

## Sequencer

**Role:** The sole source of order. Turns the ITCH file into a sequenced MoldUDP64 stream sent identically on two lines (A, B). No books, retransmission or consensus.

### Data models

- **Input message:** ITCH bytes plus timestamp.
- **Packet:** header (session ID, first seq, count) plus length-prefixed messages. Count 0 is a heartbeat carrying the next seq; 0xFFFF ends the session.
- **State:** next seq, session ID, schedule anchor, speed, current batch.
- **PacketRecord:** first seq, count, bytes, intended time, send times on A and B.

### Loop (single thread)

1. Read a message and assign the next seq (gapless, from 1).
2. Add it to the current batch if it fits the size cap (default 1400 bytes) and is within Δ of the batch's first timestamp; otherwise flush. Δ is derived from the inter-message gap distribution.
3. A batch's intended send time is its last message's time: anchor + (ts − ts₀) / speed. Targets are absolute, never relative to the previous send.
4. Sleep to a margin before the target, then busy-spin. If late, send immediately and record the lag.
5. Emit: send on A, then B, then record. This is the seam for a future log append.
6. Heartbeats are wall-clock; wake at the earlier of the next target and the next heartbeat. Idle gaps are capped.
7. At end of file, flush and send end-of-session.

### Invariants

- Seq N always maps to the same message.
- Seqs are contiguous.
- A and B are byte-identical.
- Packet boundaries are deterministic for a given file, Δ and cap.
