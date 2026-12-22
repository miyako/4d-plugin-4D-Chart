//%attributes = {"invisible":true}
// The record samples of docs/migration/README.md, run with a data file by test_migration:
// CT Chart selection and CT Chart data (before) and cs.Chart.Area.chartFromEntities (after)
// must give the same series and values.
var $area; $chart; $i : Integer
var $kit : cs.Chart.Area
var $kitChart : cs.Chart.Chart
var $before; $after : Object
If (Application info.headless)
	For ($i; 1; 4)
		CREATE RECORD([Sales])
		[Sales]region:=["North"; "East"; "North"; "West"][$i-1]
		[Sales]amount:=$i*100
		SAVE RECORD([Sales])
	End for 
	
	// MARK: One series per values field
	// Before
	ALL RECORDS([Sales])
	ORDER BY([Sales]; [Sales]ID; >)
	ARRAY LONGINT($fields; 1)
	$fields{1}:=Field(->[Sales]amount)
	$area:=CT New offscreen area
	$chart:=CT Chart selection($area; 2; 1; 1; Table(->[Sales]); Field(->[Sales]region); $fields)
	ASSERT(CT Error=0)
	
	// After
	$kit:=cs.Chart.Area.new()
	$kitChart:=$kit.chartFromEntities("column"; ds.Sales.all().orderBy("ID"); "region"; "amount")
	ASSERT($kit.ok)
	
	$before:=migration_chart_data($area; $chart).data
	$after:=migration_chart_data($kit.ref; $kitChart.id).data
	ASSERT(JSON Stringify($before.categories)="[\"North\",\"East\",\"West\"]")
	ASSERT(JSON Stringify($after.categories)=JSON Stringify($before.categories))
	ASSERT(JSON Stringify($after.series)=JSON Stringify($before.series))
	ASSERT(JSON Stringify($after.values)=JSON Stringify($before.values))
	ASSERT($after.values[0]=400)  // North: 100 + 300
	
	// MARK: One series per value of a field
	// Before
	$chart:=CT Chart data($area; 4; 1; 1; 1; Table(->[Sales]); Field(->[Sales]ID); Field(->[Sales]region); Field(->[Sales]amount))
	ASSERT(CT Error=0)
	
	// After
	$kitChart:=$kit.chartFromEntities("line"; ds.Sales.all().orderBy("ID"); "ID"; "amount"; "region")
	ASSERT($kit.ok)
	
	$before:=migration_chart_data($area; $chart).data
	$after:=migration_chart_data($kit.ref; $kitChart.id).data
	ASSERT(JSON Stringify($after.series)=JSON Stringify($before.series))
	ASSERT(JSON Stringify($after.values)=JSON Stringify($before.values))
	
	// MARK: Refreshing from the current selection (records only)
	QUERY([Sales]; [Sales]region="North")
	$chart:=CT Chart selection($area; 2; 1; 1; Table(->[Sales]); Field(->[Sales]region); $fields)
	ALL RECORDS([Sales])
	CT UPDATE CHART($area; $chart; 0)
	ASSERT(CT Error=0)
	ASSERT(migration_chart_data($area; $chart).data.categories.length=3)
	
	CT DELETE OFFSCREEN AREA($area)
	$kit.close()
	LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
End if 
