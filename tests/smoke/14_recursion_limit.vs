<settings: commentMode=javascript, maxCallDepth=200>
// Runaway recursion is a clean error, not a crash.
// expect-exit: 1
// expect-error: Maximum call depth exceeded (200
function down(n) { return down(n + 1) }
down(0)
