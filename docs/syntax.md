# Syntax and comments

Statements end at the end of a line; `;` separates several statements on one line. Blocks use `{ }`.

```versscript
var a = 1
var b = 2; var c = 3
if (a < b) { println(a + b + c) }
```

```text
6
```

## Comments

The default comment style (`auto`) accepts all of these:

```versscript
// line comment
/* block
   comment */
# hash comment
§ section-sign comment
println("comments are ignored")
```

```text
comments are ignored
```

With `commentMode` set, only that language's comments count, which matters when `#` or `--` should mean something else:

| `commentMode` | Line comment | Block comment |
|---|---|---|
| `javascript`, `c`, `cpp`, `java`, `go`, `rust`, ... | `//` | `/* */` |
| `python`, `ruby`, `bash`, `powershell`, `yaml`, ... | `#` | |
| `lua`, `sql`, `haskell`, `ada` | `--` | |
| `versscript` | `§` | |

```versscript
<settings: commentMode=python>
# only hash comments now
println("python style")
```

```text
python style
```

## Names

Variable, function and class names use letters, digits and `_`, and cannot start with a digit. Many keywords (such as `add`, `replace`, `file`) can also be used as function or property names.

## Method chains over several lines

A line that starts with `.` continues the previous expression:

```versscript
var words = "c,a,b"
    .split(",")
println(join(sort(words), " "))
```

```text
a b c
```
