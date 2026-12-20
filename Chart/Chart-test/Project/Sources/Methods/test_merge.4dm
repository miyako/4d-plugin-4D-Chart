//%attributes = {"invisible":true}
// Live references and CT PRINT MERGE need records: run test_records in a second tool4d with a
// fresh data file (the test runner itself is dataless), interpreted: test_compiled leaves compiled
// code, and a compiled host does not load the interpreted ChartKit component.
var $data : Text
var $output : Text
$data:=Temporary folder+"ct_merge_"+String(Random)+".4DD"
$output:=tool4d_run("test_records"; "--opening-mode interpreted --create-data \"--data="+(Is macOS ? Convert path system to POSIX($data) : $data)+"\"")
If (Position("PASS"; $output)=0)
	LOG EVENT(Into system standard outputs; "records run:"+Char(Line feed)+$output+Char(Line feed); Error message)
End if 
ASSERT(Position("PASS"; $output)>0)
