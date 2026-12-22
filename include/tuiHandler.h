/*Data structures*/
typedef struct StringTable {
  char **table;
  int length;
} StringTable;

/*Appearance Structures*/
typedef struct Color {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} Color;

/*Structures related with components*/

/*Definition of the components*/
typedef struct Container {
  int isFocus;
  int transparent;
} Container;

typedef struct Viewport {
  ViewportSettings *vp_settings;
  float movementScaler;
  Vector3d rotationPoint;
} Viewport;

typedef struct TabView {
  StringTable tabTitles;
  int tabCount;
  int selectedTab;
  int focusTab;
  Color bgColor;
  Color bgSelectedColor;
  Color bgFocusColor;
  Color txtColor;
  Color txtSelectedColor;
  Color txtFocusColor;
  int tabPosition; // 0 up, 1 down, 2 right, 3 left
  char *iconEnd;
  char *iconStart;
  int tabHeight;
  int offset;
  int snapTab;
} TabView;

typedef struct Text {
  Color textColor;
  Color bgColor;
  int oneLine;
  char *content;
} Text;

typedef struct TreeViewElement {
  struct TreeViewElement *nextElement;
  struct TreeViewElement *childElement;
  struct TreeViewElement *parentElement;
  struct TreeViewElement *prevElement;
  int collapsed;
  int status; // 0 idle, 1 hover, 2 focus/selected
  int nColors;
  StringTable texts; // 0 is for closing, 1 for opening, 2 for title
  void *textComponent;
  void *data;
  //int isUpdated;
} TreeViewElement;

typedef struct TreeView {
  TreeViewElement *child;
  TreeViewElement *selectedElement;
  int nColors;
  Color *colors; // bg/txt Select, hover, idle alternating...
  int offset;
  int snapElement;
  int highlightMode; // 0 highlight child context, 1 hightlight siblins context
} TreeView;

enum SettingFieldType { title_s, number_s, line_text_s, text_s, list_s, check_s};


typedef struct NumberSetting{
  int float_type; // 0 int, 1 float
  union{
    float float_value;
    int int_value;
  };
  float multiplyer;
  int width;
  int float_precision;
} NumberSetting;

typedef struct LineTextSetting{
  int width;
  int offset;
  int cursorPosition;
  char * textContent;
  int maxTextSize;
} LineTextSetting;

typedef struct CheckSetting{
  int status; //0 False, 1 True, -1 Other
  int triState;
} CheckSetting;

typedef struct ListSetting{
  int selectedIndex;
  StringTable entries;
  char * hintMessage;
} ListSetting;

typedef struct SettingsElement {
  struct SettingsElement *previousElement;
  struct SettingsElement *nextElement;
  enum SettingFieldType fieldType;
  void * extraData;
  union{
    NumberSetting number_data;
    LineTextSetting line_text_data;
    CheckSetting check_data;
    ListSetting list_data;
  };
  char * title;
  void * textComponent;
} SettingsElement;

typedef struct Settings{
  int editing;
  int nColors;
  Color *colors; // bg-fg hover, title, setting, 
  SettingsElement * child;
  SettingsElement * focusElement;
  int focusElementIndex;
  int offset;
  void (*fieldUpdated)(int position, SettingsElement * settingElement); //Position of the setting item row
} Settings;

typedef struct DropDownEntry{
  char * title;
  struct DropDownEntry * next;
  struct DropDownEntry * child;
  void (*action)(struct DropDownEntry * entry); //Position of the setting item row
} DropDownEntry;

typedef struct DropDownMenu{
  int nColors;
  Color * colors; //bg-fg hover, alt 1, alt 2
  int offset;
  int focused;
  int selectedIndex[10];
  int oldSelectedIndex[10];
  DropDownEntry * entry;
  void * floatingWindow;
} DropDownMenu;

enum ComponentType { container_t = 0,
                     viewport_t = 1,
                     tabview_t = 2,
                     text_t = 3,
                     treeview_t = 4,
                     settings_t = 5,
                     dd_menu_t = 6};
