//%attributes = {}
// The sales total of the current [Regions] record: lesson 8 shows it with CT INSERT EXPRESSION.
#DECLARE() : Real
return ds.Sales.query("region = :1"; [Regions]name).sum("amount")
