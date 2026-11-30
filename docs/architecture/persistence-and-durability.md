# Persistence and durability

Owner: where each file the IDE owns lives, how it is written and how much text a crash can lose.
It closes lessons L04 and L13 ([lessons](../lessons-from-0.3.md)).

## Three classes, plus the build tree

The maintainer's decision of 2026-11-14 (DP-08). State and cache follow the
[XDG Base Directory Specification](https://specifications.freedesktop.org/basedir/latest/).

| Class | Where | What |
| --- | --- | --- |
| Workspace settings, shareable | `<root>/.kinein/` | what a colleague should receive through git |
| The person's state in the workspace | `$XDG_STATE_HOME/kinein-vectis/workspaces/<id>/` | session, drafts, local choices |
| Workspace cache | `$XDG_CACHE_HOME/kinein-vectis/workspaces/<id>/` | derived and re-creatable |
| Build tree | `<root>/.kinein/build/` | build output, with its own `.gitignore` |

- `<id>` derives from the canonical path of the root, and the state follows a workspace renamed on
  the same volume through the identity of the directory.
- Opening a folder without trust writes nothing in it.
- Each own file has an owner, a class and a schema version in a single catalog.
- **Each setting declares its scope**, the person's or the workspace's, since `.kinein/` arrives
  through git. A value of the person's scope found in `.kinein/` is ignored, with a notice. Trust,
  the network, where state and drafts live, and each defense of the
  [threat model](threat-model.md) are of the person's scope (the maintainer's decision of
  2026-11-26). VS Code splits its settings the same way: `application` and `machine` "can only be
  configured in user settings"
  ([contribution points](https://code.visualstudio.com/api/references/contribution-points#contributes.configuration)).

## Writing rules

| Rule | Origin |
| --- | --- |
| Atomic write: temporary file in the same directory, `fsync`, rename, `fsync` of the directory | RNF-DUR-02 |
| Write with the expected content: if the disk changed since the read, the write is refused with the conflict | IntelliJ IDEA 2026.3: the file is refreshed before each write (`FileDocumentManagerImpl.doSaveDocument`) |
| An own file: never through a link, never what is not a regular file | CWE-59, link following ([MITRE](https://cwe.mitre.org/data/definitions/59.html)) |
| A workspace file that is a link: the save writes its target, with the temporary file in the directory of the target, so the link stays | IntelliJ IDEA 2026.3 writes the path, which follows the link (`LocalFileSystemBase.getOutputStream`, `SafeFileOutputStream`); the maintainer's decision of 2026-11-26 |
| Own directories are created with mode 0700 and own files with 0600, the mode given at creation | A draft holds typed text, and with the umask 0002 that Pop!_OS 26.04 gives a session (`USERGROUPS_ENAB yes` in `/etc/login.defs`, applied by `pam_umask`; measured on 2026-11-30) `mkdir` gives 0775 and a new file 0664 (CWE-732, [MITRE](https://cwe.mitre.org/data/definitions/732.html)); the maintainer's decision of 2026-11-26 |
| Never overwrite a file that is not understood (a newer schema version): warn and preserve | The design of the core |
| Migration of the 0.3 `.kinein`: copy, read back, and only then remove | L13 |

```mermaid
sequenceDiagram
    participant S as storage / sys.fs
    participant D as directory of the destination
    S->>D: create a temporary file in the same directory
    S->>D: write the content, then fsync the file
    S->>D: rename the temporary file over the destination
    S->>D: fsync the directory
    Note over S,D: a crash at any step leaves the old file or the new one, never a mix
```

## Durability of typed text

- **The mistake to avoid** is L04: a debounce with no maximum delay, so the loss had no ceiling.
- **The rule:** the durability policy belongs to the core. Every delta the core accepts
  schedules the write of the draft with a **maximum delay**; a pause in the typing may bring the
  write forward, never push it past the delay.
- **The limit:** RNF-DUR-01, 2 s, the maintainer's decision of 2026-11-22
  ([non-functional requirements](../requirements/non-functional-requirements.md)).
- **The path:** the draft comes from the core's document, which owns the text
  ([editing engine](editing-engine.md)). The file is written by the core, with the guarded
  write above.
- **Acceptance:** `kill -9` on the UI and on the core after long typing with no pause, with
  the loss measured, and a mutant with no maximum delay that must fail.
