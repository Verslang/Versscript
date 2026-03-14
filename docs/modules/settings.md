# settings Module

Application settings with profiles and persistence.

```versscript
import settings
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `settings.get(key, default?)` | `any` | Get setting value |
| `settings.set(key, value)` | `null` | Set setting value |
| `settings.load(path)` | `bool` | Load settings from JSON file |
| `settings.reload()` | `bool` | Reload from last loaded file |
| `settings.all()` | `object` | Get all settings as object |
| `settings.keys()` | `array` | List all setting keys |
| `settings.has(key)` | `bool` | Check if setting exists |
| `settings.profile(name)` | `null` | Switch to named profile |
| `settings.remove(key)` | `bool` | Remove a setting |

## Examples

```versscript
import settings

settings.load("prefs.json")
settings.set("theme", "dark")
settings.set("fontSize", 14)

println(settings.get("theme"))       § dark
println(settings.get("lang", "en"))  § en (default)
println(settings.all())
```

## See Also

- [config](config.md) — INI-style configuration
