# 4D Chart extensions

This plugin adds features through code values the legacy commands leave unused; there are no new
commands. Legacy values keep their documented meaning, and a document that uses no extension
behaves exactly as before. The plan is in [PLAN-CHART-TYPES.md](PLAN-CHART-TYPES.md).

## Area properties (`CT SET AREA PROPERTY`, `CT GET AREA PROPERTY`)

| Property | Values | Meaning |
|---|---|---|
| 100 | 0 follow 4D (default), 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish | Interface language of the area: menus, tools, dialogs, `CT MENU STATUS` names. Area -1 sets it for the areas created afterwards. |

Properties 0 and 1 are legacy (where templates are saved and loaded in client/server).

## Chart options (`CT SET CHART OPTIONS`, `CT GET CHART OPTIONS`)

Elements 1 to 8 keep their legacy meaning for each chart type (Language Reference, "Parameter
Codes"). Elements **21–40** form the extension block, with the same meaning for every chart
type. Elements 9–20 are unused.

- To use the block, pass an array of 21 to 40 elements. Unset elements are 0, which means the
  legacy behaviour.
- An array of legacy length leaves the block as it was.
- `CT GET CHART OPTIONS` returns the legacy length unless an element of the block is set; then
  it returns 40 elements.
- `CT SET CHART TYPE` keeps the block and resets the legacy elements to the new type's defaults.
- A value out of range sets error 52 (invalid attribute) and changes nothing.

| Element | Meaning | Values | Status |
|---|---|---|---|
| 32 | Default series colours | 0 the plugin's default, 1 the classic Macintosh 16-colour palette, 2 colour-blind safe (Okabe & Ito), 3 greys, 4 pastel | **Available.** Series still in the previous palette's colours change; colours set with `CT SET CHART FILL/LINE ATTRIBUTES` stay. |
| 21–31 | Logarithmic scale, line shape, markers, trend lines, donut, second axis, combination charts and more | See the plan | Planned. Values are stored and not yet used. |

Example:

```4d
ARRAY INTEGER($options; 32)
$options{1}:=0  // Column: vertical (legacy element 1)
$options{32}:=2  // colour-blind safe palette
CT SET CHART OPTIONS($area; $chart; $options)
```
