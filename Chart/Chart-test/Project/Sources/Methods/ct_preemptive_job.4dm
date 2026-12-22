//%attributes = {"invisible":true,"preemptive":"capable"}
#DECLARE($worker : Integer)
var $area; $copy; $chart; $i; $pw; $ph : Integer
var $picture : Picture
var $failure : Text

ARRAY TEXT($cat; 3)
ARRAY TEXT($ser; 2)
ARRAY REAL($val; 6)
$cat{1}:="A"
$cat{2}:="B"
$cat{3}:="C"
$ser{1}:="One"
$ser{2}:="Two"

For ($i; 1; 25)
	If ($failure="")
		For ($pw; 1; 6)
			$val{$pw}:=$worker*$i+$pw
		End for 
		$area:=CT New offscreen area
		$chart:=CT Chart arrays($area; 1+($i%4); 1; $cat; $ser; $val)
		CT SET DOCUMENT SIZE($area; 400; 300)
		$picture:=CT Area to picture($area; -2)
		PICTURE PROPERTIES($picture; $pw; $ph)
		$copy:=CT New offscreen area
		CT PICTURE TO AREA($copy; $picture)
		Case of 
			: (CT Error#0)
				$failure:="error "+String(CT Error)
			: ($chart=0) | ($pw=0)
				$failure:="no chart or picture"
			: (CT Count($copy; -1)#1)
				$failure:="round trip count "+String(CT Count($copy; -1))
			: (CT Get chart type($copy; CT Get ID($copy; -1; 1))#(1+($i%4)))
				$failure:="round trip type"
		End case 
		CT DELETE OFFSCREEN AREA($copy)
		CT DELETE OFFSCREEN AREA($area)
	End if 
End for 

// Page Setup, printing and the file dialogs are UI: refused in a preemptive process
If ($failure="")
	$area:=CT New offscreen area
	For each ($i; [1008; 1009; 1004])
		CT DO COMMAND($area; $i)
		If (CT Error#4)
			$failure:=$failure+"command "+String($i)+" from preemptive returned "+String(CT Error)+"; "
		End if 
	End for each 
	CT DELETE OFFSCREEN AREA($area)
End if 

Use (Storage.ct)
	Storage.ct.done:=Storage.ct.done+1
	Storage.ct.preemptive:=Storage.ct.preemptive+Num(Process info(Current process).preemptive)
	If ($failure="")
		Storage.ct.ok:=Storage.ct.ok+1
	Else 
		Storage.ct.failures.push("worker "+String($worker)+": "+$failure)
	End if 
End use 
KILL WORKER
