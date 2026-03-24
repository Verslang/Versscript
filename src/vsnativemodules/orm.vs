// ============================================================================
// Versscript Native Module — orm
// Database ORM — models, queries, migrations, relations
// Works with the built-in db module for SQLite/file-based storage
//
// Usage:
//   import orm
//
//   var db = orm.connect("mydb.json")
//   var User = db.model("User", {
//       name: { type: "string", required: true },
//       email: { type: "string", unique: true },
//       age: { type: "number", default: 0 }
//   })
//   User.create({ name: "Alice", email: "alice@example.com", age: 30 })
//   var users = User.find({ age: { $gt: 18 } })
// ============================================================================

<settings: commentMode=javascript>

// ---- Internal storage ----
var _databases = {}

// ---- Schema Validator ----
class SchemaValidator {
    init(schema) {
        this.schema = schema
    }

    validate(data) {
        var errors = []
        foreach (field in keys(this.schema)) {
            var rule = this.schema[field]
            var value = hasProperty(data, field) ? data[field] : null

            // Required check
            if (rule.required == true && (value == null || value == "")) {
                errors.push("Field '" + field + "' is required")
                continue
            }

            if (value == null) { continue }

            // Type check
            if (rule.type != null) {
                var actualType = typeof(value)
                if (rule.type == "number" && actualType != "integer" && actualType != "float") {
                    errors.push("Field '" + field + "' must be a number")
                } else if (rule.type == "string" && actualType != "string") {
                    errors.push("Field '" + field + "' must be a string")
                } else if (rule.type == "boolean" && actualType != "boolean") {
                    errors.push("Field '" + field + "' must be a boolean")
                } else if (rule.type == "array" && actualType != "array") {
                    errors.push("Field '" + field + "' must be an array")
                }
            }

            // Min/Max for numbers
            if (rule.min != null && value < rule.min) {
                errors.push("Field '" + field + "' must be >= " + toString(rule.min))
            }
            if (rule.max != null && value > rule.max) {
                errors.push("Field '" + field + "' must be <= " + toString(rule.max))
            }

            // Min/Max length for strings
            if (rule.minLength != null && length(toString(value)) < rule.minLength) {
                errors.push("Field '" + field + "' must be at least " + toString(rule.minLength) + " chars")
            }
            if (rule.maxLength != null && length(toString(value)) > rule.maxLength) {
                errors.push("Field '" + field + "' must be at most " + toString(rule.maxLength) + " chars")
            }

            // Enum check
            if (rule.enum != null) {
                var found = false
                for (var i = 0; i < length(rule.enum); i++) {
                    if (rule.enum[i] == value) { found = true; break }
                }
                if (!found) {
                    errors.push("Field '" + field + "' must be one of: " + toString(rule.enum))
                }
            }

            // Pattern (regex) check
            if (rule.pattern != null) {
                var re = regex.compile(rule.pattern)
                if (!regex.test(re, toString(value))) {
                    errors.push("Field '" + field + "' does not match pattern: " + rule.pattern)
                }
            }
        }
        return errors
    }

    applyDefaults(data) {
        var result = {}
        foreach (key in keys(data)) { result[key] = data[key] }
        foreach (field in keys(this.schema)) {
            if (!hasProperty(result, field) || result[field] == null) {
                if (this.schema[field].default != null) {
                    result[field] = this.schema[field].default
                }
            }
        }
        return result
    }
}

// ---- Query Builder ----
class QueryBuilder {
    init(collection) {
        this._collection = collection
        this._filters = []
        this._sortField = null
        this._sortOrder = 1
        this._limitNum = -1
        this._skipNum = 0
        this._selectFields = null
    }

    where(field, op, value) {
        this._filters.push({ field: field, op: op, value: value })
        return this
    }

    sort(field, order) {
        this._sortField = field
        this._sortOrder = order != null ? order : 1
        return this
    }

    limit(n) {
        this._limitNum = n
        return this
    }

    skip(n) {
        this._skipNum = n
        return this
    }

    select(fields) {
        this._selectFields = fields
        return this
    }

    _matchesFilters(record) {
        for (var i = 0; i < length(this._filters); i++) {
            var f = this._filters[i]
            var val = hasProperty(record, f.field) ? record[f.field] : null

            if (f.op == "==" || f.op == "eq") {
                if (val != f.value) { return false }
            } else if (f.op == "!=" || f.op == "ne") {
                if (val == f.value) { return false }
            } else if (f.op == ">" || f.op == "gt") {
                if (val <= f.value) { return false }
            } else if (f.op == ">=" || f.op == "gte") {
                if (val < f.value) { return false }
            } else if (f.op == "<" || f.op == "lt") {
                if (val >= f.value) { return false }
            } else if (f.op == "<=" || f.op == "lte") {
                if (val > f.value) { return false }
            } else if (f.op == "contains") {
                if (toString(val).indexOf(toString(f.value)) < 0) { return false }
            } else if (f.op == "startsWith") {
                if (!toString(val).startsWith(toString(f.value))) { return false }
            } else if (f.op == "endsWith") {
                if (!toString(val).endsWith(toString(f.value))) { return false }
            } else if (f.op == "in") {
                var found = false
                for (var j = 0; j < length(f.value); j++) {
                    if (f.value[j] == val) { found = true; break }
                }
                if (!found) { return false }
            } else if (f.op == "exists") {
                if (f.value == true && val == null) { return false }
                if (f.value == false && val != null) { return false }
            }
        }
        return true
    }

