// ============================================================================
// Versscript Native Module — gameengine
// 2D Game Engine Framework — entities, components, physics, rendering, input
// Uses the built-in gui/window module for rendering and input module for controls
//
// Usage:
//   import gameengine
//
//   var game = gameengine.create("My Game", 800, 600)
//   var player = game.entity("Player")
//   player.addComponent("position", { x: 400, y: 300 })
//   player.addComponent("sprite", { width: 32, height: 32, color: "#FF0000" })
//   player.addComponent("velocity", { vx: 0, vy: 0 })
//   player.addComponent("collider", { width: 32, height: 32 })
//
//   game.system("movement", func(entities, dt) {
//       foreach (e in entities) {
//           if (e.has("position") && e.has("velocity")) {
//               e.get("position").x = e.get("position").x + e.get("velocity").vx * dt
//               e.get("position").y = e.get("position").y + e.get("velocity").vy * dt
//           }
//       }
//   })
//
//   game.onUpdate(func(dt) {
//       if (input.isKeyPressed(input.keys.W)) { player.get("velocity").vy = -200 }
//   })
//
//   game.start()
// ============================================================================

<settings: commentMode=javascript>

// ---- Vector2 class ----
class Vector2 {
    init(x, y) {
        this.x = x != null ? x : 0
        this.y = y != null ? y : 0
    }

    add(other) { return new Vector2(this.x + other.x, this.y + other.y) }
    sub(other) { return new Vector2(this.x - other.x, this.y - other.y) }
    mul(scalar) { return new Vector2(this.x * scalar, this.y * scalar) }
    div(scalar) { return new Vector2(this.x / scalar, this.y / scalar) }

    magnitude() { return math.sqrt(this.x * this.x + this.y * this.y) }
    
    normalized() {
        var mag = this.magnitude()
        if (mag == 0) { return new Vector2(0, 0) }
        return this.div(mag)
    }
    
    dot(other) { return this.x * other.x + this.y * other.y }
    
    distance(other) {
        var dx = this.x - other.x
        var dy = this.y - other.y
        return math.sqrt(dx * dx + dy * dy)
    }

    angle() { return math.atan2(this.y, this.x) }
    
    rotate(angle) {
        var cos = math.cos(angle)
        var sin = math.sin(angle)
        return new Vector2(this.x * cos - this.y * sin, this.x * sin + this.y * cos)
    }

    lerp(target, t) {
        return new Vector2(
            this.x + (target.x - this.x) * t,
            this.y + (target.y - this.y) * t
        )
    }

    clone() { return new Vector2(this.x, this.y) }
    toString() { return "(" + toString(this.x) + ", " + toString(this.y) + ")" }
}

var vec2 = func(x, y) { return new Vector2(x, y) }

// ---- Rectangle class (for bounds/colliders) ----
class Rect {
    init(x, y, w, h) {
        this.x = x
        this.y = y
        this.width = w
        this.height = h
    }

    contains(px, py) {
        return px >= this.x && px <= this.x + this.width && py >= this.y && py <= this.y + this.height
    }

    intersects(other) {
        return !(this.x + this.width < other.x || other.x + other.width < this.x ||
                 this.y + this.height < other.y || other.y + other.height < this.y)
    }

    center() { return vec2(this.x + this.width / 2, this.y + this.height / 2) }
}

// ---- Color utility ----
var Color = {
    red: "#FF0000",
    green: "#00FF00",
    blue: "#0000FF",
    white: "#FFFFFF",
    black: "#000000",
    yellow: "#FFFF00",
    cyan: "#00FFFF",
    magenta: "#FF00FF",
    orange: "#FFA500",
    purple: "#800080",
    gray: "#808080",
    transparent: "#00000000",

    rgb: func(r, g, b) {
        var toHex = func(n) {
            var hex = "0123456789ABCDEF"
            return hex[math.floor(n / 16)] + hex[n % 16]
        }
        return "#" + toHex(r) + toHex(g) + toHex(b)
    },

    lerp: func(c1, c2, t) {
        // Simple hex color lerp
        return c1 // Simplified, full implementation would parse hex
    }
}

// ---- Entity class ----
class Entity {
    init(name, engine) {
        this.name = name
        this.id = engine._nextEntityId
        engine._nextEntityId = engine._nextEntityId + 1
        this.components = {}
        this.tags = []
        this.active = true
        this.layer = 0
        this._engine = engine
    }

    addComponent(name, data) {
        this.components[name] = data
        return this
    }

    removeComponent(name) {
        if (hasProperty(this.components, name)) {
            delete this.components[name]
        }
        return this
    }

