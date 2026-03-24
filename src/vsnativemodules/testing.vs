// ============================================================================
// Versscript Native Module — testing
// Full-featured testing framework with suites, assertions, mocking, benchmarks
//
// Usage:
//   import testing
//
//   testing.describe("Math operations", func() {
//       testing.it("should add numbers", func() {
//           testing.expect(1 + 1).toBe(2)
//       })
//       testing.it("should handle negatives", func() {
//           testing.expect(-1 + -1).toBe(-2)
//       })
//   })
//
//   testing.run()
// ============================================================================

<settings: commentMode=javascript>

// ---- Internal state ----
var suites = []
var currentSuite = null
var results = { passed: 0, failed: 0, skipped: 0, errors: [], duration: 0 }
var beforeEachFns = []
var afterEachFns = []
var beforeAllFns = []
var afterAllFns = []
var onlyMode = false
var mocks = {}

// ---- Expectation class ----
class Expectation {
    init(value) {
        this.value = value
        this.negated = false
    }

    get not() {
        this.negated = true
        return this
    }

    _assert(condition, msg) {
        var pass = this.negated ? !condition : condition
        if (!pass) {
            throw "Assertion failed: " + msg
        }
    }

    toBe(expected) {
        this._assert(this.value == expected,
            "Expected " + toString(this.value) + (this.negated ? " not " : " ") + "to be " + toString(expected))
    }

    toEqual(expected) {
        this._assert(toString(this.value) == toString(expected),
            "Expected " + toString(this.value) + (this.negated ? " not " : " ") + "to equal " + toString(expected))
    }

    toBeNull() {
        this._assert(this.value == null,
            "Expected " + toString(this.value) + (this.negated ? " not " : " ") + "to be null")
    }

    toBeTruthy() {
        this._assert(toBool(this.value) == true,
            "Expected " + toString(this.value) + (this.negated ? " not " : " ") + "to be truthy")
    }

    toBeFalsy() {
        this._assert(toBool(this.value) == false,
            "Expected " + toString(this.value) + (this.negated ? " not " : " ") + "to be falsy")
    }

    toBeGreaterThan(n) {
        this._assert(this.value > n,
            "Expected " + toString(this.value) + " to be greater than " + toString(n))
    }

    toBeLessThan(n) {
        this._assert(this.value < n,
            "Expected " + toString(this.value) + " to be less than " + toString(n))
    }

    toBeGreaterThanOrEqual(n) {
        this._assert(this.value >= n,
            "Expected " + toString(this.value) + " to be >= " + toString(n))
    }

    toBeLessThanOrEqual(n) {
        this._assert(this.value <= n,
            "Expected " + toString(this.value) + " to be <= " + toString(n))
    }

    toContain(item) {
        var found = false
        if (typeof(this.value) == "string") {
            found = this.value.indexOf(toString(item)) >= 0
        } else if (typeof(this.value) == "array") {
            for (var i = 0; i < length(this.value); i++) {
                if (this.value[i] == item) { found = true }
            }
        }
        this._assert(found,
            "Expected " + toString(this.value) + " to contain " + toString(item))
    }

    toHaveLength(n) {
        this._assert(length(this.value) == n,
            "Expected length " + toString(length(this.value)) + " to be " + toString(n))
    }

    toBeInstanceOf(cls) {
        this._assert(typeof(this.value) == toString(cls),
            "Expected instance of " + toString(cls))
    }

    toBeType(t) {
        this._assert(typeof(this.value) == t,
            "Expected type " + t + " but got " + typeof(this.value))
    }

    toMatch(pattern) {
        var re = regex.compile(pattern)
        this._assert(regex.test(re, toString(this.value)),
            "Expected " + toString(this.value) + " to match " + pattern)
    }

    toThrow() {
        var threw = false
        try {
            this.value()
        } catch (e) {
            threw = true
        }
        this._assert(threw, "Expected function to throw")
    }

    toBeCloseTo(expected, precision) {
        if (precision == null) { precision = 2 }
        var diff = math.abs(this.value - expected)
        var threshold = math.pow(10, -precision) / 2
        this._assert(diff < threshold,
            "Expected " + toString(this.value) + " to be close to " + toString(expected))
    }