    _applySelect(record) {
        if (this._selectFields == null) { return record }
        var result = {}
        for (var i = 0; i < length(this._selectFields); i++) {
            var field = this._selectFields[i]
            if (hasProperty(record, field)) {
                result[field] = record[field]
            }
        }
        return result
    }

    exec() {
        var records = this._collection._records
        var result = []

        // Filter
        for (var i = 0; i < length(records); i++) {
            if (this._matchesFilters(records[i])) {
                result.push(records[i])
            }
        }

        // Sort
        if (this._sortField != null) {
            var field = this._sortField
            var order = this._sortOrder
            result = result.sort(func(a, b) {
                var va = hasProperty(a, field) ? a[field] : null
                var vb = hasProperty(b, field) ? b[field] : null
                if (va < vb) { return -1 * order }
                if (va > vb) { return 1 * order }
                return 0
            })
        }

        // Skip
        if (this._skipNum > 0) {
            result = result.slice(this._skipNum)
        }

        // Limit
        if (this._limitNum > 0) {
            result = result.slice(0, this._limitNum)
        }

        // Select
        if (this._selectFields != null) {
            var selected = []
            for (var i = 0; i < length(result); i++) {
                selected.push(this._applySelect(result[i]))
            }
            result = selected
        }

        return result
    }

    first() {
        this._limitNum = 1
        var r = this.exec()
        return length(r) > 0 ? r[0] : null
    }

    count() {
        return length(this.exec())
    }

    exists() {
        return this.count() > 0
    }
}

// ---- Model (Collection) ----
class Collection {
    init(name, schema, db) {
        this.name = name
        this._schema = schema
        this._validator = new SchemaValidator(schema)
        this._db = db
        this._records = []
        this._nextId = 1
        this._hooks = { beforeCreate: [], afterCreate: [], beforeUpdate: [], afterUpdate: [], beforeDelete: [], afterDelete: [] }
        this._indexes = {}
    }

    // Hooks
    hook(event, fn) {
        if (hasProperty(this._hooks, event)) {
            this._hooks[event].push(fn)
        }
        return this
    }

    _runHooks(event, data) {
        var hooks = this._hooks[event]
        for (var i = 0; i < length(hooks); i++) {
            hooks[i](data)
        }
    }

    // CRUD
    create(data) {
        // Apply defaults
        var record = this._validator.applyDefaults(data)
        
        // Validate
        var errors = this._validator.validate(record)
        if (length(errors) > 0) {
            throw "Validation failed for " + this.name + ": " + errors.join(", ")
        }

        // Check unique constraints
        foreach (field in keys(this._schema)) {
            if (this._schema[field].unique == true && hasProperty(record, field)) {
                for (var i = 0; i < length(this._records); i++) {
                    if (this._records[i][field] == record[field]) {
                        throw "Unique constraint violation on " + this.name + "." + field
                    }
                }
            }
        }

        this._runHooks("beforeCreate", record)

        record._id = this._nextId
        this._nextId = this._nextId + 1
        record._createdAt = time.now()
        record._updatedAt = time.now()
        this._records.push(record)

        this._runHooks("afterCreate", record)
        this._db._save()
        return record
    }

    // Insert many records
    createMany(records) {
        var results = []
        for (var i = 0; i < length(records); i++) {
            results.push(this.create(records[i]))
        }
        return results
    }

    // Find with query conditions
    find(conditions) {
        if (conditions == null) { return this._records.slice(0) }
        var result = []
        for (var i = 0; i < length(this._records); i++) {
            var record = this._records[i]
            var matches = true
            foreach (field in keys(conditions)) {
                var cond = conditions[field]
                var val = hasProperty(record, field) ? record[field] : null

                if (typeof(cond) == "object") {
                    // Operators: $gt, $gte, $lt, $lte, $ne, $in, $contains
                    if (hasProperty(cond, "$gt") && !(val > cond["$gt"])) { matches = false }
                    if (hasProperty(cond, "$gte") && !(val >= cond["$gte"])) { matches = false }
                    if (hasProperty(cond, "$lt") && !(val < cond["$lt"])) { matches = false }
                    if (hasProperty(cond, "$lte") && !(val <= cond["$lte"])) { matches = false }
                    if (hasProperty(cond, "$ne") && val == cond["$ne"]) { matches = false }
                    if (hasProperty(cond, "$in")) {
                        var found = false
                        for (var j = 0; j < length(cond["$in"]); j++) {
                            if (cond["$in"][j] == val) { found = true }
                        }
                        if (!found) { matches = false }
                    }
                    if (hasProperty(cond, "$contains") && toString(val).indexOf(toString(cond["$contains"])) < 0) { matches = false }
                } else {
                    if (val != cond) { matches = false }
                }
                if (!matches) { break }
            }
            if (matches) { result.push(record) }
        }
        return result
    }