    get(name) {
        return hasProperty(this.components, name) ? this.components[name] : null
    }

    has(name) {
        return hasProperty(this.components, name)
    }

    addTag(tag) {
        this.tags.push(tag)
        return this
    }

    hasTag(tag) {
        for (var i = 0; i < length(this.tags); i++) {
            if (this.tags[i] == tag) { return true }
        }
        return false
    }

    destroy() {
        this.active = false
    }

    // Helper: get bounding rect
    bounds() {
        var pos = this.get("position")
        var col = this.get("collider")
        if (pos == null || col == null) { return null }
        var ox = col.offsetX != null ? col.offsetX : 0
        var oy = col.offsetY != null ? col.offsetY : 0
        return new Rect(pos.x + ox, pos.y + oy, col.width, col.height)
    }
}

// ---- Scene class ----
class Scene {
    init(name) {
        this.name = name
        this.entities = []
        this.onEnter = null
        this.onExit = null
        this.onUpdate = null
        this.onRender = null
        this.data = {}
    }
}

// ---- Tween class ----
class Tween {
    init(target, property, from, to, duration, easing) {
        this.target = target
        this.property = property
        this.from = from
        this.to = to
        this.duration = duration
        this.elapsed = 0
        this.easing = easing != null ? easing : "linear"
        this.done = false
        this.onComplete = null
        this.loop = false
        this.yoyo = false
        this._direction = 1
    }

    _ease(t) {
        if (this.easing == "linear") { return t }
        if (this.easing == "easeIn") { return t * t }
        if (this.easing == "easeOut") { return t * (2 - t) }
        if (this.easing == "easeInOut") { return t < 0.5 ? 2 * t * t : -1 + (4 - 2 * t) * t }
        if (this.easing == "bounce") {
            if (t < 1 / 2.75) { return 7.5625 * t * t }
            if (t < 2 / 2.75) { t = t - 1.5 / 2.75; return 7.5625 * t * t + 0.75 }
            if (t < 2.5 / 2.75) { t = t - 2.25 / 2.75; return 7.5625 * t * t + 0.9375 }
            t = t - 2.625 / 2.75; return 7.5625 * t * t + 0.984375
        }
        if (this.easing == "elastic") {
            if (t == 0 || t == 1) { return t }
            return -math.pow(2, 10 * (t - 1)) * math.sin((t - 1.1) * 5 * math.PI)
        }
        return t
    }

    update(dt) {
        if (this.done) { return }
        this.elapsed = this.elapsed + dt * this._direction

        var progress = this.elapsed / this.duration
        if (progress > 1) { progress = 1 }
        if (progress < 0) { progress = 0 }

        var easedT = this._ease(progress)
        this.target[this.property] = this.from + (this.to - this.from) * easedT

        if (progress >= 1) {
            if (this.yoyo) {
                this._direction = this._direction * -1
                if (this._direction == 1 && !this.loop) { this.done = true }
            } else if (this.loop) {
                this.elapsed = 0
            } else {
                this.done = true
                if (this.onComplete != null) { this.onComplete() }
            }
        }
    }
}

// ---- Particle class ----
class Particle {
    init(x, y, config) {
        this.x = x
        this.y = y
        this.vx = config.vx != null ? config.vx : 0
        this.vy = config.vy != null ? config.vy : 0
        this.life = config.life != null ? config.life : 1
        this.maxLife = this.life
        this.size = config.size != null ? config.size : 4
        this.color = config.color != null ? config.color : Color.white
        this.gravity = config.gravity != null ? config.gravity : 0
        this.decay = config.decay != null ? config.decay : 1
    }

    update(dt) {
        this.x = this.x + this.vx * dt
        this.y = this.y + this.vy * dt
        this.vy = this.vy + this.gravity * dt
        this.life = this.life - dt
        this.size = this.size * this.decay
    }

    get alive() { return this.life > 0 }
}

// ---- Particle Emitter ----
class ParticleEmitter {
    init(x, y, config) {
        this.x = x
        this.y = y
        this.config = config
        this.particles = []
        this.rate = config.rate != null ? config.rate : 10
        this._timer = 0
        this.active = true
    }

    emit(count) {
        for (var i = 0; i < count; i++) {
            var angle = random.float(0, math.PI * 2)
            var speed = random.float(
                this.config.speedMin != null ? this.config.speedMin : 50,
                this.config.speedMax != null ? this.config.speedMax : 150
            )
            var p = new Particle(this.x, this.y, {
                vx: math.cos(angle) * speed,
                vy: math.sin(angle) * speed,
                life: this.config.life != null ? this.config.life : 1,
                size: this.config.size != null ? this.config.size : 4,
                color: this.config.color != null ? this.config.color : Color.white,
                gravity: this.config.gravity != null ? this.config.gravity : 0,
                decay: this.config.decay != null ? this.config.decay : 0.98
            })
            this.particles.push(p)
        }
    }