    toBeBetween(low, high) {
        this._assert(this.value >= low && this.value <= high,
            "Expected " + toString(this.value) + " to be between " + toString(low) + " and " + toString(high))
    }

    toHaveProperty(key) {
        this._assert(hasProperty(this.value, key),
            "Expected object to have property '" + key + "'")
    }

    toBeEmpty() {
        this._assert(length(this.value) == 0,
            "Expected " + toString(this.value) + " to be empty")
    }

    toBeDefined() {
        this._assert(this.value != null,
            "Expected value to be defined")
    }
}

// ---- Suite/Test Definitions ----

// Create expect wrapper
var expect = func(val) {
    return new Expectation(val)
}

// Define a test suite
var describe = func(name, fn) {
    var suite = {
        name: name,
        tests: [],
        suites: [],
        only: false,
        skip: false,
        beforeEach: [],
        afterEach: [],
        beforeAll: [],
        afterAll: []
    }

    var parentSuite = currentSuite
    currentSuite = suite

    fn()

    currentSuite = parentSuite

    if (parentSuite != null) {
        parentSuite.suites.push(suite)
    } else {
        suites.push(suite)
    }
}

// Define a test
var it = func(name, fn) {
    if (currentSuite == null) {
        throw "it() must be called inside describe()"
    }
    currentSuite.tests.push({ name: name, fn: fn, only: false, skip: false })
}

// Alias for it
var test = it

// Skip a test
var xit = func(name, fn) {
    if (currentSuite == null) {
        throw "xit() must be called inside describe()"
    }
    currentSuite.tests.push({ name: name, fn: fn, only: false, skip: true })
}

// Only run this test
var fit = func(name, fn) {
    if (currentSuite == null) {
        throw "fit() must be called inside describe()"
    }
    onlyMode = true
    currentSuite.tests.push({ name: name, fn: fn, only: true, skip: false })
}

// Lifecycle hooks
var beforeEach = func(fn) {
    if (currentSuite != null) { currentSuite.beforeEach.push(fn) }
    else { beforeEachFns.push(fn) }
}

var afterEach = func(fn) {
    if (currentSuite != null) { currentSuite.afterEach.push(fn) }
    else { afterEachFns.push(fn) }
}

var beforeAll = func(fn) {
    if (currentSuite != null) { currentSuite.beforeAll.push(fn) }
    else { beforeAllFns.push(fn) }
}

var afterAll = func(fn) {
    if (currentSuite != null) { currentSuite.afterAll.push(fn) }
    else { afterAllFns.push(fn) }
}

// ---- Mock System ----

class Mock {
    init() {
        this.calls = []
        this.returnValues = []
        this.defaultReturn = null
        this.implementations = []
    }

    call() {
        this.calls.push(arguments)
        if (length(this.implementations) > 0) {
            var impl = this.implementations[length(this.implementations) - 1]
            return impl(arguments)
        }
        if (length(this.returnValues) > 0) {
            var val = this.returnValues[0]
            this.returnValues = this.returnValues.slice(1)
            return val
        }
        return this.defaultReturn
    }

    returns(val) {
        this.defaultReturn = val
        return this
    }

    returnsOnce(val) {
        this.returnValues.push(val)
        return this
    }

    implementsWith(fn) {
        this.implementations.push(fn)
        return this
    }

    get callCount() {
        return length(this.calls)
    }

    get lastCall() {
        if (length(this.calls) == 0) { return null }
        return this.calls[length(this.calls) - 1]
    }

    calledWith() {
        var expected = arguments
        for (var i = 0; i < length(this.calls); i++) {
            if (toString(this.calls[i]) == toString(expected)) { return true }
        }
        return false
    }

    reset() {
        this.calls = []
        this.returnValues = []
        this.implementations = []
    }
}

var createMock = func() {
    return new Mock()
}

// ---- Spy wraps a real function ----
var spy = func(fn) {
    var mock = new Mock()
    mock.implementsWith(func(args) {
        return fn(args)
    })
    return mock
}

// ---- Runner ----

