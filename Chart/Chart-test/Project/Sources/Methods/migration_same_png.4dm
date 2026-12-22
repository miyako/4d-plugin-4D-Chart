//%attributes = {"invisible":true}
// True when a plain CT area and a ChartKit area export the same PNG bytes (for test_migration).
#DECLARE($area : Integer; $kit : cs.Chart.Area) : Boolean
var $file : 4D.File
var $before; $after : Blob
$file:=Folder(Temporary folder; fk platform path).file("migration_before.png")
CT SAVE DOCUMENT($area; $file.platformPath; "PNG"; -1)
$before:=$file.getContent()
$file.delete()
$after:=$kit.toBlob("PNG")
return (BLOB size($before)>0) && (Generate digest($before; SHA256 digest)=Generate digest($after; SHA256 digest))
