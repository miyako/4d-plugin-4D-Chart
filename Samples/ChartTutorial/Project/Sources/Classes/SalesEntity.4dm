// A sale: one region, product and month. monthName is a computed attribute, so charts and
// queries can use it like a stored one: chartFromEntities(…; "monthName"; "amount").
Class extends Entity

Function get monthName() : Text
	return ["Jan"; "Feb"; "Mar"; "Apr"; "May"; "Jun"; "Jul"; "Aug"; "Sep"; "Oct"; "Nov"; "Dec"][This.month-1]
