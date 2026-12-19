//%attributes = {"invisible":true}
If (Application info.headless)
	
	test_utilities
	test_objects
	test_chart
	test_area
	test_errors
	test_compiled
	test_merge
	
	LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
	
End if
