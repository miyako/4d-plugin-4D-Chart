//%attributes = {"invisible":true}
// Manual sample (docs/manual/02-concepts.md). tools/gen_manual.py copies the lines between the markers into the
// manual; a line ending in "manual:hide" is run but not shown.
// manual:begin
var $area; $a; $b; $type : Integer
var $left; $top; $right; $bottom : Real
$area:=CT New offscreen area
$a:=CT Draw rectangle($area; 10; 10; 60; 60; 0)
$b:=CT Draw oval($area; 100; 10; 150; 60)
$type:=CT Get object type($area; $b)  // the object's type code
CT SELECT($area; -1; 1)  // scope -1: every object; action 1: select
CT MOVE($area; 0; 20; 80)  // scope 0: the selected objects, moved as a group
CT GET BOUNDARY($area; 0; $left; $top; $right; $bottom)  // the selection's bounds: 20, 80, 160, 130
CT SELECT($area; $a; 0)  // a positive scope is one object ID; action 0: deselect
CT SIZE($area; 0; 80; 80)  // only the oval is still selected
// manual:end
ASSERT(CT Error=0)
ASSERT(($left=20) & ($top=80) & ($right=160) & ($bottom=130))
ASSERT(CT Count($area; 0)=1)
CT GET BOUNDARY($area; $b; $left; $top; $right; $bottom)
ASSERT(($right-$left)=80)
CT DELETE OFFSCREEN AREA($area)
