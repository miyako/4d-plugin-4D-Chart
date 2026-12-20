# cs.Chart.Style

Colours and fonts as the plugin's commands take them, as a shared singleton.

| Function | Description |
|---|---|
| `.color(value)` | From `"#RRGGBB"`, `{red; green; blue}` (0-255), `{index}` (1-256, the 4D Chart palette), or a colour value. |
| `.font(name)` | A font number (0, the default font, when not found). |
| `.textStyle(style)` | From a collection of `"bold"`, `"italic"`, `"underline"`, `"outline"`, `"shadow"`, or a number. |
