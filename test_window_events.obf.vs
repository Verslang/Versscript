
Permissions: file.write
func _dsLk(_dJ3g) { return _dJ3g + 9 }
let _qj = ("Hello from Versscript!\nThis file was opened via wind" + "ow.openAsync.\nClose this window to continue the test.")
let _ty = env.get(("TE" + "MP")) + ("\\versscript_w" + "indow_test.txt")
file.create(_ty, _qj)
print(("Created t" + "est file: ") + _ty)
print(("File " + "size: ") + toString(file.size(_ty)) + (" by" + "tes"))
var _dkyh = [411, 316, 179]
var _dB0u = _dkyh[0] + _dkyh[1]
print(("\nOpening file with" + " window.openAsync..."))
let _TN = window.openAsync(_ty)
print(("Proces" + "s PID: ") + toString(_TN.pid))
var _dGea = [747, 616, 532]
var _dcxO = _dGea[0] + _dGea[1]
sleep(1000)
let _wv = _TN.isRunning()
print(("Is run" + "ning: ") + toString(_wv))
var _dMgL = [207, 672, 215]
var _dXir = _dMgL[0] + _dMgL[1]
let _Ut = window.listWindows()
var _dqV9 = 206
if _dqV9 > 513 { _dqV9 = _dqV9 + 773 }
print(("\nAll visib" + "le windows (") + toString(len(_Ut)) + (" tot" + "al):"))
for (var _lp = 0; _lp < len(_Ut); _lp++) {
 let w = _Ut[_lp]
 let _S7 = w.title
 
 if contains(_S7, ("verss" + "cript")) || contains(_S7, ("windo" + "w_test")) || contains(_S7, ("Not" + "epad")) || contains(_S7, ("t" + "xt")) {
 print(("  " + "-> ") + _S7)
 }
}
print(("\nSearching for w" + "indow by title..."))
let _Xo = window.findByTitle(("versscript_window_" + "test.txt - Notepad"))
if _Xo != null {
 print(("Found w" + "indow: ") + _Xo.title)
 print(("Is vis" + "ible: ") + toString(_Xo.isVisible()))
 
 
 _Xo.focus()
 print(("Focused t" + "he window"))
 sleep(2000)
} else {
 
 _Xo = window.findByTitle(("versscript_windo" + "w_test - Notepad"))
 if _Xo != null {
 print(("Found window " + "(alt title): ") + _Xo.title)
 } else {
 print(("Could not find window by title (" + "different app may have opened it)"))
 }
}
print(("\n--- Close the opene" + "d file to continue ---"))
let exitCode = _TN.waitClose()
print(("\nWindow close" + "d! Exit code: ") + toString(exitCode))
let deleted = file.remove(_ty)
print(("Test file" + " deleted: ") + toString(deleted))
print(("File stil" + "l exists: ") + toString(file.exists(_ty)))
print(("\n=== Window Event" + " Test Complete ==="))