typedef struct Component {
  // Basic config
  enum ComponentType component_type;
  int x;
  int y;
  int global_x;
  int global_y;
  int height;
  int width;
  int real_height;
  int real_width;
  int maxHeight;
  int minHeight;
  int maxWidth;
  int minWidth;
  int isUpdated;
  int calculatedMaxHeight;
  int calculatedMaxWidth;
  int isVisible;

  // Dynamic positioning
  struct Component *topToTopOf;
  struct Component *topToBottomOf;
  struct Component *bottomToBottomOf;
  struct Component *bottomToTopOf;
  struct Component *startToStartOf;
  struct Component *startToEndOf;
  struct Component *endToEndOf;
  struct Component *endToStartOf;
  int marginTop;
  int marginBot;
  int marginStart;
  int marginEnd;
  int margin;
  int paddingTop;
  int paddingBot;
  int paddingStart;
  int paddingEnd;
  int padding;
  float xBias;
  float yBias;

  // Dynamic sizing
  int autoHeight; // 0 noAuto, 1 fitContent, 2 fitSpace, 3 percentaje
  float heightBias; // Percentage of height. -1 if want default value.
  int autoWidth; // 0 noAuto, 1 fitContent, 2 fitSpace, 3 percentaje
  float widthBias; // Percentage of width. -1 if default value.

  // Function handlers
  int (*onKeyPress)(struct Component *, char keypress);

  struct Component *parent;
  struct Component **children;

  //Hint
  char * modeHint;
  char * actionHint;

  // Appearance
  int border; // 0 no border, 1 normal border, 2 big border
  Color backgroundColor;
  Color borderColor;

  // Custom settings
  union {
    Container container_properties;
    Viewport viewport_properties;
    TabView tabview_properties;
    Text text_properties;
    TreeView treeview_properties;
    Settings settings_properties;
    DropDownMenu dd_menu_properties;
  };
  int childCount;
  // Print buffers
  char ** printBuffer;
  long printBufferSize;
  long writtenBufferSize;

  void * extraData;
} Component;

typedef struct ComponentTable {
  int length;
  Component **table;
} ComponentTable;


/***************************************/
/*        Function declaration         */
/***************************************/
void initTUI();
void endTUI();
void drawUI();
void updateComponent(Component *component, int resize);
void get_terminal_size(int *rows, int *cols);

Component *newContainer(Component * parent);
Component *newContainerCmp(Component * parent);
Component *newViewport(Component * parent);
Component *newTabView(Component * parent);
Component *newTextComponent(char *text, Component * parent);
TreeViewElement *newTreeViewElement(TreeViewElement *parent, int isChild);
Component *newTreeViewComponent(Component * parent);
Component * newSettingsComponent(Component * parent);
SettingsElement * newSettingsElement(char * title, SettingsElement * prevElement, SettingsElement * nextElement);
SettingsElement * newSettingsTitleElement(char * content, SettingsElement * prevElement, SettingsElement * nextElement);
SettingsElement * newSettingsNumberInput(char * title, int isFloat, SettingsElement * prevElement, SettingsElement * nextElement);
SettingsElement * newSettingsLineText(char * title, int textSize, SettingsElement * prevElement, SettingsElement * nextElement);
SettingsElement * newSettingsCheck(char * title, int triState, SettingsElement * prevElement, SettingsElement * nextElement);
SettingsElement * newSettingsList(char * title, char * hintMessage, SettingsElement * prevElement, SettingsElement * nextElement);
Component * newDropDownMenu(Component * parent);
DropDownEntry * newDropDownEntry(Component * parentComponent, DropDownEntry * parentEntry, char * title);
Color *newColor(uint8_t r, uint8_t g, uint8_t b);

void prepareTerminal();
void restoreTerminal();

void insertString(char * string, char ** pointer);
void addStringToTable(char *string, StringTable *table);
void clearStringTable(StringTable * table);
void editStringTableEntry(char * string, int entryIndex, StringTable *table);
StringTable newStringTable(char *string);

TreeViewElement *getNextTreeViewElement(TreeViewElement *element,
                                        int collapsed);
TreeViewElement *getPrevTreeViewElement(TreeViewElement *element,
                                        int careAboutCollapsed);
int getStringColumnWidth(char * string);
size_t getStringColumnIndex(char * str, int target_col);
void sleep_us(long microseconds);
Component * createFloatingWindow();

Component * getRootComponent(Component * component);
int findBufferStackIndex(Component * rootComponent);
void deleteComponent(Component * component);
void clearTreeViewElements(Component * treeView);
void deleteBufferStackComponent(Component * rootComponent);
void focusBuffer(Component * rootComponent);

extern Component parentComponent;
extern ComponentTable cmpsToUpdate;
extern int bufferStackLength;
/*Color deffinitions*/
extern const Color DEFAULT_BORDER_COLOR;
extern const Color BG_COLOR;
extern const Color BG_2_COLOR;
extern const Color BG_3_COLOR;
extern const Color BG_4_COLOR;
extern const Color BG_COLOR_HIGHLIGHT;
extern const Color BG_COLOR_HIGHLIGHT2;
extern const Color BG_DISABLE_COLOR;
extern const Color FONT_COLOR;
extern const Color FONT_2_COLOR;
extern const Color FONT_3_COLOR;
extern const Color FONT_COLOR_HIGHLIGHT;
extern const Color BG_VP_COLOR;
extern const Color BORDER_COLOR;
extern const Color BORDER_SELECTED;
extern const Color BORDER_DARK;