    update(dt) {
        if (this.active) {
            this._timer = this._timer + dt
            var interval = 1.0 / this.rate
            while (this._timer >= interval) {
                this.emit(1)
                this._timer = this._timer - interval
            }
        }
        // Update particles
        var alive = []
        for (var i = 0; i < length(this.particles); i++) {
            this.particles[i].update(dt)
            if (this.particles[i].alive) { alive.push(this.particles[i]) }
        }
        this.particles = alive
    }
}

// ---- Timer ----
class Timer {
    init(delay, callback, repeat) {
        this.delay = delay
        this.callback = callback
        this.repeat = repeat != null ? repeat : false
        this.elapsed = 0
        this.done = false
    }

    update(dt) {
        if (this.done) { return }
        this.elapsed = this.elapsed + dt
        if (this.elapsed >= this.delay) {
            this.callback()
            if (this.repeat) {
                this.elapsed = this.elapsed - this.delay
            } else {
                this.done = true
            }
        }
    }
}

// ---- Camera ----
class Camera {
    init(x, y) {
        this.x = x != null ? x : 0
        this.y = y != null ? y : 0
        this.zoom = 1
        this.rotation = 0
        this.target = null
        this.smoothing = 0.1
        this.bounds = null
    }

    follow(entity) {
        this.target = entity
    }

    update(dt) {
        if (this.target != null && this.target.has("position")) {
            var pos = this.target.get("position")
            this.x = this.x + (pos.x - this.x) * this.smoothing
            this.y = this.y + (pos.y - this.y) * this.smoothing
        }
        if (this.bounds != null) {
            if (this.x < this.bounds.x) { this.x = this.bounds.x }
            if (this.y < this.bounds.y) { this.y = this.bounds.y }
            if (this.x > this.bounds.x + this.bounds.width) { this.x = this.bounds.x + this.bounds.width }
            if (this.y > this.bounds.y + this.bounds.height) { this.y = this.bounds.y + this.bounds.height }
        }
    }

    worldToScreen(wx, wy) {
        return vec2((wx - this.x) * this.zoom, (wy - this.y) * this.zoom)
    }

    screenToWorld(sx, sy) {
        return vec2(sx / this.zoom + this.x, sy / this.zoom + this.y)
    }
}

// ---- Tilemap ----
class Tilemap {
    init(tileWidth, tileHeight) {
        this.tileWidth = tileWidth
        this.tileHeight = tileHeight
        this.layers = []
        this.tileData = {}
    }

    addLayer(name, data) {
        this.layers.push({ name: name, data: data, visible: true })
        return this
    }

    setTile(layer, x, y, value) {
        if (layer < length(this.layers)) {
            if (!hasProperty(this.layers[layer].data, toString(y))) {
                this.layers[layer].data[toString(y)] = {}
            }
            this.layers[layer].data[toString(y)][toString(x)] = value
        }
    }

    getTile(layer, x, y) {
        if (layer < length(this.layers)) {
            var row = this.layers[layer].data[toString(y)]
            if (row != null) { return row[toString(x)] }
        }
        return null
    }

    worldToTile(wx, wy) {
        return vec2(math.floor(wx / this.tileWidth), math.floor(wy / this.tileHeight))
    }

    tileToWorld(tx, ty) {
        return vec2(tx * this.tileWidth, ty * this.tileHeight)
    }
}

// ---- Game Engine ----
class GameEngine {
    init(title, width, height) {
        this.title = title
        this.width = width
        this.height = height
        this.entities = []
        this.systems = []
        this.scenes = {}
        this.currentScene = null
        this.tweens = []
        this.timers = []
        this.camera = new Camera(0, 0)
        this.running = false
        this.fps = 60
        this.dt = 0
        this.frameCount = 0
        this._nextEntityId = 1
        this._updateCallbacks = []
        this._renderCallbacks = []
        this._keyDownCallbacks = {}
        this._collisionCallbacks = []
        this.debug = false
        this.backgroundColor = Color.black
        this.gravity = vec2(0, 0)
    }

    // Entity management
    entity(name) {
        var e = new Entity(name, this)
        this.entities.push(e)
        return e
    }

    findEntity(name) {
        for (var i = 0; i < length(this.entities); i++) {
            if (this.entities[i].name == name && this.entities[i].active) { return this.entities[i] }
        }
        return null
    }

