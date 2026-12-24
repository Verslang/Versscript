# Known limitations

Versscript 2.0 is a tree-walking interpreter. These are the things to know before relying on it:

- **Speed.** It runs code by walking the syntax tree. Fine for tools, servers and glue code; for number crunching, write that part in Verslang and call it from a `.vtile` file.
- **Object key order.** Objects are hash maps; `keys()` returns keys in no fixed order. Sort when the order matters.
- **Number printing.** Floats print with 6 significant digits (`10 / 3` prints `3.33333`) and integers beyond 2^53 lose precision when they become floats.
- **Regex matching.** `match` and `Regex.test` require the whole string to match; use `findAll` to search inside text.
- **Permissions are not complete.** File, socket and input access are checked; the global `http` object, `shell`/`exec`/`system` and `cpp.load` are not. See [Permissions](permissions.md).
- **Old pages.** [One-page reference](LANGUAGE_REFERENCE.md), [Module library](MODULES.md) and [Configuration files](SETTINGS.md) are the long 1.x reference pages. Most of their examples run; the ones that do not are fragments that need other files, a network, or a GUI. The pages in **Start**, **Language** and **Runtime** were rewritten for 2.0 and every example on them is tested.

Found something that is wrong? The docs live in `docs/` of the Versscript repository; run `tools/doctest.ps1` after changing them.
