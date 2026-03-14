# assert Module

Testing and assertion utilities. Also aliased as `test`.

```versscript
import assert
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `assert.equal(a, b)` | `bool` | Assert `a == b` |
| `assert.notEqual(a, b)` | `bool` | Assert `a != b` |
| `assert.isTrue(value)` | `bool` | Assert value is `true` |
| `assert.isFalse(value)` | `bool` | Assert value is `false` |
| `assert.isNull(value)` | `bool` | Assert value is `null` |
| `assert.throws(func)` | `bool` | Assert function throws an error |
| `assert.type(value, type)` | `bool` | Assert value is of given type |

## Examples

```versscript
import assert

assert.equal(1 + 1, 2)
assert.notEqual("a", "b")
assert.isTrue(10 > 5)
assert.isFalse(0 > 1)
assert.isNull(null)
assert.type("hello", "string")
assert.type(42, "int")

assert.throws(func() {
    error("boom")
})
```