    // Find one
    findOne(conditions) {
        var results = this.find(conditions)
        return length(results) > 0 ? results[0] : null
    }

    // Find by ID
    findById(id) {
        for (var i = 0; i < length(this._records); i++) {
            if (this._records[i]._id == id) { return this._records[i] }
        }
        return null
    }

    // Query builder
    query() {
        return new QueryBuilder(this)
    }

    // Update
    update(conditions, updates) {
        var records = this.find(conditions)
        for (var i = 0; i < length(records); i++) {
            this._runHooks("beforeUpdate", records[i])
            foreach (key in keys(updates)) {
                records[i][key] = updates[key]
            }
            records[i]._updatedAt = time.now()
            // Validate after update
            var errors = this._validator.validate(records[i])
            if (length(errors) > 0) {
                throw "Validation failed after update: " + errors.join(", ")
            }
            this._runHooks("afterUpdate", records[i])
        }
        this._db._save()
        return length(records)
    }

    // Update by ID
    updateById(id, updates) {
        return this.update({ _id: id }, updates)
    }

    // Delete
    delete(conditions) {
        var toDelete = this.find(conditions)
        for (var i = 0; i < length(toDelete); i++) {
            this._runHooks("beforeDelete", toDelete[i])
        }
        var count = 0
        var remaining = []
        for (var i = 0; i < length(this._records); i++) {
            var shouldDelete = false
            for (var j = 0; j < length(toDelete); j++) {
                if (this._records[i]._id == toDelete[j]._id) {
                    shouldDelete = true
                    break
                }
            }
            if (shouldDelete) { count = count + 1 }
            else { remaining.push(this._records[i]) }
        }
        this._records = remaining
        for (var i = 0; i < length(toDelete); i++) {
            this._runHooks("afterDelete", toDelete[i])
        }
        this._db._save()
        return count
    }

    // Delete by ID
    deleteById(id) {
        return this.delete({ _id: id })
    }

    // Count
    count(conditions) {
        if (conditions == null) { return length(this._records) }
        return length(this.find(conditions))
    }

    // Aggregate
    sum(field, conditions) {
        var records = conditions != null ? this.find(conditions) : this._records
        var total = 0
        for (var i = 0; i < length(records); i++) {
            if (hasProperty(records[i], field)) { total = total + records[i][field] }
        }
        return total
    }

    avg(field, conditions) {
        var records = conditions != null ? this.find(conditions) : this._records
        if (length(records) == 0) { return 0 }
        return this.sum(field, conditions) / length(records)
    }

    min(field, conditions) {
        var records = conditions != null ? this.find(conditions) : this._records
        if (length(records) == 0) { return null }
        var minVal = records[0][field]
        for (var i = 1; i < length(records); i++) {
            if (records[i][field] < minVal) { minVal = records[i][field] }
        }
        return minVal
    }

    max(field, conditions) {
        var records = conditions != null ? this.find(conditions) : this._records
        if (length(records) == 0) { return null }
        var maxVal = records[0][field]
        for (var i = 1; i < length(records); i++) {
            if (records[i][field] > maxVal) { maxVal = records[i][field] }
        }
        return maxVal
    }

    groupBy(field) {
        var groups = {}
        for (var i = 0; i < length(this._records); i++) {
            var key = toString(this._records[i][field])
            if (!hasProperty(groups, key)) { groups[key] = [] }
            groups[key].push(this._records[i])
        }
        return groups
    }

    // Clear all records
    clear() {
        this._records = []
        this._nextId = 1
        this._db._save()
    }

    // Export to array
    toArray() {
        return this._records.slice(0)
    }
}

// ---- Database ----
class Database {
    init(path) {
        this.path = path
        this.collections = {}
        this._load()
    }

    _load() {
        if (file.exists(this.path)) {
            try {
                var data = json.parse(file.read(this.path))
                foreach (name in keys(data)) {
                    if (hasProperty(this.collections, name)) {
                        this.collections[name]._records = data[name].records
                        this.collections[name]._nextId = data[name].nextId
                    }
                }
            } catch (e) {
                // Start fresh if file is corrupt
            }
        }
    }

    _save() {
        var data = {}
        foreach (name in keys(this.collections)) {
            data[name] = {
                records: this.collections[name]._records,
                nextId: this.collections[name]._nextId
            }
        }
        file.write(this.path, json.stringify(data))
    }

    model(name, schema) {
        if (!hasProperty(this.collections, name)) {
            this.collections[name] = new Collection(name, schema, this)
        }
        this._load()
        return this.collections[name]
    }

    drop(name) {
        if (hasProperty(this.collections, name)) {
            this.collections[name].clear()
            delete this.collections[name]
            this._save()
        }
    }

    listCollections() {
        return keys(this.collections)
    }

    stats() {
        var result = {}
        foreach (name in keys(this.collections)) {
            result[name] = { count: this.collections[name].count() }
        }
        return result
    }
}

// ---- Factory ----
var connect = func(path) {
    if (hasProperty(_databases, path)) {
        return _databases[path]
    }
    var db = new Database(path)
    _databases[path] = db
    return db
}
