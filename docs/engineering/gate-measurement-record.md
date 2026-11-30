# Gate measurement record

Owner: the measured effectiveness of each gate of the core: the defects it rejects, the correct
forms it accepts, the mutants that break it, its limits and its verdict. How a gate is measured,
the order the gates run in and the CI are in [gates and effectiveness](gates-and-effectiveness.md).

## `build.contract` and `build.elf_hardening` (2026-11-30)

Measured on a copy of `core/`, one defect at a time, with GCC 16.2.0, Clang 22.1.2 and GNU ld 2.46.

| # | Planted defect | Preset | Rejected by |
| --- | --- | --- | --- |
| D01 | `CMAKE_CXX_EXTENSIONS ON` | dev | `build.contract` |
| D02 | No `-D_FORTIFY_SOURCE=3` | dev | `build.contract` |
| D03 | `_FORTIFY_SOURCE=2` | production | `build.contract` (effective glibc level) |
| D04 | FORTIFY enabled under ASan | asan-ubsan | `build.contract` |
| D05 | No `_GLIBCXX_ASSERTIONS` | dev | `build.contract` |
| D06 | `-fno-stack-protector` | dev | `build.contract` |
| D07 | `-fcf-protection=none` | dev | `build.contract` |
| D08 | No PIE at compile and link time | dev | `build.elf_hardening` |
| D09 | `-Wl,-z,lazy` | dev | `build.elf_hardening` |
| D10 | `-Wl,-z,norelro` | dev | `build.elf_hardening` |
| D11 | `-Wl,-z,execstack` | dev | `build.elf_hardening` |
| D12 | `tsan` profile without `-fsanitize=thread` | tsan | `build.contract` |
| D13 | `debug-stl` profile without `_GLIBCXX_DEBUG` | debug-stl | `build.contract` |
| D14 | `CMAKE_CXX_STANDARD 20` | dev | `build.contract` |
| D15 | `asan-ubsan` profile without ASan | asan-ubsan | `build.contract` |
| D16 | PIE at compile time, link without PIE | dev | `build.elf_hardening` |
| D17 | `CMAKE_CXX_STANDARD 26` | dev | `build.contract` |
| D18 | `-fno-pie` at compile time | dev | `build.contract` |

- **Defects:** 18 of 18 rejected.
- **D08 and D18:** the GCC of the reference machine emits PIE code with no flag (`__PIE__` is 2
  without `-fPIE`), so D08 compiles as PIE and loses it only at link time, where
  `build.elf_hardening` rejects it. The `__PIE__` check of `build.contract` acts on an explicit
  `-fno-pie`, D18.
- **Equivalent:** a `-no-pie` added to the link without disabling CMake's PIE. CMake's `-pie`
  comes later on the command line and wins, and the binary stays PIE (`readelf -h`: `DYN`).
- **Correct forms:** 11 of 11 accepted: the seven presets (dev, asan-ubsan, tsan, debug-stl,
  production, lint, dev-qt) and the asan-ubsan, tsan, production and debug-stl profiles built
  with Clang.
- **Verdict:** they enter. **Limit:** no hard correct form, because the target is a single file.
  They do not cover aarch64.

## `gate.launcher`: processes only through the launcher (2026-11-30)

`bugprone-unsafe-functions.CustomFunctions` in `core/.clang-tidy`
([processes](../architecture/processes-and-trust.md)). The corpus is in
`core/tests/gates/launcher/`, and the `gate.launcher` test (`lint` preset) measures the
effectiveness on every build with `tidy_corpus.py`: each line marked as a defect must be flagged,
and no other line. Measured with clang-tidy 22.1.2 against libstdc++ 14, 15 and 16.2.0, with the
same result.

- **Defects:** 40 of 40 rejected: 24 POSIX and glibc functions (fork, vfork, `_Fork`, the exec
  family, `posix_spawn`, `pidfd_spawn`, system, popen, syscall, clone, forkpty, daemon, wordexp),
  5 forms (pointer, macro, `using`, function passed as an argument, lambda), 5 `QProcess` methods
  and 6 Windows functions.
- **Correct forms:** 16 of 16 accepted, among them the hard ones: an own function with the same
  name in another namespace, a `start` method of an own class, a string literal, a comment, a
  macro with "system" in its name, `posix_spawn_file_actions_init` and `std::chrono::system_clock`.
- **Mutants of the gate**, all failed by the test: a list without `popen` (38 of 40), without
  `QProcess` (35 of 40), the POSIX regex without `^` (2 correct forms rejected: the own `fork` and
  `system` in another namespace), without `$` (1: `posix_spawn_file_actions_init`) and without
  both (4, with `std::chrono::system_clock`), without the option (2 of 40, the ones the default
  list of the check catches) and a corpus that does not compile (an unexpected diagnostic).
- **Measured limit:** the check does not match a constructor, so it cannot block `std::thread`.
- **Verdict:** it enters.

## `unit.TestFramework`: GoogleTest in the standard library mode (2026-11-30)

- **Defect:** GoogleTest built without the profile in `debug-stl`, hence without
  `_GLIBCXX_DEBUG`. Rejected at link time (`undefined reference`), with GCC 16.2.0.
- **Mechanism:** the probe takes a `std::vector`; the return type is not part of the mangled name.
- **Correct form:** the seven presets, green.
- **Verdict:** it enters.

## `gate.detach`: no detached thread (2026-11-30)

The same clang-tidy option, with `std::thread::detach` and `std::jthread::detach`. The corpus is
in `core/tests/gates/threads/`. Measured with clang-tidy 22.1.2 against libstdc++ 14, 15 and
16.2.0, with the same result.

