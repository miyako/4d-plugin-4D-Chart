//%attributes = {"invisible":true}
// File commands (Open 1002, Save 1003, Save as 1004, Import 1013, Export selection 1014,
// Export 1015) without dialogs: CT_SELECTDOC_SELFTEST answers Select document, in this order,
// with paths in <database folder>file_commands/ (see the comment at each step). Not part of
// test_all: without the variable a real dialog would open. Run in tool4d:
// CT_SELECTDOC_SELFTEST="<F>a.4dct|<F>a.4dct|<F>a.4dct|<F>b.png|<F>c.svg||<F>d" tool4d ... --startup-method=file_commands_test
// where <F> is the system path of that folder, ending with its separator.
var $folder : 4D.Folder
var $area; $area2; $area3; $rect; $oval; $error : Integer
var $json : Object
var $png : Blob

$folder:=Folder(fk database folder).folder("file_commands")
$folder.create()

$area:=CT New offscreen area
$rect:=CT Draw rectangle($area; 20; 20; 120; 80; 0)

CT DO COMMAND($area; 1004)  // Save as: a.4dct
ASSERT(CT Error=0)
ASSERT($folder.file("a.4dct").exists)
$json:=JSON Parse($folder.file("a.4dct").getText())
ASSERT($json#Null)

$oval:=CT Draw oval($area; 140; 20; 220; 80)
CT DO COMMAND($area; 1003)  // Save: the same file, no dialog
ASSERT(CT Error=0)

$area2:=CT New offscreen area
CT DO COMMAND($area2; 1002)  // Open: a.4dct
ASSERT(CT Error=0)
ASSERT(CT Count($area2; -1)=2)
CT DO COMMAND($area2; 1013)  // Import: a.4dct again, appended
ASSERT(CT Error=0)
ASSERT(CT Count($area2; -1)=4)

CT DO COMMAND($area; 1015)  // Export: b.png
ASSERT(CT Error=0)
$png:=$folder.file("b.png").getContent()
ASSERT((BLOB size($png)>8) && ($png{1}=0x0050) && ($png{2}=0x004E) && ($png{3}=0x0047))

CT SELECT($area; 0; 0)  // nothing selected: Export selection is unavailable
CT DO COMMAND($area; 1014)
$error:=CT Error
ASSERT($error=15)
CT SELECT($area; $rect; 1)
CT DO COMMAND($area; 1014)  // Export selection as: c.svg
ASSERT(CT Error=0)
ASSERT(Position("<svg"; $folder.file("c.svg").getText())>0)

CT DO COMMAND($area2; 1002)  // Open, cancelled (empty answer): error 20, document unchanged
$error:=CT Error
ASSERT($error=20)
ASSERT(CT Count($area2; -1)=4)

$area3:=CT New offscreen area
$rect:=CT Draw rectangle($area3; 0; 0; 10; 10; 0)
CT DO COMMAND($area3; 1003)  // Save without a path is Save as: d, given .4dct
ASSERT(CT Error=0)
ASSERT($folder.file("d.4dct").exists)

CT DELETE OFFSCREEN AREA($area)
CT DELETE OFFSCREEN AREA($area2)
CT DELETE OFFSCREEN AREA($area3)
$folder.delete(Delete with contents)
LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
