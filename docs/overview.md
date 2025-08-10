# Concepts: Tries, LZ76, SAM, and ZL77

This document explains the core data structures and algorithms used by
**LempelZivComplexity**: a fast LZ76 and ZL77 factorization toolkit for
integer sequences.

---

## Tries (Prefix Trees)

A **trie** stores a set of strings as paths from a root node, adding one edge
per symbol. Traversing from the root following symbols of a string checks
membership and finds longest matches efficiently.

### Representation used here: edge-pool adjacency

We use a *compact edge-pool* representation to avoid per-node reallocations:

- Each **node** stores the index of the head of its adjacency list (or `-1`).
- Each **edge** entry stores:
  - `a`   — the symbol,
  - `to`  — the destination node id,
  - `next`— the next edge index in the same node’s adjacency list.

This creates a linked list of edges per node backed by a single growable array.
It is cache-friendly and eliminates reallocation hazards.

**Pros**
- Simple, fast appends (prepend into a node’s adjacency list).
- No per-node dynamic arrays or paired `realloc`s to keep in sync.
- Low constant factors for integer alphabets.

**Complexity**
- Insert a length-`k` string: `O(k * deg_lookup)` (deg. lookup = scanning a small adjacency list).
- Match longest prefix: `O(k * deg_lookup)`.
- On typical data, degree is small → good practical performance.

---

## LZ76 factorization with a trie

Given a sequence `x[0..n)`, LZ76 parses it into phrases such that each phrase
is the **shortest** string that has **not** appeared before as a substring
starting at a phrase boundary (classical LZ76 definition).

### Algorithm (high level)

At index `i`:
1. Starting at the trie **root**, walk edges while `x[i+t]` matches.
2. Let `t` be the match length. Emit phrase `x[i : i+t+1]` — one symbol beyond
   the longest previous match (or one symbol if no match).
3. **Insert** the phrase `x[i : i+t+1]` into the trie (from root, one symbol per edge),
   so it becomes available to help parse the rest.
4. Set `i ← i+t+1` and repeat.

We keep:
- `C_n` — number of phrases parsed so far.
- `N` — the 1-based index where each phrase ends.
- Complexity per phrase: \( L = \frac{(C_n + 1)\log C_n}{N} \) (converted to the user’s base).

### Pseudocode

```
i = 0
while i < n:
    v = root
    t = 0
    while i + t < n and edge(v, x[i+t]) exists:
        v = edge_to(v, x[i+t])
        t += 1
    j = i + t + 1              # ensure progress
    emit phrase-end j; Cn++
    insert into trie x[i..j]   # from root
    i = j
```

### Notes
- Our implementation copies the input into a private `int32_t*` buffer (safety & speed).
- The trie uses the edge-pool design described above.
- Outputs are produced as Python lists in C and converted to NumPy arrays in the wrapper.

---

## Suffix Automaton (SAM)

A **Suffix Automaton** is the minimal DFA that recognizes **all substrings**
of a string. We use it to model all substrings in the **prefix parsed so far**.

Each SAM state typically stores:
- `len`   — length of the longest string in this state’s class,
- `link`  — suffix link to a smaller state (like a suffix-tree suffix link),
- `next`  — transitions by symbols (stored with an efficient integer map/array).

### Online construction

SAM supports an *online* `extend(a)` operation that appends symbol `a` to the
current text in amortized `O(1)` time (with occasional **clone** state creation
to preserve minimality and right-context equivalence).

**Key operations**
- **Extend**: incorporate the next symbol into the automaton.
- **Go/Match**: from a state `v` and symbol `a`, follow the transition in `O(1)` if it exists, else fail.

### Why SAM for ZL77?

For ZL77 we need, at each position `i`, the **longest** match of `x[i:]` that
occurs in the *previous* text (the parsed prefix). SAM provides exactly that:
we start at the SAM’s root and consume as many symbols as possible; the number
consumed is the match length.

**Complexity**
- Building SAM online over `n` symbols is `O(n)`.
- Longest-next-match checks are very fast (`O(length)` with tiny constants).

**Memory**
- States and transitions are `O(n)` (empirically < 4n transitions on many inputs).

---

## ZL77 factorization with SAM

At position `i`:
1. Using the SAM built from the **prefix** `x[:i]`, consume as many symbols of `x[i:]`
   as possible (`t = longest match length`).
2. Emit phrase `x[i : i+t+1]` (ensure at least one symbol is emitted).
3. **Extend** the SAM with each symbol of that phrase so that the prefix becomes `x[:i+t+1]`.
4. Repeat from `i ← i+t+1`.

### Pseudocode

```
i = 0
while i < n:
    v = root; t = 0
    while i + t < n and go(v, x[i+t]) != -1:
        v = go(v, x[i+t]); t += 1
    j = i + t + 1              # ensure progress
    emit phrase-end j; Cn++
    for k in range(i, j):
        extend(x[k])           # online SAM extension
    i = j
```

The same `C_n` and `N` bookkeeping and complexity formula are used as in LZ76.

### Advantages of SAM
- **Speed**: very efficient longest-match queries.
- **Linear-time** construction with small constants on integer alphabets.
- **Streaming-friendly**: extend as you go; no need to re-traverse from root each time.

### Inconveniences / Caveats
- **Implementation complexity**: clones and suffix-link maintenance demand care.
- **Debuggability**: optional verification (`verify=True`) is useful during integration.
- **Workload sensitivity**: for tiny alphabets with extreme repetition, tries can be competitive.

---

## Validation and Safety

- The library offers an optional phrase-by-phrase **verification** mode for ZL77
  that cross-checks the SAM-produced phrase boundary against a naive search.
- The C core uses *copy-in* input buffers and conservative memory management
  (edge pools) to avoid reallocation pitfalls.
- Results are returned as Python lists in C and converted to NumPy arrays in Python
  for a stable user-facing API.
