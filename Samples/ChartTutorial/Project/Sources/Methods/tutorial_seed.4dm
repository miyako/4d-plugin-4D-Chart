//%attributes = {}
// Creates the sample data on first run (or again with $reset): 4 regions, and their sales of
// 3 products over 12 months. The values follow a formula, so every run makes the same charts.
#DECLARE($reset : Boolean)
var $region; $product : Object
var $month; $r; $p : Integer
var $sale : cs.SalesEntity
var $entity : 4D.Entity
var $amount : Real

If ($reset)
	ds.Sales.all().drop()
	ds.Regions.all().drop()
End if 
If (ds.Regions.all().length=0)
	For each ($region; [\
		{name: "North"; manager: "Alex Martin"; target: 5200}; \
		{name: "South"; manager: "Sam Okafor"; target: 4300}; \
		{name: "East"; manager: "Kim Tanaka"; target: 3900}; \
		{name: "West"; manager: "Lou Moreau"; target: 3300}])
		$entity:=ds.Regions.new()
		$entity.fromObject($region)
		$entity.save()
	End for each 
	$r:=0
	For each ($region; ds.Regions.all().orderBy("ID"))
		$p:=0
		For each ($product; [{name: "Widgets"; price: 12}; {name: "Gadgets"; price: 25}; {name: "Gizmos"; price: 40}])
			For ($month; 1; 12)
				// A seasonal curve, a little growth, and an offset per region and product.
				$amount:=Round((140-($r*20)+($p*30))*(1+(0.25*Sin(($month+$r)*Pi/6)))*(1+($month*0.02)); 0)
				$sale:=ds.Sales.new()
				$sale.region:=$region.name
				$sale.product:=$product.name
				$sale.month:=$month
				$sale.amount:=$amount
				$sale.units:=Int($amount*10/$product.price)
				$sale.save()
			End for 
			$p+=1
		End for each 
		$r+=1
	End for each 
End if 