var _runSuite = func(suite, indent) {
    if (indent == null) { indent = 0 }
    var prefix = ""
    for (var i = 0; i < indent; i++) { prefix = prefix + "  " }

    print(prefix + "📦 " + suite.name)

    // Run beforeAll
    for (var i = 0; i < length(suite.beforeAll); i++) {
        suite.beforeAll[i]()
    }

    // Run tests
    for (var i = 0; i < length(suite.tests); i++) {
        var t = suite.tests[i]

        if (t.skip) {
            print(prefix + "  ⏭ " + t.name + " (skipped)")
            results.skipped = results.skipped + 1
            continue
        }

        if (onlyMode && !t.only) {
            results.skipped = results.skipped + 1
            continue
        }

        // Run beforeEach hooks
        for (var j = 0; j < length(suite.beforeEach); j++) {
            suite.beforeEach[j]()
        }

        try {
            var start = time.now()
            t.fn()
            var elapsed = time.now() - start
            print(prefix + "  ✅ " + t.name + " (" + toString(elapsed) + "ms)")
            results.passed = results.passed + 1
        } catch (e) {
            print(prefix + "  ❌ " + t.name)
            print(prefix + "     " + toString(e))
            results.failed = results.failed + 1
            results.errors.push({ suite: suite.name, test: t.name, error: toString(e) })
        }

        // Run afterEach hooks
        for (var j = 0; j < length(suite.afterEach); j++) {
            suite.afterEach[j]()
        }
    }

    // Run nested suites
    for (var i = 0; i < length(suite.suites); i++) {
        _runSuite(suite.suites[i], indent + 1)
    }

    // Run afterAll
    for (var i = 0; i < length(suite.afterAll); i++) {
        suite.afterAll[i]()
    }
}

// Run all test suites
var run = func() {
    print("\n========== Test Runner ==========\n")
    var startTime = time.now()

    // Run global beforeAll
    for (var i = 0; i < length(beforeAllFns); i++) { beforeAllFns[i]() }

    // Run all suites
    for (var i = 0; i < length(suites); i++) {
        _runSuite(suites[i], 0)
    }

    // Run global afterAll
    for (var i = 0; i < length(afterAllFns); i++) { afterAllFns[i]() }

    results.duration = time.now() - startTime

    print("\n========== Results ==========")
    print("  Passed:  " + toString(results.passed))
    print("  Failed:  " + toString(results.failed))
    print("  Skipped: " + toString(results.skipped))
    print("  Total:   " + toString(results.passed + results.failed + results.skipped))
    print("  Time:    " + toString(results.duration) + "ms")

    if (results.failed > 0) {
        print("\n  ❌ FAILED TESTS:")
        for (var i = 0; i < length(results.errors); i++) {
            var e = results.errors[i]
            print("    " + e.suite + " > " + e.test + ": " + e.error)
        }
    } else {
        print("\n  ✅ All tests passed!")
    }

    return results
}

// ---- Benchmark ----
var benchmark = func(name, fn, iterations) {
    if (iterations == null) { iterations = 1000 }
    var start = time.now()
    for (var i = 0; i < iterations; i++) {
        fn()
    }
    var elapsed = time.now() - start
    var perOp = elapsed / iterations
    print("⏱ " + name + ": " + toString(elapsed) + "ms total, " + toString(perOp) + "ms/op (" + toString(iterations) + " iterations)")
    return { name: name, total: elapsed, perOp: perOp, iterations: iterations }
}

// ---- Quick assert helpers ----
var assert = func(cond, msg) {
    if (!cond) { throw "Assertion failed: " + (msg != null ? msg : "condition was false") }
}

var assertEqual = func(a, b, msg) {
    if (a != b) { throw "Assertion failed: " + toString(a) + " != " + toString(b) + (msg != null ? " (" + msg + ")" : "") }
}

var assertNotEqual = func(a, b, msg) {
    if (a == b) { throw "Assertion failed: " + toString(a) + " == " + toString(b) + (msg != null ? " (" + msg + ")" : "") }
}

var assertThrows = func(fn, msg) {
    var threw = false
    try { fn() } catch (e) { threw = true }
    if (!threw) { throw "Assertion failed: expected exception" + (msg != null ? " (" + msg + ")" : "") }
}

// Reset test state (for rerunning)
var reset = func() {
    suites = []
    currentSuite = null
    results = { passed: 0, failed: 0, skipped: 0, errors: [], duration: 0 }
    beforeEachFns = []
    afterEachFns = []
    beforeAllFns = []
    afterAllFns = []
    onlyMode = false
}
