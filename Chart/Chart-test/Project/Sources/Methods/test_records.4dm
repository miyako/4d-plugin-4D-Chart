//%attributes = {"invisible":true}
// Run with a data file (see test_merge): live field references and CT PRINT MERGE.
var $area; $text; $i; $current : Integer
var $doc : Object
var $folder; $path; $name : Text
var $checked; $available : Integer
If (Application info.headless)
	For ($i; 1; 3)
		CREATE RECORD([Sales])
		[Sales]region:=["North"; "East"; "West"][$i-1]
		[Sales]amount:=$i*100
		SAVE RECORD([Sales])
	End for 
	ALL RECORDS([Sales])
	ORDER BY([Sales]; [Sales]ID; >)
	GOTO SELECTED RECORD([Sales]; 2)
	
	$area:=CT New offscreen area
	$text:=CT Draw text($area; 10; 10; 300; 40; "Region: ")
	CT INSERT FIELD($area; $text; 8; 8; Table(->[Sales]); Field(->[Sales]region))
	ASSERT(CT Error=0)
	$folder:=Temporary folder
	$path:=$folder+"ct_refs.4dct"
	CT SAVE DOCUMENT($area; $path; ""; -2)
	$doc:=JSON Parse(Document to text($path; "UTF-8"))
	ASSERT($doc.objects[0].references.length=1)
	ASSERT($doc.objects[0].references[0].label="«[Sales]region»")
	ASSERT($doc.objects[0].references[0].value="East")
	
	// 6006 shows the values; the item names the mode it switches to
	CT SET AREA PROPERTY($area; 100; 1)  // English names
	CT MENU STATUS($area; $checked; 6006; $available; $name)
	ASSERT($name="Show Values")
	CT DO COMMAND($area; 6006)
	ASSERT(CT Error=0)
	CT MENU STATUS($area; $checked; 6006; $available; $name)
	ASSERT($name="Show References")
	GOTO SELECTED RECORD([Sales]; 3)
	CT DO COMMAND($area; 6006)
	CT DO COMMAND($area; 6006)
	CT SAVE DOCUMENT($area; $path; ""; -2)
	$doc:=JSON Parse(Document to text($path; "UTF-8"))
	ASSERT($doc.settings.showValues=1)
	ASSERT($doc.objects[0].references[0].value="West")
	
	// Print merge: one page per record, the current record is kept
	var $destination; $check : Integer
	var $previous; $checkPath; $pdf; $content : Text
	GET PRINT OPTION(Destination option; $destination; $previous)
	$pdf:=$folder+"ct_merge.pdf"
	SET PRINT OPTION(Destination option; 3; $pdf)
	GET PRINT OPTION(Destination option; $check; $checkPath)
	If ($check=3)
		$current:=Selected record number([Sales])
		CT PRINT MERGE($area; Table(->[Sales]); 0; 0)
		ASSERT(CT Error=0)
		ASSERT(Selected record number([Sales])=$current)
		ASSERT(Test path name($pdf)=Is a document)
		$content:=Document to text($pdf; "ISO-8859-1")
		ASSERT(Position("/Count 3"; $content)>0)
	Else 
		LOG EVENT(Into system standard outputs; "CT PRINT MERGE to PDF skipped: PDF file destination not available"+Char(Line feed); Information message)
	End if 
	SET PRINT OPTION(Destination option; $destination; $previous)
	CT PRINT MERGE($area; 0; 0; 0)
	ASSERT(CT Error=4)
	// The same from other cooperative processes: a new process, and a worker
	var $signal : 4D.Signal
	var $where : Text
	var $p : Integer
	For each ($where; ["process"; "worker"])
		$signal:=New signal
		If ($where="process")
			$p:=New process("ct_process_job"; 0; "ct_process_job"; $signal; $folder+"ct_merge_process.pdf")
		Else 
			CALL WORKER("ct_process_worker"; "ct_process_job"; $signal; $folder+"ct_merge_worker.pdf")
		End if 
		ASSERT($signal.wait(60); $where+": no answer")
		ASSERT(Not($signal.preemptive))
		ASSERT($signal.result=""; $where+": "+String($signal.result))
	End for each 
	KILL WORKER("ct_process_worker")
	// Charts from the selection; the current record is kept
	ARRAY LONGINT($fields; 1)
	$fields{1}:=Field(->[Sales]amount)
	GOTO SELECTED RECORD([Sales]; 2)
	var $chart : Integer
	$chart:=CT Chart selection($area; 2; 1; 0; Table(->[Sales]); Field(->[Sales]region); $fields)
	ASSERT(CT Error=0)
	ASSERT($chart>0)
	ASSERT(Selected record number([Sales])=2)
	CT SAVE DOCUMENT($area; $path; ""; -2)
	$doc:=JSON Parse(Document to text($path; "UTF-8"))
	var $categories : Collection
	$categories:=$doc.objects.query("id = :1"; $chart)[0].chart.data.categories
	ASSERT($categories.length=3)
	ASSERT($categories[0]="North")
	ASSERT($categories[2]="West")
	CT DELETE OFFSCREEN AREA($area)
	
	// ChartKit from ORDA: one category per region, the amounts summed
	var $kit : cs.Chart.Area
	var $kitChart : cs.Chart.Chart
	$kit:=cs.Chart.Area.new()
	$kitChart:=$kit.chartFromEntities("column"; ds.Sales.all().orderBy("ID"); "region"; "amount")
	ASSERT($kit.ok)
	$kit.save(File($folder+"ct_kit.4dct"; fk platform path))
	$doc:=JSON Parse(Document to text($folder+"ct_kit.4dct"; "UTF-8"))
	ASSERT(JSON Stringify($doc.objects[0].chart.data.categories)="[\"North\",\"East\",\"West\"]")
	ASSERT($doc.objects[0].chart.data.values[1]=200)
	// With a series attribute: one series per region
	$kitChart:=$kit.chartFromEntities("line"; ds.Sales.all().orderBy("ID"); "ID"; "amount"; "region")
	ASSERT($kit.ok)
	$kit.close()
	LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
End if 
