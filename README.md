# Deterministic Game Engine - DSA project

A deterministic game-state simulation and time-travel replay engine implemented in C++ without relying on the Standard Template Library (STL) for data structures. The engine records player actions across discrete frames, compresses replay histories using a custom variable-width LZW binary codec, indexes states via configurable keyframe policies, and supports fast state rewinding and branching gameplay.

---

## Core Architecture & Features

### 1. Deterministic Simulation Engine (LCG)
* **Independent PRNG Instances:** Implements a Linear Congruential Generator ($x_{n+1} = (a \cdot x_n + c) \bmod m$, with $a = 1103515245$, $c = 12345$, $m = 2^{31}$) supporting multiple isolated instances (game environment, player behavior, and rewind query generation) for 100% reproducible simulations from identical seeds.
* **Grid-Based Gameplay:** Simulates movement (`L`, `R`, `U`, `D`, and idle `.`) on an $M \times M$ board over $N$ frames, handling boundary clamping, coin spawning ($p < 0.05$), score tracking, and a two-state Markovian player model (active vs. idle transitions governed by probabilities $p, a, b$).

### 2. Variable-Width LZW Binary Compression (`9–12 bit`)
* **Custom Bit-Packing Codec:** Compresses the 256-symbol action stream into a compact binary format using dynamic code widths scaling from 9 to 12 bits as dictionary entries grow.
* **Dictionary Reset Protocol:** Reserves codes `0–255` for literal bytes, `256` as a dictionary clear/reset signal upon reaching capacity (`4096` entries), and `257+` for learned sequences. Packs bits MSB-first into byte streams with zero-padding on the final byte.
* **Binary Replay Format:** Serializes simulation metadata (game PRNG seed, board dimension $M$, total frame count $N$) in a structured header followed by the compressed bitstream.
* **Diagnostics & Inspection:** Reports uncompressed vs. compressed byte sizes, compression ratio, dictionary reset count, and decodes arbitrary code ranges from the dictionary.

### 3. Replay Loading & Keyframe Indexing
* **Stream Verification:** Decompresses binary replay files into dynamically allocated buffers and validates reconstructed action sequences against active in-memory sessions.
* **Keyframe Snapshot Policies:** Replays the action sequence once upon loading to capture full state snapshots (frame index, player coordinates, score, coin state, and game PRNG state) using two selectable indexing strategies:
  1. **Periodic:** Captures snapshots at fixed intervals of every $T$ frames.
  2. **Delta / Action-Change:** Captures a snapshot whenever the player's action differs from the preceding frame.

### 4. Time-Travel Rewind, Branching & Search Benchmarking
* **Fast State Rewind:** Locates the nearest keyframe snapshot at or before target frame $f$ using **Binary Search**, **Interpolation Search**, or **Ternary Search**, restores the exact engine and PRNG state, and fast-forwards only the remaining frames. Verifies state equivalence against a full replay from frame `0` while comparing executed frame counts.
* **Timeline Branching:** Discards actions and keyframes after frame $f$ and resumes live simulation with a new player PRNG seed, allowing updated trajectories to be re-serialized to disk.
* **Search Performance Profiler:** Benchmarks the selected search algorithm against sequential scan across $Q$ pseudo-random frame queries, outputting average and worst-case key comparison metrics across both keyframe policies.

---

## Technical Constraints & Design Principles

* **Zero STL Containers:** All dynamic arrays, LZW dictionary structures, and keyframe tables are manually managed with custom memory allocation and explicit lifecycle control.
* **Strict Iterative Execution:** Designed without recursion to guarantee bounded stack usage across deep frame histories and search routines.
* **Interactive CLI & File I/O:** Supports both interactive standard input and batch file input via a fault-tolerant menu interface with input validation and error reporting.

---

## Building & Running

### Prerequisites
* A C++17 (or newer) compliant compiler (`g++`, `clang++`, or MSVC)
