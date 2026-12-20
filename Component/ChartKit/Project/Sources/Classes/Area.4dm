// A 4D Chart area: the plugin area of a form (pass its variable) or an offscreen area (pass
// nothing). Each call records a failure in .errors ({code; message; command}) and returns as
// usual, so a sequence of calls can be checked once at the end.
//   $area:=cs.Chart.Area.new()
//   $chart:=$area.chart("column"; {categories: ["Q1"; "Q2"]; series: [{name: "North"; values: [3; 5]}]})
//   $area.save(File("/RESOURCES/sales.png"))
property ref : Integer
property offscreen : Boolean
property errors : Collection

Class constructor($ref : Integer)
	This.errors:=[]
	If (Count parameters>=1) && ($ref#0)
		This.ref:=$ref
		This.offscreen:=False
	Else
		This.ref:=CT New offscreen area
		This.offscreen:=True
		This._check("CT New offscreen area")
	End if

// Deletes an offscreen area (an area on a form belongs to its form).
Function close()
	If (This.offscreen) && (This.ref#0)
		CT DELETE OFFSCREEN AREA(This.ref)
		This._check("CT DELETE OFFSCREEN AREA")
		This.ref:=0
	End if

// True when no call has failed since the area was made (or since errors were cleared).
Function get ok() : Boolean
	return This.errors.length=0

	// MARK: - Charts

// A chart from collections. $data: {categories: Collection of text; series: Collection of
// {name: Text; values: Collection of numbers}}. A Null or missing value is drawn as 0 (the
// plugin's arrays have no missing value). $type: a code or a name ("column", "3D line"; see
// cs.Chart.Type). $size, as CT Chart arrays: 1 (default) or 2 the default frame, 3 the
// document.
Function chart($type : Variant; $data : Object; $size : Integer) : cs.Chart
	var $code; $i; $c : Integer
	var $serie : Object
	var $value : Variant
	ARRAY TEXT($categories; 0)
	ARRAY TEXT($series; 0)
	ARRAY REAL($values; 0)
	$code:=cs.Type.me.code($type)
	For each ($value; $data.categories)
		APPEND TO ARRAY($categories; String($value))
	End for each
	For each ($serie; $data.series)
		APPEND TO ARRAY($series; String($serie.name))
		For ($c; 0; $data.categories.length-1)
			$value:=($serie.values#Null) && ($c<$serie.values.length) ? $serie.values[$c] : Null
			APPEND TO ARRAY($values; ($value=Null) ? 0 : Num($value))
		End for
	End for each
	$i:=CT Chart arrays(This.ref; $code; ($size=0) ? 1 : $size; $categories; $series; $values)
	This._check("CT Chart arrays")
	return cs.Chart.new(This; $i)

// A chart from an ORDA entity selection: one category per distinct value of $category (in
// the order met), and either one series per attribute of $values (a name or a collection of
// names, summed per category) or, with $series, one series per distinct value of that
// attribute, summing the single $values attribute.
//   $area.chartFromEntities("line"; ds.Sales.all().orderBy("month"); "month"; "total"; "region")
Function chartFromEntities($type : Variant; $selection : 4D.EntitySelection; $category : Text; $values : Variant; $series : Text) : cs.Chart
	var $names; $categories; $serieNames : Collection
	var $sums; $index; $serieIndex : Object
	var $entity : 4D.Entity
	var $name; $key; $serieKey : Text
	var $c; $s : Integer
	var $data : Object
	var $row : Collection
	$names:=(Value type($values)=Is collection) ? $values : [String($values)]
	$categories:=[]
	$index:={}
	$sums:={}
	$serieNames:=[]
	$serieIndex:={}
	If ($series="")
		$serieNames:=$names.copy()
	End if
	For each ($entity; $selection)
		$key:=String($entity[$category])
		If ($index[$key]=Null)
			$index[$key]:=$categories.length
			$categories.push($key)
		End if
		$c:=$index[$key]
		If ($series#"")
			$serieKey:=String($entity[$series])
			If ($serieIndex[$serieKey]=Null)
				$serieIndex[$serieKey]:=$serieNames.length
				$serieNames.push($serieKey)
			End if
			$name:=String($serieIndex[$serieKey])+"/"+String($c)
			$sums[$name]:=Num($sums[$name])+Num($entity[$names[0]])
		Else
			For ($s; 0; $names.length-1)
				$name:=String($s)+"/"+String($c)
				$sums[$name]:=Num($sums[$name])+Num($entity[$names[$s]])
			End for
		End if
	End for each
	$data:={categories: $categories; series: []}
	For ($s; 0; $serieNames.length-1)
		$row:=[]
		For ($c; 0; $categories.length-1)
			$row.push($sums[String($s)+"/"+String($c)])
		End for
		$data.series.push({name: $serieNames[$s]; values: $row})
	End for
	return This.chart($type; $data)

	// MARK: - Drawn objects

Function text($text : Text; $left : Real; $top : Real; $right : Real; $bottom : Real) : cs.Shape
	var $id : Integer
	$id:=CT Draw text(This.ref; $left; $top; $right; $bottom; $text)
	This._check("CT Draw text")
	return cs.Shape.new(This; $id)

Function rectangle($left : Real; $top : Real; $right : Real; $bottom : Real; $corner : Real) : cs.Shape
	var $id : Integer
	$id:=CT Draw rectangle(This.ref; $left; $top; $right; $bottom; $corner)
	This._check("CT Draw rectangle")
	return cs.Shape.new(This; $id)

Function oval($left : Real; $top : Real; $right : Real; $bottom : Real) : cs.Shape
	var $id : Integer
	$id:=CT Draw oval(This.ref; $left; $top; $right; $bottom)
	This._check("CT Draw oval")
	return cs.Shape.new(This; $id)

// A line; $arrows: 0 none, 1 start, 2 end, 3 both.
Function line($x1 : Real; $y1 : Real; $x2 : Real; $y2 : Real; $arrows : Integer) : cs.Shape
	var $id : Integer
	$id:=CT Draw line(This.ref; $x1; $y1; $x2; $y2; $arrows)
	This._check("CT Draw line")
	return cs.Shape.new(This; $id)

// The number of objects (-1 all, 0 selected).
Function count($scope : Integer) : Integer
	var $n : Integer
	$n:=CT Count(This.ref; (Count parameters=0) ? -1 : $scope)
	This._check("CT Count")
	return $n

// Removes every object.
Function clear() : cs.Area
	If (This.count()>0)
		CT SELECT(This.ref; -1; 1)
		CT DO COMMAND(This.ref; 2006)
		This._check("CT DO COMMAND")
	End if
	return This

	// MARK: - Document

// The document's size in points (at most 3500 x 3500).
Function size($width : Real; $height : Real) : cs.Area
	CT SET DOCUMENT SIZE(This.ref; $width; $height)
	This._check("CT SET DOCUMENT SIZE")
	return This

// Shows or hides an item of an area on a form: "menuBar", "chartTools", "objectTools",
// "scrollBars", "rulers" (or the CT SET DISPLAY code).
Function display($item : Variant; $show : Boolean) : cs.Area
	var $code : Integer
	$code:=Num($item)
	Case of
		: ($item="menuBar")
			$code:=1
		: ($item="chartTools")
			$code:=2
		: ($item="objectTools")
			$code:=3
		: ($item="scrollBars")
			$code:=6
		: ($item="rulers")
			$code:=9
	End case
	CT SET DISPLAY(This.ref; $code; $show ? 1 : 0)
	This._check("CT SET DISPLAY")
	return This

// The interface language of the area: "en", "ja", "fr", "de", "es", or "" to follow 4D.
Function language($code : Text) : cs.Area
	var $value : Integer
	$value:=Position($code+","; ",en,ja,fr,de,es,")
	$value:=($code="") ? 0 : (($value>0) ? (($value-2)/3)+1 : 1)
	CT SET AREA PROPERTY(This.ref; 100; $value)
	This._check("CT SET AREA PROPERTY")
	return This

// Opens a native document (.4dct), or a PNG or SVG made by the plugin, replacing the area's.
Function open($file : 4D.File) : cs.Area
	CT OPEN DOCUMENT(This.ref; $file.platformPath; 0)
	This._check("CT OPEN DOCUMENT")
	return This

// Saves the document (.4dct) or exports it as PNG, JPEG, PDF or SVG, by $format or by the
// file's extension. $scope: -1 the whole document (default), 0 the selected objects.
Function save($file : 4D.File; $format : Text; $scope : Integer) : cs.Area
	var $type : Text
	$type:=($format#"") ? Uppercase($format) : This._formatOf($file.extension)
	CT SAVE DOCUMENT(This.ref; $file.platformPath; $type; (Count parameters>=3) ? $scope : -1)
	This._check("CT SAVE DOCUMENT")
	return This

// The document as a blob in a format: "PNG" (default), "JPEG", "PDF", "SVG" or "4DCT".
Function toBlob($format : Text) : 4D.Blob
	var $file : 4D.File
	var $blob : 4D.Blob
	$format:=($format="") ? "PNG" : Uppercase($format)
	$file:=Folder(Temporary folder; fk platform path).file(Generate UUID+"."+Lowercase(($format="4DCT") ? "4dct" : $format))
	This.save($file; $format)
	If ($file.exists)
		$blob:=$file.getContent()
		$file.delete()
	End if
	return $blob

// The document as a picture (PNG, with the document embedded, as CT Area to picture).
Function picture() : Picture
	var $picture : Picture
	$picture:=CT Area to picture(This.ref; -1)
	This._check("CT Area to picture")
	return $picture

// Prints the document; $dialog shows the print dialog.
Function print($dialog : Boolean) : cs.Area
	CT PRINT(This.ref; 1; $dialog ? 1 : 0)
	This._check("CT PRINT")
	return This

	// MARK: - Private

Function _formatOf($extension : Text) : Text
	Case of
		: ($extension=".png")
			return "PNG"
		: ($extension=".jpg") | ($extension=".jpeg")
			return "JPEG"
		: ($extension=".pdf")
			return "PDF"
		: ($extension=".svg")
			return "SVG"
	End case
	return "4DCT"

// Records the last command's error, if any; true when it succeeded.
Function _check($command : Text) : Boolean
	var $message : Text
	var $code : Integer
	$code:=CT Error($message)
	If ($code#0)
		This.errors.push({code: $code; message: $message; command: $command})
	End if
	return $code=0

