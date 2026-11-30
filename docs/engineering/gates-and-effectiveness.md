# Gates and effectiveness

Owner: the order in which the gates of the core run, how a project gate proves that it works, and
the CI. The measurement of each gate is in the
[gate measurement record](gate-measurement-record.md).

## Order

1. **Deterministic:** compiler with `-Werror`, sanitizers, clang-tidy, tests (build contract,
   unit, complexity, acceptance, crash) and validation of the protocol contract.
2. **Project gate**, only with its effectiveness measured by the method below and recorded in
   the [gate measurement record](gate-measurement-record.md).
3. **Review** reads the diff, proposes test cases and builds the defect corpora. The numbers
   decide.

A text-heuristic gate on code does not enter (L15: in 0.3, such gates detected 36 of 120 defects
and rejected 14 of 15 correct forms).

## The method

```mermaid
flowchart LR
    CORPUS["versioned corpus<br/>N defects, M correct forms"] --> RUN["the gate runs on<br/>a copy of the tree"]
    RUN --> D{"N of N defects<br/>rejected?"}
    D -->|no| OUT["recorded with the verdict<br/>does not enter"]
    D -->|yes| A{"M of M correct<br/>forms accepted?"}
    A -->|no| OUT
    A -->|yes| MUT["mutants of the gate<br/>each must fail the test"]
    MUT --> IN["enters the CI,<br/>measured on every build"]
```

- **N planted defects** the gate must reject, each applied alone to a copy of the tree, never to
  the checkout.
- **M correct forms** the gate must accept, including the hard ones (comment, string literal,
  macro, generated code).
- **An equivalent mutant** (the change does not alter the property) does not count as a defect
  and is recorded as equivalent, with the reason.
- The gate enters the CI only with N of N rejected and M of M accepted. Below that, the
  measurement is recorded with the verdict "does not enter".
- The corpus is versioned with the gate, and the measurement runs again whenever the gate
  changes.

## The CI

The `Core 0.1` workflow (`.github/workflows/core.yml`) is the only CI of the repository. Every push
to `main`, the single branch, and every pull request into it runs in full, with no path filter and
without cancelling the previous run: every commit has a verdict. The tests and gates of 0.3 fail
here by construction and are not a criterion. The reference is the local machine, and the
`ubuntu-26.04` runner imitates it, with no container; every step runs with `bash -euo pipefail` (the
runner default is `bash -e`: measured in run 45188723983).

| Jobs | Compiler | What for |
| --- | --- | --- |
| `dev` | g++-14 and clang++-20 | The declared floor |
| `dev`, `production`, `asan-ubsan`, `tsan`, `debug-stl` | g++-15 | Every profile, on the newest GCC of the runner |
| `lint` (with clang-tidy 22 and `python3-clang-22`), `asan-ubsan`, `tsan` | clang++-22 | The second compiler and the static analysis |

- **Security:** read-only token, checkout v7.0.1 pinned by SHA (the latest release on 2026-11-23,
  Node 24), credentials not persisted, a timeout per job, the matrix through environment
  variables (so `shellcheck` reads the real `run:` steps).
- **No environment step without a source:** the image sets `vm.mmap_rnd_bits=28`
  (actions/runner-images#9491).
- **Local machine and runner:** the image has neither GCC 16 nor Qt 6.12 (`dev-qt` stays out);
  bringing them in is a new dependency, the maintainer's decision. Its Clang, clang-tidy and
  libclang are 22.1.2, as on the reference machine (run 45893553969). The local CMake 4.2.3 reads
  presets up to version 10 (measured on 2026-11-30), and the runner's 4.5 up to 13 (the
  `schema.json` of its tag). No job runs the 3.25 floor.
- **Review, with no CI mechanism:** English identifiers, since a text-heuristic gate on code does
  not enter (L15).
- **On GitHub, by the maintainer** (the token of the CI does not administer): actions only from
  GitHub and by SHA, a read-only default token and approval of every outside contributor;
  decided, not yet in place.
- **Approved, not yet in place:** `actionlint` and `zizmor`, Dependabot for the actions, a DCO
  check, the documentation gate (rules 6 to 12 of the [README](../README.md#rules-of-this-tree)
  and no reference to untracked local notes) with the role gate, the pinned N and M of the
  clang-tidy gates, the CMake floor tested or raised, and a job in a container with the GCC 16.2.0
  of the reference machine (`/opt/gcc-16.2.0`) that reproduces it.

**State on 2026-11-26:** green in the 10 jobs (run 45893553969, `b73275f1`; `gate.duplication`
in 19.7 s), at no cost on a public repository
([billing](https://docs.github.com/en/billing/concepts/product-billing/github-actions)).
