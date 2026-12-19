//%attributes = {"invisible":true}
// Run in compiled mode: four preemptive workers use the thread-safe commands concurrently.
var $i : Integer
var $workers; $deadline : Integer
If (Application info.headless)
	ASSERT(Is compiled mode)
	Use (Storage)
		Storage.ct:=New shared object("done"; 0; "ok"; 0; "preemptive"; 0; "failures"; New shared collection)
	End use 
	$workers:=4
	For ($i; 1; $workers)
		CALL WORKER("ct_worker_"+String($i); "ct_preemptive_job"; $i)
	End for 
	$deadline:=Milliseconds+120000
	While ((Storage.ct.done<$workers) & (Milliseconds<$deadline))
		DELAY PROCESS(Current process; 6)
	End while 
	If (Storage.ct.failures.length>0)
		LOG EVENT(Into system standard outputs; Storage.ct.failures.join(Char(Line feed))+Char(Line feed); Error message)
	End if 
	ASSERT(Storage.ct.done=$workers)
	ASSERT(Storage.ct.preemptive=$workers)
	ASSERT(Storage.ct.ok=$workers)
	LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
End if 
