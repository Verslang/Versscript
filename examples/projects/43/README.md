# Project 43: Template Engine

A Jinja2-inspired template engine with variable interpolation, conditionals, loops, and comments.

## What You'll Learn

- Template parsing and rendering
- Recursive template processing
- Nested object resolution with dot notation
- Control flow in template languages

## How It Works

### Step 1: Comment Removal
Strip `{# comment #}` blocks before processing any other syntax.

### Step 2: Loop Processing
`{% for item in list %}...{% endfor %}` blocks are found, the list variable is resolved from context, and the body is rendered once per item with the loop variable injected.

### Step 3: Conditional Processing
`{% if condition %}...{% else %}...{% endif %}` evaluates the condition by resolving it from context. Truthy values render the if-body, falsy values render the else-body.

### Step 4: Variable Interpolation
`{{ variable }}` and `{{ obj.prop }}` are resolved using dot-notation traversal through the context object.

## Template Syntax

| Syntax | Description |
|--------|-------------|
| `{{ var }}` | Output a variable |
| `{{ obj.key }}` | Nested property access |
| `{% if cond %}` | Conditional block |
| `{% else %}` | Else branch |
| `{% endif %}` | End conditional |
| `{% for x in list %}` | Loop over array |
| `{% endfor %}` | End loop |
| `{# text #}` | Comment (removed) |
| `{{ loop.index }}` | Current loop index |
| `{{ loop.first }}` | Is first iteration |
| `{{ loop.last }}` | Is last iteration |

## Modules Used

- **file** — Load template and context files
- **string** — Template parsing, indexOf, substring, trim
- **json** — Parse context data

## Challenge

- Add template includes (`{% include "header.tpl" %}`)
- Add filters (`{{ name | upper }}`, `{{ price | currency }}`)
- Add template inheritance with blocks
