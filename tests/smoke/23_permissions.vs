<settings: commentMode=javascript>
// Dotted names grant only that permission; the most specific rule wins.
// expect-output: read ok
// expect-output: write denied
// expect-output: child deny ok
Permissions { allow file.read }
var me = file.read("tests/smoke/23_permissions.vs")
if (length(me) > 0) { println("read ok") }
try { file.write("perm_should_not_exist.txt", "x"); println("write allowed (BUG)") }
catch (e) { println("write denied") }
Permissions { allow file; deny file.delete }
try { file.delete("perm_should_not_exist.txt"); println("delete allowed (BUG)") }
catch (e) { if (contains(toString(e), "file.delete")) { println("child deny ok") } }
