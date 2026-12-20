# cs.Chart.Shape

A drawn object (text, rectangle, oval, line) returned by `cs.Chart.Area`. Setters return the shape.

| Member | Description |
|---|---|
| `.area`, `.id` | Its area and object ID. |
| `.fill(color; pattern)` | Pattern 1 none, 2 background, 3 solid (default), 4-36 patterns. |
| `.line(color; width; pattern)` | Width in points. |
| `.font(font; size; style; color; justification)` | Text objects; `style` as `cs.Chart.Style.textStyle`, justification `"left"`, `"center"`, `"right"`. |
| `.frame(left; top; width; height)` | Moves, and sizes when width and height are given. |
| `.bounds` | `{left; top; right; bottom}` in points. |