    findEntitiesByTag(tag) {
        var result = []
        for (var i = 0; i < length(this.entities); i++) {
            if (this.entities[i].active && this.entities[i].hasTag(tag)) { result.push(this.entities[i]) }
        }
        return result
    }

    // Systems
    system(name, fn, priority) {
        this.systems.push({ name: name, fn: fn, priority: priority != null ? priority : 0, active: true })
        // Sort by priority
        this.systems = this.systems.sort(func(a, b) { return a.priority - b.priority })
    }

    // Scenes
    scene(name) {
        var s = new Scene(name)
        this.scenes[name] = s
        return s
    }

    loadScene(name) {
        if (this.currentScene != null && this.currentScene.onExit != null) {
            this.currentScene.onExit()
        }
        this.currentScene = this.scenes[name]
        if (this.currentScene != null && this.currentScene.onEnter != null) {
            this.currentScene.onEnter()
        }
    }

    // Tweens
    tween(target, property, from, to, duration, easing) {
        var t = new Tween(target, property, from, to, duration, easing)
        this.tweens.push(t)
        return t
    }

    // Timers
    delay(seconds, callback) {
        var t = new Timer(seconds, callback, false)
        this.timers.push(t)
        return t
    }

    interval(seconds, callback) {
        var t = new Timer(seconds, callback, true)
        this.timers.push(t)
        return t
    }

    // Callbacks
    onUpdate(fn) { this._updateCallbacks.push(fn) }
    onRender(fn) { this._renderCallbacks.push(fn) }

    onKey(key, fn) {
        this._keyDownCallbacks[key] = fn
    }

    onCollision(tag1, tag2, fn) {
        this._collisionCallbacks.push({ tag1: tag1, tag2: tag2, fn: fn })
    }

    // Collision checking
    _checkCollisions() {
        for (var c = 0; c < length(this._collisionCallbacks); c++) {
            var cb = this._collisionCallbacks[c]
            var group1 = this.findEntitiesByTag(cb.tag1)
            var group2 = this.findEntitiesByTag(cb.tag2)
            for (var i = 0; i < length(group1); i++) {
                for (var j = 0; j < length(group2); j++) {
                    if (group1[i].id == group2[j].id) { continue }
                    var b1 = group1[i].bounds()
                    var b2 = group2[j].bounds()
                    if (b1 != null && b2 != null && b1.intersects(b2)) {
                        cb.fn(group1[i], group2[j])
                    }
                }
            }
        }
    }

    // Particle emitters
    emitter(x, y, config) {
        return new ParticleEmitter(x, y, config)
    }

    // Main update loop (called each frame)
    _update(dt) {
        this.dt = dt
        this.frameCount = this.frameCount + 1

        // Update systems
        for (var i = 0; i < length(this.systems); i++) {
            if (this.systems[i].active) {
                this.systems[i].fn(this.entities, dt)
            }
        }

        // Update tweens
        var activeTweens = []
        for (var i = 0; i < length(this.tweens); i++) {
            this.tweens[i].update(dt)
            if (!this.tweens[i].done) { activeTweens.push(this.tweens[i]) }
        }
        this.tweens = activeTweens

        // Update timers
        var activeTimers = []
        for (var i = 0; i < length(this.timers); i++) {
            this.timers[i].update(dt)
            if (!this.timers[i].done) { activeTimers.push(this.timers[i]) }
        }
        this.timers = activeTimers

        // Update camera
        this.camera.update(dt)

        // Check collisions
        this._checkCollisions()

        // Callbacks
        for (var i = 0; i < length(this._updateCallbacks); i++) {
            this._updateCallbacks[i](dt)
        }

        // Scene update
        if (this.currentScene != null && this.currentScene.onUpdate != null) {
            this.currentScene.onUpdate(dt)
        }

        // Remove dead entities
        var alive = []
        for (var i = 0; i < length(this.entities); i++) {
            if (this.entities[i].active) { alive.push(this.entities[i]) }
        }
        this.entities = alive
    }

    // Start the game (console-based loop for now)
    start() {
        print("🎮 Starting " + this.title + " (" + toString(this.width) + "x" + toString(this.height) + ")")
        this.running = true
        var targetDt = 1.0 / this.fps
        var lastTime = time.now()

        while (this.running) {
            var now = time.now()
            var dt = (now - lastTime) / 1000.0
            lastTime = now

            if (dt > 0.1) { dt = 0.1 }

            this._update(dt)

            // Simple frame timing
            sleep(math.floor(targetDt * 1000))
        }
        print("🎮 Game stopped")
    }

    stop() {
        this.running = false
    }
}

// ---- Factory ----
var create = func(title, width, height) {
    return new GameEngine(title, width, height)
}