- **Defects:** 10 of 10 rejected: `std::thread` and `std::jthread`, through a pointer, through a
  reference, a pointer to the member function, the member function passed to `std::invoke`,
  inside a lambda, inherited by a derived class, inside a macro and on a temporary.
- **Correct forms:** 10 of 10 accepted, among them `detach` of an own class, an own function
  named `detach`, `join`, `request_stop`, a string, a comment and a variable named `detach`.
- **Mutants of the gate**, all failed by the test: without `jthread` (9 of 10), a regex for any
  class (2 correct forms rejected), without the entry (0 of 10) and a corpus that does not compile.
- **Limit:** measured only with libstdc++.
- **Verdict:** it enters.

## `-Wbidi-chars=any`: Trojan Source (2026-11-30)

- **Defect:** a pair of bidirectional characters (U+202E and U+202C) in a comment. The default of
  GCC 16.2.0 does not flag the closed pair; with `=any`, it does. On a copy of the core, the
  defect planted in a test failed `dev`.
- **The Clang side does not catch the pair:** Clang 22.1.2 flags nothing, and clang-tidy's
  `misc-misleading-bidirectional` flags only the open pair, which GCC catches. It adds nothing to
  the CI, which always runs GCC, so it is not enabled.
- **Correct form:** the seven presets, green.
- **Verdict:** it enters, on GCC only.

## `gate.duplication`: copied logic, T1 to T3 (2026-11-30)

`core/tests/gates/duplication/clones.py`, on libclang 22.1.2: each function becomes the sequence
of its tree nodes, with locals and parameters unnamed and everything else by USR. It flags 44
equal nodes in two places (window) and a function of 40 nodes or more with a similarity of 0.85
or more (`difflib`). A function generated by a macro does not enter.

- **Corpus:** 15 of 15 defects (T1; T2 of names, literals and types; T3 with an extra, a missing
  and a replaced statement; in the file, across files and across modules; lambda, template,
  method, block inside another function), 14 of 14 correct forms (accessors, tables, sibling
  serializer, same loop with another algorithm, macro, `std::expected`, code as text, a header
  included twice), clean base.
- **Margin:** similarity of 0.87 on the smallest defect and 0.82 on the largest correct form,
  rounded; window of 45 and 37 nodes. A window from 38 to 56 (in steps of 2) and a threshold
  from 0.82 to 0.86 (in steps of 0.01) pass. **Mutants:** all 8 fail (no local renaming, no
  window, no similarity, macros enter, a header counted once per translation unit, an empty
  dependent name, a literal without its value, a window without USR).
- **GoogleTest 1.17**, `src` and `include` of `googletest` and `googlemock` (41,392 lines): 51 s,
  520 MiB at most (`/usr/bin/time -v`), 101 findings: 55 copies (five read, all copied logic; the
  rest by name) and 46 in the 23 overloads of `UnpackStructImpl`, a repetition C++23 imposes.
- **Limits:** the tool and the corpus have the same author, and d13 (template) passes only by
  reading the dependent name from the token. Only libclang 22 and libstdc++. No measurement at
  85, 2,500 and 20,000 lines. T4 is undecidable (Rice's theorem): it is left to review.
- **Discarded:** `alpha.clone.CloneChecker`, which does not see another file (on the corpus, it
  flags the copy in the same file and not the copy in another), and the JSON AST (274 MiB for a
  corpus file of 78 lines). PMD CPD stays out: it brings a Java runtime into the toolchain.
- **Verdict:** it enters `lint`, measuring the corpus on every build (11 s). It reads `core/lib`
  from the first module on.

## `gate.discard`: no result discarded through `std::ignore` (2026-11-30)

The clang-tidy option of `gate.launcher`, with the assignment operator of the type of
`std::ignore` (`std::_Swallow_assign`). The corpus is in `core/tests/gates/results/`. Measured
with clang-tidy 22.1.2 against libstdc++ 14, 15 and 16.2.0, with the same result.

- **Defects:** 11 of 11 rejected: a `std::expected`, the result of a `[[nodiscard]]` function, a
  value of a `[[nodiscard]]` type, a member function result, through a `using` declaration,
  through a reference to `std::ignore`, inside a lambda, a template and a macro, an explicit call
  of the operator and the result of `std::invoke`.
- **Correct forms:** 14 of 14 accepted, among them `std::tie(key, std::ignore) =`, the
  assignment of `std::expected`, `std::string`, `std::optional` and of an own class, an own
  variable named `ignore`, a string, a comment and `NOLINT(bugprone-unsafe-functions)` with its
  reason. Inside `std::tie`, the call happens in `<tuple>`, a system header that clang-tidy does
  not report (with `--system-headers`, the diagnostic lands there).
- **Mutants of the gate**, all failed by the test: without the entry (0 of 11), the `std::ignore`
  variable instead of the operator (0 of 11: the check matches functions), without the `std`
  namespace (0 of 11) and any assignment operator of `std` (4 correct forms rejected).
  **Equivalent:** the regex without anchors; no other name in the corpus contains
  `_Swallow_assign::operator=`.
- **Scope:** the check sees the operator, not the value, so it rejects `std::ignore =` on any
  value. A deliberate discard, never of a `std::expected`, is a `NOLINT` with its reason
  ([C++23 rules](cpp23-rules.md#errors)).
- **Limits:** `std::_Swallow_assign` is internal to libstdc++; if the name changes, the test
  fails instead of passing in silence. Not verified with libc++. These forms pass every tool (the
  full `core/.clang-tidy`, and GCC 16.2.0 and Clang 22.1.2 with `-Wall -Wextra`) and are left to
  review: a variable never read (`[[maybe_unused]]`, or read only by a cast to `void`), an own
  sink type, and `std::tie(std::ignore) =` on a tuple built for the purpose.
- **Verdict:** it enters `lint`.
