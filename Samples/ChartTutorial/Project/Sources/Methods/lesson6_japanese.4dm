//%attributes = {}
// The area's menus and panels in another language: "en", "ja", "fr", "de" or "es".
#DECLARE($area : cs.Chart.Area) : Text
lesson6_editor($area)
$area.language("ja")
return "メニューとパネルが日本語になりました。Run \"English\" to switch back."
