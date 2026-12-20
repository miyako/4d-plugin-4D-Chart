// Compatibility layer: the semantics of the classic CT commands expressed on the document
// model, independent of the 4D SDK. The plugin layer only marshals parameters.
#pragma once

#include "Document.h"
#include "Scene.h"

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace ct::api {

// ---------------------------------------------------------------------------------------------
// Areas

struct Area {
    std::mutex mutex;
    int32_t id = 0;
    bool offscreen = true;
    Document doc;
    std::string menuMethod;          // CT ON MENU
    int32_t tool = 1;                // current tool palette item (1 pointer .. 7 polygon)
    double viewWidth = 0, viewHeight = 0;  // visible size of an on-form area (points)
    int32_t lastEvent = 0;           // CT Last event
    std::vector<int32_t> pending;    // queued events for CT ON EVENT
    std::string path;                // the document file of File > Open / Save as (Save writes it)
    std::atomic<uint64_t> shownRevision{0};
    void* view = nullptr;            // interactive presentation state (owned by UI layer)
};

class Registry {
public:
    static Registry& shared();
    int32_t create(bool offscreen);
    // A second reference to an existing area (the full window's view of a form area): CT
    // commands on either reference act on the same document; destroying it leaves the area.
    int32_t alias(int32_t id);
    std::shared_ptr<Area> get(int32_t id);
    bool destroy(int32_t id);
    // The default area (-1) holds settings applied to every new area.
    Document defaults();
    void updateDefaults(const std::function<void(Document&)>& fn);
    std::vector<int32_t> ids();
    void clear();

private:
    std::mutex mutex_;
    std::map<int32_t, std::shared_ptr<Area>> areas_;
    int32_t next_ = 1;
    Document defaults_;
};

// ---------------------------------------------------------------------------------------------
// Errors (per 4D process)

void setError(int32_t process, int32_t code);
int32_t lastError(int32_t process);
void clearProcess(int32_t process);
std::string errorMessage(int32_t code);

// ---------------------------------------------------------------------------------------------
// Objects

ObjectId addObject(Document& doc, Object object);
int32_t drawText(Document& doc, Rect r, const std::string& text, ObjectId& out);
int32_t drawLine(Document& doc, Rect r, int32_t arrow, ObjectId& out);
int32_t drawRectangle(Document& doc, Rect r, double round, ObjectId& out);
int32_t drawOval(Document& doc, Rect r, ObjectId& out);
int32_t drawPolygon(Document& doc, const std::vector<double>& h, const std::vector<double>& v, ObjectId& out);
int32_t placePicture(Document& doc, const std::vector<uint8_t>& encoded, int32_t w, int32_t h, double left,
                     double top, ObjectId& out);

int32_t getId(Document& doc, int32_t scope, int32_t index, ObjectId& out);
int32_t objectType(Document& doc, int32_t scope, int32_t& out);
int32_t count(Document& doc, int32_t scope, int32_t& out);
int32_t getRefnum(Document& doc, int32_t scope, int32_t& out);
int32_t setRefnum(Document& doc, int32_t scope, int32_t refnum);
int32_t boundary(Document& doc, int32_t scope, Rect& out);
int32_t move(Document& doc, int32_t scope, double left, double top);
int32_t size(Document& doc, int32_t scope, double width, double height);
int32_t align(Document& doc, int32_t scope, int32_t horizontal, int32_t vertical);
int32_t select(Document& doc, int32_t scope, int32_t action);

// Attribute access with scopes: -3 selected text, -2 default, -1 all, 0 selection, >0 id.
// GET returns -1 in fields whose values differ across the scope.
int32_t getText(Document& doc, int32_t scope, TextStyle& out);
int32_t setText(Document& doc, int32_t scope, const TextStyle& in);  // -1 fields = no change
int32_t getLine(Document& doc, int32_t scope, LineStyle& out);
int32_t setLine(Document& doc, int32_t scope, const LineStyle& in);
int32_t getFill(Document& doc, int32_t scope, FillStyle& out);
int32_t setFill(Document& doc, int32_t scope, const FillStyle& in);

int32_t getHighlight(Document& doc, int32_t& first, int32_t& last);
int32_t setHighlight(Document& doc, int32_t scope, int32_t first, int32_t last);
// Inserts a live reference (one private-use character in the content) into a text object.
int32_t insertReference(Document& doc, int32_t scope, int32_t first, int32_t last, Reference reference);
// 6006: switches text references between their values and their labels.
constexpr int32_t kCommandShowValues = 6006;

// ---------------------------------------------------------------------------------------------
// Charts

int32_t chartFromData(Document& doc, int32_t type, int32_t sizeMode, ChartData data, ChartSource source,
                      ObjectId& out);
int32_t chartObject(Document& doc, ObjectId id, Object*& out);
int32_t changeChartType(Document& doc, ObjectId id, int32_t type);

// Part attribute resolution: returns pointers into the chart spec for the given part.
struct PartStyles {
    FillStyle* fill = nullptr;
    LineStyle* line = nullptr;
    TextStyle* text = nullptr;
};
int32_t partStyles(ChartSpec& c, int32_t partType, int32_t partSpecifics, PartStyles& out);

// ---------------------------------------------------------------------------------------------
// Area-level operations

int32_t areaToArea(Document& source, Document& destination, int32_t copyCode);
int32_t deleteObjects(Document& doc, int32_t scope);

// Menu command model shared by CT DO COMMAND, CT MENU STATUS, menus and toolbars.
struct MenuItem {
    bool available = false;
    bool checked = false;
    std::string name;
};
MenuItem menuStatus(Area& area, int32_t command);
// File > Page Setup and File > Print: available in the menu, carried out by the plugin layer
// (system dialogs and printing), not by doCommand.
constexpr int32_t kCommandPageSetup = 1008;
// File > Save as Template: the document becomes the area's template (plugin layer, areas on a form).
constexpr int32_t kCommandSaveTemplate = 1006;
// File > Go to Full Window / Return to Form (plugin layer, areas on a form).
constexpr int32_t kCommandFullWindow = 1012;
// File commands performed by the plugin layer through 4D's Select document dialog.
constexpr int32_t kCommandOpen = 1002;
constexpr int32_t kCommandSave = 1003;            // Save as when the area has no document path
constexpr int32_t kCommandSaveAs = 1004;
constexpr int32_t kCommandImport = 1013;          // Open, appending to the area's document
constexpr int32_t kCommandExportSelection = 1014;
constexpr int32_t kCommandExport = 1015;
inline bool isFileCommand(int32_t c) {
    return c == kCommandOpen || c == kCommandSave || c == kCommandSaveAs || c == kCommandImport ||
           c == kCommandExportSelection || c == kCommandExport;
}
constexpr int32_t kCommandPrint = 1009;
constexpr int32_t kCommandNew = 1001;

// Alerts shown before a command the user chooses in the area (menus, toolbar), as set by
// CT SET PROPERTIES: changeAlert before a chart type change, saveAlert before New or Open
// replaces a document with unsaved changes. Commands run by CT DO COMMAND show none.
enum class Alert { None, ChangeType, Save };
Alert alertFor(Area& area, int32_t command);

// Text > Size > Other Size and Object > Line Width > Other Width: dialogs (editor panels) that
// ask for a value and apply it to the selection. The current value is the first selected
// object's. Sizes are 1-1000 points, widths 0-100 points (error 52 outside).
constexpr int32_t kCommandOtherSize = 8010;
constexpr int32_t kCommandOtherWidth = 22006;
double selectionTextSize(const Document& doc);
double selectionLineWidth(const Document& doc);
int32_t setSelectionTextSize(Document& doc, double size);
int32_t setSelectionLineWidth(Document& doc, double width);

// Stores the page setup (undoable); the document size becomes the paper's printable area.
void applyPageSetup(Document& doc, const PageSetup& page);
// The rectangle of document coordinates one printed page covers: the paper, with the document's
// origin at the top-left margin, or the document itself when no page setup was made.
Rect printPageRect(const Document& doc);

// Axis 14001-14003, Grid Lines 15001-15003 and Titles 16001-16003: the axis an item acts on
// (0 category, 1 series, 2 values). The second item is the values axis of a 2D chart and the
// series axis of a 3D one; the third is the values axis of a 3D chart.
size_t axisForCommand(int32_t command, int32_t chartType);
// Commands whose dialog is an editor panel (Properties, chart dialogs, Align Objects).
inline bool isPanelCommand(int32_t c) {
    return c == 2011 || c == 1010 || c == 4002 || c == 6001 || c == 6002 || c == 4007 || c == 4009 || c == 4010 || c == 4012 || c == 4017 ||
           (c >= 14001 && c <= 14003) || (c >= 16001 && c <= 16003) || c == 24006;
}

// The database's tables and fields, for Paste Field, New chart and Print Merge. The plugin layer
// stores 4D's structure here (from the main thread); empty without a database. Field kinds are
// 4D's: 0 alpha, 1 real, 2 text, 3 picture, 4 date, 6 boolean, 8 integer, 9 longint, 11 time,
// 25 integer 64 bits, 35 float.
struct FieldInfo {
    int32_t number = 0;
    std::string name;
    int32_t kind = 0;
};
struct TableInfo {
    int32_t number = 0;
    std::string name;
    std::vector<FieldInfo> fields;
};
void setStructure(std::vector<TableInfo> tables);
std::vector<TableInfo> structure();
inline bool isNumericField(int32_t kind) { return kind == 1 || kind == 8 || kind == 9 || kind == 25 || kind == 35; }

// The Database menu, on the text being edited.
// Paste Field (6001): a reference to the field at the caret, or in a new text object when no
// text is edited. Its value is filled in by the plugin layer.
int32_t pasteField(Document& doc, const TableInfo& table, const FieldInfo& field);
// The one reference in the highlighted characters (Format 6002), or null.
Reference* selectedReference(Document& doc);
// Format (6002): the reference's display format; the label shows it after the reference.
void setReferenceFormat(Reference& r, const std::string& format);
// Reference (6003): the highlighted characters become an expression reference.
// Unreference (6004): the highlighted references become their displayed text.
int32_t referenceSelection(Document& doc);
int32_t unreferenceSelection(Document& doc);

int32_t doCommand(Area& area, int32_t command);

// Clipboard used by Cut/Copy/Paste inside the plugin (process-wide).
void setInternalClipboard(std::vector<Object> objects);
std::vector<Object> internalClipboard();

// Default frame for a new chart in the document (centered, inside margins).
Rect defaultChartFrame(const Document& doc, int32_t sizeMode);

}  // namespace ct::api
