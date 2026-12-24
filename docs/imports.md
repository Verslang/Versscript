# Imports and modules

## Built-in modules

```versscript
import math
import json
println(math.floor(2.7))
println(json.stringify([1, 2]))
```

```text
2
[1,2]
```

- `import name` makes the module available as `name` and also puts its functions directly in scope.
- `import name -as alias` (or `import name as alias`) uses another name.
- `import module:name` is the long form.

The [Module library](MODULES.md) lists every module. Common ones: `math`, `json`, `string`, `array`, `time`, `file`, `path`, `os`, `http`, `server`, `crypto`, `db`, `csv`, `regex`, `window`.

Some globals need no import at all: `Math`, `JSON`, `String`, `Regex`, `File`, `env`, `ARGV`.

## Your own files

`import file:"path.vs"` runs another script once and brings its functions, classes and variables into the current one. The path is relative to the importing file:

```versscript norun
// geometry.vs
func area(w, h) { return w * h }
```

```versscript norun
// main.vs
import file:"geometry.vs"
println(area(3, 4))      // 12
```

The imported file keeps its own comment style and settings; importing the same file twice runs it only once.

`require("./lib/helpers")` loads a file as an object: `var helpers = require("./lib/helpers")` then `helpers.format(...)`.

## Community modules

Modules shared by others are installed with `verss install @author:name` into `~/.versscript/modules/@author/name/` and imported with `import @author:name`. A project can keep its own copies in a `vs_modules/` folder, which is searched first.

## Runnable modules

A module whose folder contains `main.vs` (or `main.vtile`, `main.vlang`) can be run as a command:

```text norun
verss module docs:verss          the Versscript docs site, http://localhost:4412
verss module list                everything installed
```

The arguments after the name arrive as `ARGV`, and `env.get("VERS_MODULE_DIR")` is the module's own folder. The same command works from `vlang` and `vtile`, and modules written in Verslang are compiled automatically. See the Verslang docs, page "Modules and the docs site", for all details.
