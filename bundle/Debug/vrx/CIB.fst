; File syntax :
; - lines beginning with ';' and empty lines are ignored
; - filenames are in "quotation marks"
; - do not remove the '/1', ..., '/4' section delimiters

[Files to sign]/1

;(1=in flash, 0=not in flash)

0 ".\1\CIB.vsa"
0 ".\1\demo.vso"
0 ".\15\lsys.lib"
0 ".\15\voyns.lib"
0 ".\15\lsys.lib"
[Security Level]/2

;(0=SECURED, 1=CONTROLLED, 2=DEFAULT)

0

[Certificate name & location]/3

".\Certif.crt"

[Notes]/4

