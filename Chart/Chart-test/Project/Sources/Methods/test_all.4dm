//%attributes = {"invisible":true}
If (Application info.headless)
	
	test_utilities
	test_objects
	test_chart
	test_chart_types
	test_area
	test_errors
	test_compiled
	test_merge
	test_component
	test_migration
	test_component_compile
	test_manual
	
	LOG EVENT(Into system standard outputs; "PASS"+Char(Line feed); Information message)
	
End if
