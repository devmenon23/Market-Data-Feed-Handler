# Fault-Tolerant Distributed ITCH Market Data System

## The problem

You're building the system that sits between an exchange and a trading firm's strategies: it takes a raw market data feed and gives every consumer a correct, up-to-date order book. The hard part isn't building the book. It's keeping several copies of it correct and in step, fast, while packets get lost and machines die.

Use a real Nasdaq ITCH 5.0 file as your exchange. Replay it over UDP multicast and treat it as if it were live.

## What success looks like

By the end, you can show someone a demo where you break the system on purpose and the books stay correct.

- **Correct:** every replica's book matches a single-node reference replay of the same file.
- **Fault tolerant:** packet loss, reordering, crashes and a lost primary all end with correct books again, with no human involved.
- **Fast, and measured:** you can state your tail latency and say what drives it.
- **Explained:** you can defend every major decision, and the alternatives you rejected, in a 15-minute walkthrough.

Set your own numeric targets for latency, gap recovery and failover time after week 1, once you have a baseline. Picking targets you can justify is part of the exercise.

## Ground rules

Three constraints shape the whole design. Everything else is yours to decide.

1. **Keep the hot path fast and simple.** Consensus, locks and allocation stay off the per-message path. If you're tempted to put one there, write down why first.
2. **One source of order.** Exactly one component decides message order. Everything else reacts to that order and never re-decides it.
3. **Determinism.** Two replicas given the same input must end up in the same state. If they can't, nothing else in the design holds.

Out of scope: order entry and matching, trading strategies, kernel-bypass networking, real exchange connectivity.

## Architecture

The publisher is the only component that orders messages. Feed handlers apply that order deterministically, the retransmission and snapshot services repair gaps from the log, and the control plane only chooses which replica's output reaches consumers.

### Components

Each component has one job. The questions under each one are for you to answer before you write its code.

*data path and control plane · 8 components*

| Component | Its job | Questions to answer |
| --- | --- | --- |
| Publisher | Turns the ITCH file into a sequenced multicast stream on two redundant lines | How do you frame and number messages? How fast do you replay, and how do you control that? |
| Feed handler | Merges the two lines, notices missing data, rebuilds the book | What do you do with messages that arrive while you're missing earlier ones? What does the book's memory layout look like? |
| Retransmission | Fills small gaps from history | How long is history kept? What stops one struggling node from flooding it? |
| Snapshots | Lets a node catch up without replaying the whole day | How often, and what triggers one? How do you take one without stalling the hot path? |
| Consumers | Receive book updates from the feed handler | What's the transport? What happens to a consumer that can't keep up? |
| Control plane | Decides which feed handler is primary | How do you detect that the primary is dead? How do you stop two primaries existing at once? |

## Design decisions to make

These are the decisions that matter most. For each one, write a short decision record: the options, what you chose, and what you gave up.

1. **Where does consistency come from?** Replicas could coordinate with each other, or simply agree because they process the same input. What does each approach cost in latency and complexity?
2. **Redundancy vs. recovery.** Redundant lines, retransmission and snapshots all address lost data. Which one handles which failure, and where does one hand off to the next?
3. **Delivery semantics.** What guarantee do consumers get: at most once, at least once, or effectively exactly once? What does that guarantee cost you during failover?
4. **Leadership.** Heartbeats, leases or full consensus? Think about what happens in a network partition where the old primary is still alive and still sending.
5. **Backpressure.** A slow consumer can block the producer, lose data, or receive a summary. Which of those is acceptable in a trading system, and why?
6. **Parallelism.** How do you spread work across cores without adding shared state to the hot path?
7. **Single points of failure.** List them all. Which do you fix, and which do you accept and document?

## Proving it works

A claim you haven't tested in this project is worth nothing in an interview. You need evidence of four things, and the method for each is up to you.

- **Correctness:** a trustworthy reference to compare against, and a cheap way to compare replicas against it continuously.
- **Fault tolerance:** a repeatable way to inject loss, reordering, crashes and partitions, and an automatic pass/fail at the end of each run.
- **Performance:** a latency distribution, not an average, plus an explanation of each optimization with before and after numbers.
- **Reproducibility:** someone else can run your benchmark and get similar numbers. Record the environment.

When designing your fault injection, ask yourself which failure would be the most embarrassing to discover in production, and test that one first.

## Suggested milestones

Each week ends with something you can demo. If you fall behind, simplify the control plane first. Correctness and recovery are the core of the project.

1. **Week 1:** one node builds a correct book from the replayed file, and you have a latency baseline.
2. **Week 2:** the node survives packet loss and reordering on its own.
3. **Week 3:** several nodes stay in agreement, and a crashed node can rejoin.
4. **Week 4:** losing the primary is handled automatically. Optimize, then write it up.

## Reading and review questions

### Read before you design

- Nasdaq TotalView-ITCH 5.0 and MoldUDP64 specifications
- LMAX Disruptor paper (Martin Thompson et al.), and how Aeron does sequencing and replication
- Martin Kleppmann on fencing tokens and leases (Designing Data-Intensive Applications, chapters 8 and 9)
- Gil Tene's talks on measuring latency and coordinated omission

### Questions I'd ask in your design review

- Walk me through what happens, step by step, when a packet is lost on both lines.
- Why not use Raft for the data itself?
- How do you know two replicas agree, rather than hoping they do?
- What's the slowest part of your hot path, and how do you know that?
- What would you change first if this had to run in production?
