#define _XOPEN_SOURCE 700 // Exposes POSIX.1-2008 functions including wcswidth
#define _POSIX_C_SOURCE 199309L
#include <time.h>
#include <asm-generic/errno-base.h>
#include <asm-generic/errno.h>
#include <asm-generic/ioctls.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <regex.h>
#include <dirent.h>
#include <sys/stat.h>
#include <wchar.h>
#include <locale.h>
#include "../include/cglm/cglm.h"

#include "../include/renderer.h"
#include "../include/viewport.h"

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


typedef struct ObjectManagerData{
  int movementMode; // 0 none, 1 move, 2 rotate, 3 scale
  float scaler;
  int global; // 0 False, 1 True
  int uniformScaling; // 0 False, 1 True
  TreeViewElement * lastSelectedElement;
}ObjectManagerData;

typedef struct Style {
  char **barckgroundColor;
  char **focusBackgroundColor;
  int borderWidth;
  int borderRadius;
  char **focusBorderColor;
  char **borderColor;
} Style;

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

typedef struct {
  char * local_path;
  char * path;
  bool is_folder;
} FileEntry;

typedef struct {
  int currentState; // 0 idle, 1 url, 2 viewport
  char * lastUri;
} ImportStlWindowData;

/*Function declaration*/
void initUI();
void drawUI();
void drawContainer(Component *component, Component *parent, int forceDraw);
void drawComponent(Component *component, Component *parent, int forceDraw);
void drawBox(int x, int y, int height, int width, int drawBorder, Color bgColor,
             Color borderColor, Component * component);
void drawViewport(Component *component, Component *parent, int forceDraw);
void drawTabView(Component *component, Component *parent, int forceDraw);
void drawTextComponent(Component *component, int forceDraw);
void drawTreeView(Component *component, int forceDraw);
void drawSettingsComponent(Component *component, int forceDraw);
void drawNumberInputSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow, int editing);
void drawLineTextSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow, int editing);
void drawCheckSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow);
void drawListSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow, int editing);
void drawDrowDownMenu(Component *component, int forceDraw);
void printText(int x, int y, char *text, Color bg, Color fg, Component * component);
void updateComponent(Component *component, int resize);
void markComponentResized(Component *component);
void markComponentUpdated(Component *component);
void handle_resize(int a);
int calculateHintMessages(Component * component, StringTable * modeHint, StringTable * actionHint, int alreadyFound);

void calculateComponentDimensions(Component *component, Component *parent);
void calculateComponentDimensionsWidth(Component *component, Component *parent);
void calculateComponentDimensionsHeight(Component *component,
                                        Component *parent);
void preCalculateComponent(Component *component, Component *parent);
void calculateTextComponent(Component *component);
void preCalculateTreeViewComponent(Component *component);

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

int handleInput();
int handleDefaultInput(Component * cmp, char keypress);
void handleInputNoFocus(char keypress);
int defaultTreeViewInputHandler(Component *component, char keypress);
int handleTreeViewInput(Component *component, char keypress);
int handleSettingInput(Component *component, char keypress);
int handleSettingsNumberFieldKeypress(Component * component, char keypress);
int handleSettingsLineTextKeypress(Component * component, char keypress);
int handleSettingsListKeypress(Component * component, char keypress);
void handleObjectPropertiesUpdate(int position, SettingsElement * settingElement);
int handleDropDownInput(Component *component, char keypress);
void closeProgram();

void enable_raw_mode();
void set_nonblocking_mode();
void disable_raw_mode();
void prepareTerminal();
void restoreTerminal();
void get_terminal_size(int *rows, int *cols);

void addStringToTable(char *string, StringTable *table);
void clearStringTable(StringTable * table);
void editStringTableEntry(char * string, int entryIndex, StringTable *table);
void insertString(char * string, char ** pointer);
StringTable newStringTable(char *string);
void emptyComponentTable(ComponentTable *table);
void appendToPrintBuffer(Component * component, char * string, ...);
void clearPrintBuffer(Component * printBuffer);
void printBuffer(Component * component);
ComponentTable newComponentTable(Component *cmp);
void addComponentToTable(Component *component, ComponentTable *table);
void replaceBufferContent(char ** origin, size_t buff_len, char * text);
void updateString(char **origin, char *text);
TreeViewElement *getNextTreeViewElement(TreeViewElement *element,
                                        int collapsed);
TreeViewElement *getPrevTreeViewElement(TreeViewElement *element,
                                        int careAboutCollapsed);
void loadNewObject(char * uri, int format);
void rotateObject(Object * object, vec3 axis, float angle);
void createAxis(Viewport * viewport);
FileEntry * scan_directory(const char *folder_path, const char *regex_filter, bool include_dirs, size_t *out_count);
void free_scan_results(FileEntry *results, size_t count);
int isFolder(char * path);
int getStringColumnWidth(char * string);
size_t getStringColumnIndex(char * str, int target_col);
void sleep_us(long microseconds);
Component * createFloatingWindow();
void showImportSTLWindow();
void scanAndFillDirectoryTreeView(char * path, Component * treeView);

/*Custom function declaration(aka handlers)*/
int handleObjectManajerKeyPress(Component *component, char keypress);
void handleSelectedObjectAction(char keypress, float scaler);
int handleViewportInput(Component * component, char keypress);
void calculateHintsObjectManager();
void calculateHintSettingsWidget(Component * settingsComponent);
void calculateCommnandHintViewport();
Component * getRootComponent(Component * component);
int findBufferStackIndex(Component * rootComponent);
void deleteComponent(Component * component);
void clearTreeViewElements(Component * treeView);
void deleteBufferStackComponent(Component * rootComponent);
void focusBuffer(Component * rootComponent);
void focusCmp(Component * cmp);
int handleImportSTLInput(Component * rootComponent, char keypress);
void updateUrlInputFromTreeview(Component * treeView, SettingsElement * urlInput);


//Menu entry actions
void importSTLAction(DropDownEntry * ddEntry);

/*Color deffinitions*/
const Color BG_COLOR = (Color){7, 18, 36};
const Color BG_2_COLOR = (Color){10, 26, 51};
const Color BG_3_COLOR = (Color){32, 47, 71};
const Color BG_4_COLOR = (Color){36, 52, 79};
const Color BG_COLOR_HIGHLIGHT = (Color){42, 59, 89};
const Color BG_COLOR_HIGHLIGHT2 = (Color){56, 83, 130};
const Color BG_DISABLE_COLOR = (Color){67, 75, 89};
const Color FONT_COLOR = (Color){173, 173, 173};
const Color FONT_2_COLOR = (Color){130, 130, 130};
const Color FONT_3_COLOR = (Color){99, 99, 99};
const Color FONT_COLOR_HIGHLIGHT = (Color){200, 200, 200};
const Color BG_VP_COLOR = (Color){60, 60, 60};
const Color BORDER_COLOR = FONT_2_COLOR;
const Color BORDER_SELECTED = FONT_COLOR_HIGHLIGHT;
const Color BORDER_DARK = FONT_3_COLOR;

/*Variable deffinitions*/
Component parentComponent;
Component *focusComponent;
ComponentTable cmpsToUpdate;
Component *viewport;
Component * topMenu;
Component * objectManagerComponent;
Component * objectTreeView = NULL;
Component * objectPropertiesComponent = NULL;
TreeViewElement * selectedTreeElem = NULL;
Object * selectedObject = NULL;
Component * actionHintsComponent;
Component * modeHintsComponent;
Component * commandHintComponent;
ObjectManagerData * objectManagerData;
Object * axisObjects[12];
Component ** bufferStack = NULL;
Component * importSTLWindow = NULL;
static volatile sig_atomic_t resize_pending = 0;

int redrawBuffers = 1;
int bufferStackLength = 0;
int lowerBufferToUpdate = 0;

/*Handler deffinition*/
int handleObjectPropertiesKeyPress(Component * component, char keypress){
  if (component->isVisible == 0){
    return 0;
  }

  int returnValue = handleSettingInput(component, keypress);
  switch(keypress){
    case '\n':
    case 27:
      //Calculates the command hint
      calculateHintsObjectManager();
      break;
     
    default:
      break;
  }
  

  return returnValue;
}
int handleObjectManajerKeyPress(Component *component, char keypress) {
  debug("Handling keypress in ObjectManager");
  int inputHandled = 1;
  //Not handle input if not visible
  if (component->isVisible == 0){
    return 0;
  } 
  int updateThisCMP = 0;
  Component * selectedCmp;
  // Pass to the component controller
  if (component->tabview_properties.selectedTab < component->childCount &&
      component->children[component->tabview_properties.selectedTab]
              ->onKeyPress != NULL) {
      inputHandled = component->children[component->tabview_properties.selectedTab]
          ->onKeyPress(
              component->children[component->tabview_properties.selectedTab],
              keypress);
  }else{
    inputHandled = 0;
  }

  if (inputHandled == 0){
    switch (keypress) {
      case '3':
        component->tabview_properties.selectedTab ==
                (component->tabview_properties.tabCount - 1)
            ?: component->tabview_properties.selectedTab++;
        component->tabview_properties.snapTab = 1;
        updateThisCMP = 1;
        break;
      case '1':
        component->tabview_properties.selectedTab == 0
            ?: component->tabview_properties.selectedTab--;
        component->tabview_properties.snapTab = 1;
        updateThisCMP = 1;
        break;

      default:
        break;
    }
  }
  // component->isUpdated = 1;
  if (updateThisCMP) updateComponent(component, 0);


  if (component->tabview_properties.selectedTab >= component->childCount)
    return 0;
  else{
    return inputHandled;
  }
  // updateComponent(
  // component->children[component->tabview_properties.selectedTab], 0);
  // component->children[component->tabview_properties.selectedTab]->isUpdated =
  // 1;
}

void handleObjectPropertiesUpdate(int position, SettingsElement * settingElement){
  int updated = 1;
  // Update the object field associated to the updated setting field
  switch(position){
    case 0:
      editStringTableEntry(settingElement->line_text_data.textContent, 2, &(selectedTreeElem->texts));
      updated = 0;
      break;
    case 2:
      selectedObject->pos.x = settingElement->number_data.float_value;
      break;
    case 3:
      selectedObject->pos.y = settingElement->number_data.float_value;
      break;
    case 4:
      selectedObject->pos.z = settingElement->number_data.float_value;
      break;
    case 6:
      selectedObject->scale.x = settingElement->number_data.float_value;
      break;
    case 7:
      selectedObject->scale.y = settingElement->number_data.float_value;
      break;
    case 8:
      selectedObject->scale.z = settingElement->number_data.float_value;
      break;
    case 10:
      selectedObject->rot.x = settingElement->number_data.float_value;
      break;
    case 11:
      selectedObject->rot.y = settingElement->number_data.float_value;
      break;
    case 12:
      selectedObject->rot.z = settingElement->number_data.float_value;
      break;
    case 14:
      selectedObject->visible = settingElement->check_data.status;
      break;
    default:
      updated = 0;
  }

  // Redraw viewport
  if (updated) updateComponent(viewport, 0);
}


int defaultTreeViewInputHandler(Component *component, char keypress) {
  debug("Handling keypress in TreeView (default)");
  int updateThisCMP = 0;
  int inputHandled = 1;
  if (component->isVisible == 0){
    return 0;
  } 
  int redrawWholeComponent = 0;
  Component * selectedCmp;
  // For moving, if hightLight mode 0: regular up and down
  // if highLight mode 1: Jump across brothers and auto jump to parents and
  // uncles

  if (component->treeview_properties.child == NULL
      && keypress != 27 && keypress != 'n'){
    return 1;
  }
  switch (keypress) {
    case 'k':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 0) {
        // Previous showed element (not inside collapsed)
        component->treeview_properties.selectedElement =
            getPrevTreeViewElement(component->treeview_properties.selectedElement,
                                   1) != NULL
                ? getPrevTreeViewElement(
                      component->treeview_properties.selectedElement, 1)
                : component->treeview_properties.selectedElement;
      } else {
        // Previous sibling
        TreeViewElement *possibleNextElement = getPrevTreeViewElement(
            component->treeview_properties.selectedElement, 2);
        if (possibleNextElement != NULL &&
            possibleNextElement->parentElement ==
                component->treeview_properties.selectedElement->parentElement)
          component->treeview_properties.selectedElement = possibleNextElement;
      }
      break;
    case 'j':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 0) {
        // Next showed element (not inside collapsed)
        TreeViewElement * auxElement = getNextTreeViewElement(
                component->treeview_properties.selectedElement,
                component->treeview_properties.selectedElement->collapsed);

        component->treeview_properties.selectedElement =
                auxElement != NULL
                ? auxElement
                : component->treeview_properties.selectedElement;
      } else {
        // Next sibling
        TreeViewElement *possibleNextelement = getNextTreeViewElement(
            component->treeview_properties.selectedElement, 1);
        if (possibleNextelement != NULL &&
            possibleNextelement->parentElement ==
                component->treeview_properties.selectedElement->parentElement)
          component->treeview_properties.selectedElement = possibleNextelement;
      }
      break;
    case 'l':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 1) {
        // Set inside
        if (component->treeview_properties.selectedElement->childElement !=
            NULL) {
          if(component->treeview_properties.selectedElement->collapsed == 1) redrawWholeComponent = 1;
          component->treeview_properties.selectedElement->collapsed = 0;
          component->treeview_properties.selectedElement =
              component->treeview_properties.selectedElement->childElement;
        }
      }
      break;
    case 'h':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 1) {
        // Set outsied
        if (component->treeview_properties.selectedElement->parentElement !=
            NULL) {
          component->treeview_properties.selectedElement =
              component->treeview_properties.selectedElement->parentElement;
        }
      }
      break;
    case 'o':
      updateThisCMP = 1;
      if (component->treeview_properties.selectedElement->childElement != NULL) {
        redrawWholeComponent = 1;
        component->treeview_properties.selectedElement->collapsed =
            !component->treeview_properties.selectedElement->collapsed;
      }
      break;
    default:
      inputHandled = 0;
    }

    if (updateThisCMP) {
      updateComponent(component, 0);
      //updateComponent(component->parent, 0);
      //updateComponent(getRootComponent(component), 1);
      debug("New selected element: %d", component->treeview_properties.selectedElement);
    }
    return inputHandled;
  }

/*Function that handles the tree view of the object manager*/
int handleTreeViewInput(Component *component, char keypress) {
  debug("Handling keypress in TreeView");
  int updateThisCMP = 0;
  int inputHandled = 1;
  if (component->isVisible == 0){
    return 0;
  } 
  int redrawWholeComponent = 0;
  Component * selectedCmp;
  float scaler = objectManagerData->scaler;
  // For moving, if hightLight mode 0: regular up and down
  // if highLight mode 1: Jump across brothers and auto jump to parents and
  // uncles

  if (objectTreeView->treeview_properties.child == NULL
      && keypress != 27 && keypress != 'n'){
    return 1;
  }
  switch (keypress) {
    case 'k':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 0) {
        // Previous showed element (not inside collapsed)
        component->treeview_properties.selectedElement =
            getPrevTreeViewElement(component->treeview_properties.selectedElement,
                                   1) != NULL
                ? getPrevTreeViewElement(
                      component->treeview_properties.selectedElement, 1)
                : component->treeview_properties.selectedElement;
      } else {
        // Previous sibling
        TreeViewElement *possibleNextElement = getPrevTreeViewElement(
            component->treeview_properties.selectedElement, 2);
        if (possibleNextElement != NULL &&
            possibleNextElement->parentElement ==
                component->treeview_properties.selectedElement->parentElement)
          component->treeview_properties.selectedElement = possibleNextElement;
      }
      break;
    case 'j':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 0) {
        // Next showed element (not inside collapsed)
        TreeViewElement * auxElement = getNextTreeViewElement(
                component->treeview_properties.selectedElement,
                component->treeview_properties.selectedElement->collapsed);

        component->treeview_properties.selectedElement =
                auxElement != NULL
                ? auxElement
                : component->treeview_properties.selectedElement;
      } else {
        // Next sibling
        TreeViewElement *possibleNextelement = getNextTreeViewElement(
            component->treeview_properties.selectedElement, 1);
        if (possibleNextelement != NULL &&
            possibleNextelement->parentElement ==
                component->treeview_properties.selectedElement->parentElement)
          component->treeview_properties.selectedElement = possibleNextelement;
      }
      break;
    case 'l':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 1) {
        // Set inside
        if (component->treeview_properties.selectedElement->childElement !=
            NULL) {
                                  if(component->treeview_properties.selectedElement->collapsed == 1) redrawWholeComponent = 1;
          component->treeview_properties.selectedElement->collapsed = 0;
          component->treeview_properties.selectedElement =
              component->treeview_properties.selectedElement->childElement;
        }
      }
      break;
    case 'h':
      updateThisCMP = 1;
      if (component->treeview_properties.highlightMode == 1) {
        // Set outsied
        if (component->treeview_properties.selectedElement->parentElement !=
            NULL) {
          component->treeview_properties.selectedElement =
              component->treeview_properties.selectedElement->parentElement;
        }
      }
      break;
    case 'o':
      updateThisCMP = 1;
      if (component->treeview_properties.selectedElement->childElement != NULL) {
        redrawWholeComponent = 1;
        component->treeview_properties.selectedElement->collapsed =
            !component->treeview_properties.selectedElement->collapsed;
      }
    case 'r':
      objectManagerData->movementMode = 2;
      updateComponent(viewport, 0);
      break;
    case 'n':
      //New object
      //loadNewObject("../assets/teapot.stl", 0);
      showImportSTLWindow();
      updateThisCMP = 0;
      break;
    case 't':
      objectManagerData->movementMode = 1;
      updateComponent(viewport, 0);
      break;
    case 'q':
      objectManagerData->movementMode = 3;
      updateComponent(viewport, 0);
      break;
    case 'f':
      //if (objectManagerData->movementMode == 3)
      //  objectManagerData->uniformScaling = !objectManagerData->uniformScaling;
      break;
    case '+':
      objectManagerData->scaler *= 10;
      updateComponent(component, 0);
      break;
    case '-':
      objectManagerData->scaler *= 0.1;
      updateComponent(component, 0);
      break;
    case 'g':
      objectManagerData->global = !objectManagerData->global;
      break;
    case 'w':
    case 'a':
    case 's':
    case 'd':
    case 'A':
    case 'D':
      // Left
      //Grab the object to update
      debug("Handling arrow press in ObjectManager: %d", keypress);
      selectedCmp = component;
      debug("Current selected tab cmp: %d", selectedCmp); 

      // selectedElement->data = void *
      selectedTreeElem = selectedCmp->treeview_properties.selectedElement;
      selectedObject = (Object *) selectedTreeElem->data;
      handleSelectedObjectAction(keypress, scaler);
      updateComponent(viewport, 0);
      break;
    case 27:
      focusCmp(NULL);
      //commandHintComponent->text_properties.content = "\0";
      insertString("\0", &(commandHintComponent->text_properties.content));
      return 1;
      break;
    case '\n':
      component->isVisible = 0;
      component->parent->children[1]->isVisible = 1;
      calculateHintsObjectManager();
      updateComponent(component->parent, 0);
      component->parent->children[1]->settings_properties.focusElement = NULL;
      memcpy(component->parent->children[1]->settings_properties.child->line_text_data.textContent,
          selectedTreeElem->texts.table[2],
          strlen(selectedTreeElem->texts.table[2]));
      component->parent->children[1]->settings_properties.child->line_text_data.textContent[strlen(selectedTreeElem->texts.table[2])] = 0;

      //Update the properties view
      SettingsElement * currentElement = objectPropertiesComponent->settings_properties.child;
      int row = 0;
      while(currentElement != NULL){
        switch(row){
          case 2:
            currentElement->number_data.float_value = selectedObject->pos.x;
            break;
          case 3:
            currentElement->number_data.float_value = selectedObject->pos.y;
            break;
          case 4:
            currentElement->number_data.float_value = selectedObject->pos.z;
            break;
          case 6:
            currentElement->number_data.float_value = selectedObject->scale.x;
            break;
          case 7:
            currentElement->number_data.float_value = selectedObject->scale.y;
            break;
          case 8:
            currentElement->number_data.float_value = selectedObject->scale.z;
            break;
          case 10:
            currentElement->number_data.float_value = selectedObject->rot.x;
            break;
          case 11:
            currentElement->number_data.float_value = selectedObject->rot.y;
            break;
          case 12:
            currentElement->number_data.float_value = selectedObject->rot.z;
            break;
          case 14:
            currentElement->check_data.status = selectedObject->visible;
        }
        currentElement = currentElement->nextElement;
        row++;
      }
      break;
    default:
      inputHandled = 0;
    }

  
  //debug("New selected element: %s", component->treeview_properties.selectedElement->texts.table[2]);
  if (updateThisCMP) {
    updateComponent(component, 0);
    debug("New selected element: %d", component->treeview_properties.selectedElement);
  }
  if(redrawWholeComponent){
    //Mark all elements as updated
    updateComponent(component, 0);
    TreeViewElement * current = component->treeview_properties.child;
    while(current != NULL){
      //current->isUpdated = 1;
      current = getNextTreeViewElement(current, current->collapsed);
    }
  }
  
  // Update selected object
  selectedTreeElem = component->treeview_properties.selectedElement;
  if (objectManagerData->lastSelectedElement != selectedTreeElem){
    objectManagerData->lastSelectedElement = selectedTreeElem;
    updateComponent(viewport, 0);
  }
  if (selectedTreeElem != NULL && selectedTreeElem->data != NULL){
    selectedObject = (Object *) selectedTreeElem->data;
  }

  //Calculates the command hints
  //calculateHintsObjectManager();

  // component->isUpdated = 1;
  if (updateThisCMP) updateComponent(component, 0);
  //updateComponent(objectTreeView, 0);
  return inputHandled;
}

void calculateHintsObjectManager(){
  //Update the text label on the command status
  if (objectTreeView->isVisible == 1){
    char * commandHint = malloc(sizeof(char) * 100);
    switch (objectManagerData->movementMode){
      case (1):
        sprintf(commandHint, "Translating");
        break;
      case (2):
        sprintf(commandHint, "Rotating");
        break;
      case (3):
        sprintf(commandHint, "Scaling");
        break;
    }
    sprintf(commandHint, "%s - x%.2f", commandHint, objectManagerData->scaler);
    insertString(commandHint, &(commandHintComponent->text_properties.content));

    //Update the text label on the actions hint
    char * actionHint = malloc(sizeof(char) * 1000);
    actionHint[0] = '\0';

    if (objectManagerData->global == 1){
      sprintf(actionHint, "g) Disable global mode   ");
    }else{
      sprintf(actionHint, "g) Enable global mode   ");
    }

    sprintf(actionHint, "%shjkl) Navigate tree view   ", actionHint);

    if (objectManagerData->movementMode != 3){
      sprintf(actionHint, "%s   \e[38;2;255;0;0mws) X Axis    \e[38;2;0;255;0mad) Y Axis    \e[38;2;0;0;255mAD) Z Axis", actionHint);
    }
    //objectTreeView->actionHint = actionHint;
    insertString(actionHint, &(objectTreeView->actionHint));
    //objectPropertiesComponent->actionHint = "";
    insertString("", &(objectPropertiesComponent->actionHint));
    free(actionHint);
    free(commandHint);
  }else{
    //objectTreeView->actionHint = "";
    insertString("", &(objectTreeView->actionHint));
    calculateHintSettingsWidget(objectPropertiesComponent);
  }
}

void calculateHintSettingsWidget(Component * settings){
  Settings * settingsComponent = &settings->settings_properties;
  if (!settingsComponent->editing){
    insertString("jk) Navigate component   \u21B5) Modify value   ESC) Exit", &(settings->actionHint));
    insertString("", &(commandHintComponent->text_properties.content));
    return;
  }

  insertString("Editing field...", &(commandHintComponent->text_properties.content));
  char * buffer;
  switch(settingsComponent->focusElement->fieldType){
    case number_s:
      buffer = "hl) Moving   jk) Change number   0..9) Insert number   ESC) Exit edition";
      break;
    case line_text_s:
      buffer = "󰁍󰁔) Move cursor   ESC) Exit edition";
      break;
    case check_s:
      break;
    case list_s:
      buffer = "jk) Change selection   ESC) Exit edition";
      break;
    default:
      buffer = "";
      break;
  }
    insertString(buffer, &(settings->actionHint));
}

void calculateCommandHintViewport(){
  char * commandHint = malloc(sizeof(char) * 100);
  sprintf(commandHint, "Moving camera - x%.2f", viewport->viewport_properties.movementScaler);
  //commandHintComponent->text_properties.content = commandHint;
  insertString(commandHint, &(commandHintComponent->text_properties.content));
  free(commandHint);
}


void handleSelectedObjectAction(char keypress, float scaler){
  switch (objectManagerData->movementMode) {
    case (1):
      // Move
      if (objectManagerData->global){
        switch (keypress){
          case 'w': selectedObject->pos.x += scaler; break;
          case 's': selectedObject->pos.x -= scaler; break;
          case 'a': selectedObject->pos.y -= scaler; break;
          case 'd': selectedObject->pos.y += scaler; break;
          case 'A': selectedObject->pos.z -= scaler; break;
          case 'D': selectedObject->pos.z += scaler; break;
          default: ;
        }
      }else{
        mat4 rotationMatrix;
        glm_euler_xyz((vec3){deg2rad(selectedObject->rot.x),
                        deg2rad(selectedObject->rot.y),
                        deg2rad(selectedObject->rot.z)},
                        rotationMatrix);
        Vector3d axis;
        switch (keypress){
          case 'w':
          case 's': 
            axis.x = rotationMatrix[0][0];
            axis.y = rotationMatrix[0][1];
            axis.z = rotationMatrix[0][2];
            break;
          case 'a':
          case 'd': 
            axis.x = rotationMatrix[1][0];
            axis.y = rotationMatrix[1][1];
            axis.z = rotationMatrix[1][2];
            break;
          case 'A':
          case 'D': 
            axis.x = rotationMatrix[2][0];
            axis.y = rotationMatrix[2][1];
            axis.z = rotationMatrix[2][2];
            break;
          default: ;
        }
        axis = normalizeVector(axis);
        float factor = scaler;
        if (keypress == 'a'  || keypress == 'A' || keypress == 's'){
          factor = -scaler;
        }
        selectedObject->pos.x += factor * axis.x;
        selectedObject->pos.y += factor * axis.y;
        selectedObject->pos.z += factor * axis.z;

      }
      break;
    case (3):
      // Scale
      //if (objectManagerData->uniformScaling == 1){
      float factor = scaler;
      if (keypress == 'a'  || keypress == 'A' || keypress == 's'){
        factor = -scaler;
      }
      selectedObject->scale.x += factor;
      selectedObject->scale.y += factor;
      selectedObject->scale.z += factor;
      /*}else if(objectManagerData->global == 0){
        switch (keypress){
          case 'w': selectedObject->scale.x += scaler; break;
          case 's': selectedObject->scale.x -= scaler; break;
          case 'a': selectedObject->scale.y -= scaler; break;
          case 'd': selectedObject->scale.y += scaler; break;
          case 'A': selectedObject->scale.z -= scaler; break;
          case 'D': selectedObject->scale.z += scaler; break;
          default: ;
        }
      }else{
        mat4 rotationMatrix;
        glm_euler_xyz((vec3){deg2rad(selectedObject->rot.x),
                        deg2rad(selectedObject->rot.y),
                        deg2rad(selectedObject->rot.z)},
                        rotationMatrix);
        Vector3d axis;
        switch (keypress){
          case 'w':
          case 's': 
            axis.x = rotationMatrix[0][0];
            axis.y = rotationMatrix[0][1];
            axis.z = rotationMatrix[0][2];
            break;
          case 'a':
          case 'd': 
            axis.x = rotationMatrix[1][0];
            axis.y = rotationMatrix[1][1];
            axis.z = rotationMatrix[1][2];
            break;
          case 'A':
          case 'D': 
            axis.x = rotationMatrix[2][0];
            axis.y = rotationMatrix[2][1];
            axis.z = rotationMatrix[2][2];
            break;
          default: ;
        }
        axis = normalizeVector(axis);
        float factor = scaler;
        if (keypress == 'a'  || keypress == 'A' || keypress == 's'){
          factor = -scaler;
        }
        selectedObject->scale.x += factor * axis.x;
        selectedObject->scale.y += factor * axis.y;
        selectedObject->scale.z += factor * axis.z;
        debug("New scale axis: %.2f, %.2f, %.2f", axis.x, axis.y, axis.z);
      }*/
      break;
    case (2):
      //Rotating
      //Calculate the current rotation matrix oldRot
      vec3 axis;
      float angle = 10.0f * scaler;
      //Get the axis to spin around
      switch (keypress){
        case 'w': 
          axis[0] = 1;
          axis[1] = 0;
          axis[2] = 0;
          break;
        case 's': 
          axis[0] = 1;
          axis[1] = 0;
          axis[2] = 0;
          angle *= -1.0f;
          break;
        case 'a': 
          axis[0] = 0;
          axis[1] = 1;
          axis[2] = 0;
          angle *= -1.0f;
          break;
        case 'd': 
          axis[0] = 0;
          axis[1] = 1;
          axis[2] = 0;
          break;
        case 'A': 
          axis[0] = 0;
          axis[1] = 0;
          axis[2] = 1;
          angle *= -1.0f;
          break;
        case 'D': 
          axis[0] = 0;
          axis[1] = 0;
          axis[2] = 1;
          break;
        default: ;
      }
      rotateObject(selectedObject, axis, angle);
      break;
  }
}

/*Function that handles the default operation of a cmp. It passes the onclick to
 * the first available child*/
int handleDefaultInput(Component *component, char keypress) {
  for (int i = 0; i < component->childCount; i++) {
    if (component->children[i]->onKeyPress != NULL) {
      int result = component->children[i]->onKeyPress(component->children[i], keypress);
      if (result == 1) return 1;
    }
  }
  return 0;
}

void handleInputNoFocus(char keypress){
  switch (keypress){
    case '1':
      focusCmp(topMenu);
      break;
    case '2':
      focusCmp(viewport);
      break;
    case '3':
      focusCmp(objectManagerComponent);
      break;
  }
}


int handleViewportInput(Component * component, char keypress){
  int inputHandled = 1;
  //Vector3d cameraPosition = ACTIVE_CAMERA.pos;
  Camera myCam = component->viewport_properties.vp_settings->render_settings->active_camera;
  switch (keypress){
    case 27:
      focusCmp(NULL);
      //commandHintComponent->text_properties.content = "\0";
      insertString("\0", &(commandHintComponent->text_properties.content));
      updateComponent(component, 0);
      updateComponent(component->parent, 0);
      break;

    case 'w':
    case 'a':
    case 's':
    case 'd':
    case 'i':
    case 'o':
      //Movement
      float scaler = component->viewport_properties.movementScaler;
      Vector3d movVector;

      //Get the movement vector and scaler
      switch(keypress){
        case 'w': 
          movVector = myCam.up;
          scaler *= -1;
          break;
        case 's':
          movVector = myCam.up;
          break;
        case 'd': 
          movVector = myCam.side;
          scaler *= -1;
          break;
        case 'a':
          movVector = myCam.side;
          break;
        case 'i': 
          movVector = myCam.dir;
          scaler *= 7; // So zoom at same speed as other movement
          break;
        case 'o':
          movVector = myCam.dir;
          scaler *= -1*7; // So zoom at same speed as other movement
          break;
      }
      //Transpose the camera position to the new location
      myCam.pos = vect_sum(myCam.pos, movVector, scaler);
      component->viewport_properties.vp_settings->render_settings->active_camera.pos = myCam.pos;

      //Calculate the new rotation point
      component->viewport_properties.rotationPoint = getPixelDepthCoordinates(
          (int)(component->viewport_properties.vp_settings->screen_width/2),
          (int)(component->viewport_properties.vp_settings->screen_height/2),
          component->viewport_properties.vp_settings);
      updateComponent(component, 0);
      break;

    case '+':
      component->viewport_properties.movementScaler *= 10;
      calculateCommandHintViewport();
      updateComponent(component, 0);
      break;
    case '-':
      component->viewport_properties.movementScaler /= 10;
      calculateCommandHintViewport();
      updateComponent(component, 0);
      break;

    case 'W':
    case 'A':
    case 'S':
    case 'D':
      //Rotation
      //Rotate around the rotation point and camera up vector
      Vector3d rotationVector;
      debug("Old camera coords: %.2f, %.2f, %.2f", myCam.pos.x, myCam.pos.y, myCam.pos.z);
      float rotationAngle = component->viewport_properties.movementScaler * 10;
      switch(keypress){
        case 'W': 
          rotationVector = myCam.side;
          rotationAngle *= -1;
          break;
        case 'S':
          rotationVector = myCam.side;
          break;
        case 'D': 
          rotationVector = myCam.up;
          break;
        case 'A':
          rotationVector = myCam.up;
          rotationAngle *= -1;
          break;
      }
      Vector3d rotationPoint = component->viewport_properties.rotationPoint;
      Quaternion rotationQuat = newQuat(rotationVector, deg2rad(rotationAngle));

      //Calculate the new coordinates
      myCam.pos = vect_translation(myCam.pos, rotationPoint, 1);
      myCam.pos = vect_rot(myCam.pos, rotationQuat);
      myCam.pos = vect_translation(myCam.pos, rotationPoint, 0);

      //Rotate the camera vectors in the inverse angle as the camera rotation for stay focusing the same point
      //rotationQuat = newQuat(rotationVector, deg2rad(-rotationAngle));
      myCam.up = vect_rot(myCam.up, rotationQuat);
      myCam.side = vect_rot(myCam.side, rotationQuat);
      myCam.dir = vect_rot(myCam.dir, rotationQuat);

      //Update the camera
      component->viewport_properties.vp_settings->render_settings->active_camera = myCam;
      debug("New camera coords: %.2f, %.2f, %.2f", myCam.pos.x, myCam.pos.y, myCam.pos.z);
      updateComponent(component, 0);
      break;
    default:
      inputHandled = 0;
  }

  return inputHandled;
}

int handleImportSTLInput(Component * rootComponent, char keypress){
  debug("Handling keypress on ImportSTL. Input: %c", keypress);
  int keyHandled = 1;
  Component * actualFloatingWindow = rootComponent->children[0];
  Component * urlBox = actualFloatingWindow->children[0];
  Component * urlInput = urlBox->children[1];
  Component * treeView = actualFloatingWindow->children[1]->children[0];
  Component * viewport = actualFloatingWindow->children[2];
  Component * viewportRenderer = viewport->children[0];
  Component * commandHint = actualFloatingWindow->children[3]->children[0];

  ImportStlWindowData * extraData = rootComponent->extraData;
  
  // Try to handle with children
  int old_state = extraData->currentState;

  //Otherwise handle it here
  switch(extraData->currentState){
    case 0:
      // Treeview Movement
      switch(keypress){
        case 27:
          //Exit component
          //focusBuffer(&parentComponent);
          focusCmp(objectManagerComponent);
          deleteBufferStackComponent(importSTLWindow);
          //focusComponent = objectManagerComponent;
          importSTLWindow = NULL;
          return 1;
          break;
        case 'j':
        case 'k':
          keyHandled = defaultTreeViewInputHandler(treeView, keypress);
          break;
        case 'l':
          char * pathToScan = ((char *) (treeView->treeview_properties.selectedElement->data));
          debug("Path to scan %s", pathToScan);
          if (isFolder(pathToScan)){
            scanAndFillDirectoryTreeView(pathToScan, treeView);
            updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);
          }else{
            //It's not a folder, try to import the stl containing it
            Object * obj = importStl(
                pathToScan,
                (Vector3d){1, 1, 1},
                (Vector3d){0, 0, 0},
                viewportRenderer->viewport_properties.vp_settings);

            if (obj == NULL) break;
            ObjectListNode * curretObjectNode = viewportRenderer->viewport_properties.vp_settings->scene_objects;

            Object prevObject = curretObjectNode->next->object;
            if (prevObject.tipo == Malla){
              free(prevObject.p_malla);
            }
            if (prevObject.material != NULL){
              free(prevObject.material);
            }
            free(curretObjectNode->next);
            curretObjectNode->next = NULL;

            obj->visible = 1;
            
            // Get the bounding box:
            Vector3d max_b = {0, 0, 0};
            Vector3d min_b = {0, 0, 0};
            Polygon * pol = NULL;
            for (int pol_index = 0; pol_index<obj->p_malla->n_polygon; pol_index++){
              if(pol == NULL){
                pol = &obj->p_malla->polygons[pol_index];
                max_b = (Vector3d){pol->p1.x, pol->p1.y, pol->p1.z};
                min_b = (Vector3d){pol->p1.x, pol->p1.y, pol->p1.z};
              }
              pol = &obj->p_malla->polygons[pol_index];
              // X
              Vector3d points[] = {pol->p1, pol->p2, pol->p3};
              for(int i = 0; i<3; i++){
                if (pol->p1.x > max_b.x){
                  max_b.x = pol->p1.x;
                }
                if (pol->p1.x < min_b.x){
                  min_b.x = pol->p1.x;
                }
                // Y
                if (pol->p1.y > max_b.y){
                  max_b.y = pol->p1.y;
                }
                if (pol->p1.y < min_b.y){
                  min_b.y = pol->p1.y;
                }
                // Z
                if (pol->p1.z > max_b.z){
                  max_b.z = pol->p1.z;
                }
                if (pol->p1.z < min_b.z){
                  min_b.z = pol->p1.z;
                }
              }
            }

            debug("Bounding box of object: \nMax(%f, %f, %f), \nMin(%f, %f, %f)",
                max_b.x,
                max_b.y,
                max_b.z,
                min_b.x,
                min_b.y,
                min_b.z);

            debug("Object center: %f, %f, %f",
                (max_b.x + min_b.x) /2,
                (max_b.y + min_b.y) /2,
                (max_b.z + min_b.z) /2
                );

            obj->pos.x = -(max_b.x + min_b.x) /2;
            obj->pos.y = -(max_b.y + min_b.y) /2;
            obj->pos.z = -(max_b.z + min_b.z) /2;

            //Calculate the camera position

            // Get the scale factor for different points
            Camera cam = viewportRenderer->viewport_properties.vp_settings->render_settings->active_camera;
            cam.pos = (Vector3d){50, 50, 50};
            cam.dir = (Vector3d){0, 0, 0};
            cam.fov = 45;
            cam.dir = normalizeVector(vect_sum((Vector3d){0, 0, 0}, cam.pos, -1));
            cam.side = normalizeVector(vectProd(cam.dir, (Vector3d){0, 0, 1}));
            cam.up = normalizeVector(vectProd(cam.dir, cam.side));

            Vector3d vToCheck[] = {
              (Vector3d){min_b.x + obj->pos.x,
                        min_b.y + obj->pos.y,
                        max_b.z + obj->pos.z},
              (Vector3d){max_b.x + obj->pos.x,
                        max_b.y + obj->pos.y,
                        min_b.z + obj->pos.z},
              (Vector3d){max_b.x + obj->pos.x,
                        min_b.y + obj->pos.y,
                        max_b.z + obj->pos.z},
              (Vector3d){min_b.x + obj->pos.x,
                        max_b.y + obj->pos.y,
                        max_b.z + obj->pos.z}
            };

            Vector3d rotAxis[] = {
              cam.side,
              (Vector3d) {-cam.side.x, -cam.side.y, -cam.side.z},
              cam.up,
              (Vector3d) {-cam.up.x, -cam.up.y, -cam.up.z}
            };

            int scrWidth = viewportRenderer->viewport_properties.vp_settings->screen_width;
            int scrHeight = viewportRenderer->viewport_properties.vp_settings->screen_height;
            int minScreenDims = (scrWidth < scrHeight) ? scrWidth : scrHeight;
            float alphaToCheck[] = {
              (float) cam.fov/2 * scrHeight/minScreenDims,
              (float) cam.fov/2 * scrHeight/minScreenDims,
              (float) cam.fov/2 * scrWidth/minScreenDims,
              (float) cam.fov/2 * scrWidth/minScreenDims,
            };

            float distance = 0;
            Vector3d c = {0, 0, 0};
            Vector3d pc = normalizeVector(vect_sum(c, cam.pos, -1));
            for (int point_index = 0; point_index < 4; point_index++){
              debug("=== Iter %d ===", point_index);
              float aux_distance = 0;
              //Rotate c over cam axis
              Vector3d pc_rot = vect_rot(pc, newQuat(rotAxis[point_index], deg2rad(alphaToCheck[point_index]))) ;
              Vector3d norm = vectProd(pc_rot, rotAxis[point_index]);

              double d;
              int error = planeLineIntersectionDistance(
                  cam.pos, 
                  norm, 
                  pc,
                  vToCheck[point_index],
                  &d);
              if (error != 0)
                continue;

              aux_distance = d;

              if (point_index == 0){
                distance = aux_distance;
                continue;
              }
              distance = aux_distance > distance ? aux_distance : distance;
            }
            
            Vector3d tVect = vect_sum(
              (Vector3d) {0, 0, 0},
              pc,
              -distance
            );
            Vector3d tVect2 = vect_sum(
              (Vector3d) {0, 0, 0},
              pc,
              -moduloVector(vect_sum(c, cam.pos, -1))*0.2
            );
            debug("Object final distance: %f", distance);
            debug("Move vector: %f, %f, %f", tVect.x, tVect.y, tVect.z);
            //Translate cam
            cam.pos = vect_translation(
                cam.pos,
                tVect,
                0
            );
            cam.pos = vect_translation(
                cam.pos,
                tVect2,
                0
            );
            viewportRenderer->viewport_properties.vp_settings->render_settings->active_camera = cam;

            extraData->currentState = 2;
          }
          break;
        case 'h':
          scanAndFillDirectoryTreeView(treeView->treeview_properties.child->data, treeView);
          updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);

          break;
        case 'i':
          extraData->currentState = 1;
          insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastUri);
          urlInput->settings_properties.editing = 1;
          //strcpy("Hello there :D", urlInput->settings_properties.focusElement->line_text_data.textContent);
          break;
        default:
          keyHandled = 0;
        break;
      }
      break;
    case 1:
      // Inside URL Input
      if (keypress == 27 || keypress == '\n'){
        extraData->currentState = 0;
        urlInput->settings_properties.editing = 0;
        if (keypress == '\n'){
          char * urlToScan;
          //urlInput->settings_properties.focusElement->line_text_data.textContent;
          SettingsElement * focusElement = urlInput->settings_properties.focusElement;
          if (focusElement != NULL){
            urlToScan = focusElement->line_text_data.textContent;
            debug("Url to scan %s", urlToScan);

            if (isFolder(urlToScan)){
              scanAndFillDirectoryTreeView(urlToScan, treeView);
              updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);
            }
          }
        }else{
          insertString(extraData->lastUri, &urlInput->settings_properties.child->line_text_data.textContent);
          int urlLength = strlen(urlInput->settings_properties.child->line_text_data.textContent);
          urlInput->settings_properties.child->line_text_data.cursorPosition = urlLength;
        }
      }else{
        keyHandled = urlInput->onKeyPress(urlInput, keypress);
      }
      break;
    case 2:
      // Inside viewport
      switch (keypress){
        case '\n':
            //Add the STL
            char * stlPath = ((char *) (treeView->treeview_properties.selectedElement->data));
            if (isFolder(stlPath)){
              break;
            }else{
              //It's not a folder, try to import the stl containing it
              loadNewObject(stlPath, 0);
            }
            focusCmp(objectManagerComponent);
            deleteBufferStackComponent(importSTLWindow);
            //focusComponent = objectManagerComponent;
            importSTLWindow = NULL;
            return 1;
        case 27:
          extraData->currentState = 0;
          break;
        case 'W':
        case 'A':
        case 'S':
        case 'D':
          viewportRenderer->viewport_properties.rotationPoint = (Vector3d){0, 0, 0};
          handleViewportInput(viewportRenderer, keypress);
          //viewportRenderer.treeVoiew:
        }
      break;
    default:
      keyHandled = 0;
    break;
  }

  switch(extraData->currentState){
    case 0:
      urlBox->borderColor = BORDER_COLOR;
      treeView->parent->borderColor = BORDER_SELECTED;
      viewport->borderColor = BORDER_COLOR;
      insertString("hjkl) Navigate tree  l) Preview model  ESC) Cancel", &(commandHint->text_properties.content));
      break;
    case 1:
      urlBox->borderColor = BORDER_SELECTED;
      treeView->parent->borderColor = BORDER_COLOR;
      viewport->borderColor = BORDER_COLOR;
      insertString("ESC) Exit insertion  \u21B5) Confirm insertion", &(commandHint->text_properties.content));
      break;
    case 2:
      urlBox->borderColor = BORDER_COLOR;
      treeView->parent->borderColor = BORDER_COLOR;
      viewport->borderColor = BORDER_SELECTED;
      insertString("WASD) rotate view  ESC) Exit preview  \u21B5) Import model", &(commandHint->text_properties.content));
      break;
  }

  Component * stateCmpMap[] = {treeView->parent, urlBox, viewport};
  updateComponent(stateCmpMap[old_state], 0);
  updateComponent(stateCmpMap[extraData->currentState], 0);
  if(old_state != extraData->currentState)
    updateComponent(commandHint->parent, 0);

  return keyHandled;
}

void updateUrlInputFromTreeview(Component * treeView, SettingsElement * urlInput){
  int url_len = strlen(treeView->treeview_properties.child->data)-3;
  if(urlInput->line_text_data.textContent != NULL){
    free(urlInput->line_text_data.textContent);
  }
  urlInput->line_text_data.textContent = calloc(sizeof(char)*(urlInput->line_text_data.maxTextSize+1), sizeof(char));
  urlInput->line_text_data.textContent[urlInput->line_text_data.maxTextSize] = '\0';
  strncpy(urlInput->line_text_data.textContent,
      treeView->treeview_properties.child->data,
      url_len);
  urlInput->line_text_data.textContent[strlen(urlInput->line_text_data.textContent)] = '\0';
  urlInput->line_text_data.cursorPosition = url_len;

  return;
}

int handleSettingInput(Component *component, char keypress) {
  debug("Handling keypress on settings input: %c", keypress);
  Settings * settings = &component->settings_properties;
  int keyHandled = 1;
  if (settings->focusElement == NULL){
    return 1;
  }
  if (settings->editing == 1){
    //Handle keypress on the focused field
    switch(settings->focusElement->fieldType){
      case number_s:
        keyHandled = handleSettingsNumberFieldKeypress(component, keypress);
        break;
      case line_text_s:
        keyHandled = handleSettingsLineTextKeypress(component, keypress);
        break;
      case list_s:
        keyHandled = handleSettingsListKeypress(component, keypress);
        break;
      default:
        keyHandled = 0;
        break;
    }
  }else{
    //Handle keypress on settings component without field in focus
    SettingsElement * nextSettingElement = settings->focusElement;
    int offset = 0;
    switch(keypress){
      case 'j':
        //Go down
        nextSettingElement = nextSettingElement->nextElement;
        while(nextSettingElement != NULL){
          offset++;
          if (nextSettingElement != NULL && nextSettingElement->fieldType != title_s){
            settings->focusElement = nextSettingElement;
            settings->focusElementIndex += offset;
            break;
          }
          nextSettingElement = nextSettingElement->nextElement;
        }
        break;
      case 'k':
        //Go up
        nextSettingElement = nextSettingElement->previousElement;
        while(nextSettingElement != NULL ){
          offset++;
          if (nextSettingElement != NULL && nextSettingElement->fieldType != title_s){
            settings->focusElement = nextSettingElement;
            settings->focusElementIndex -= offset;
            break;
          }
          nextSettingElement = nextSettingElement->previousElement;
        }
        break;
      case '\n':
        //Enter pressed
        if (settings->focusElement->fieldType != title_s){
          settings->editing = 1;
          switch(settings->focusElement->fieldType){
            case number_s:
              settings->focusElement->number_data.multiplyer = 1;
              break;
            case check_s:
              settings->editing = 0;
              settings->focusElement->check_data.status++;
              if (settings->focusElement->check_data.status > 1){
                if (settings->focusElement->check_data.triState){
                  settings->focusElement->check_data.status = -1;
                }else{
                  settings->focusElement->check_data.status = 0;
                }
              }
              //Handle the callback
              if (component->settings_properties.fieldUpdated != NULL){
                component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
              }
              break;
            default:
              break;
          }
        }
        break;
      case 27:
        //Exit component
        component->isVisible = 0;
        component->parent->children[0]->isVisible = 1;
        updateComponent(component->parent, 0);
        break;
      default:
        keyHandled = 0;
        break;
    }
  }
  updateComponent(component, 0);
  return keyHandled;
}

/*Function that handles the keypress when a number input is focused*/
int handleSettingsNumberFieldKeypress(Component * component, char keypress){
  Settings * settings = &component->settings_properties;
  int keyHandled = 1;
  switch(keypress){
    case 27:
      //Exit focused input
      settings->editing = 0;
      break;
    case 'j':
      // Down pressed
      //Decrease the input number
      if (settings->focusElement->number_data.float_type == 0){
        if (settings->focusElement->number_data.int_value > 0 ||
            (settings->focusElement->number_data.multiplyer < 
            (settings->focusElement->number_data.int_value - (INT_MIN+1)))){
          settings->focusElement->number_data.int_value -= (int) settings->focusElement->number_data.multiplyer;
        }else{
          settings->focusElement->number_data.int_value = INT_MIN+1;
        }
      }else{
      if (settings->focusElement->number_data.float_value > 0 ||
          (settings->focusElement->number_data.multiplyer < 
            (settings->focusElement->number_data.float_value - INT_MIN))){
          settings->focusElement->number_data.float_value -= settings->focusElement->number_data.multiplyer;
        }else{
          settings->focusElement->number_data.float_value = INT_MIN+1.0f;
        }
      }
      if (component->settings_properties.fieldUpdated != NULL){
        component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
      }
      break;
    case 'k':
      //Up pressed
      //Increase the input number
      if (settings->focusElement->number_data.float_type == 0){
        if (settings->focusElement->number_data.int_value < 0 ||
            (settings->focusElement->number_data.multiplyer < 
            (INT_MAX - settings->focusElement->number_data.int_value))){
          settings->focusElement->number_data.int_value += (int) settings->focusElement->number_data.multiplyer;
        }else{
          settings->focusElement->number_data.int_value = INT_MAX-1;
        }
      }else{
        if (settings->focusElement->number_data.float_type < 0 ||
            (settings->focusElement->number_data.multiplyer < 
            (INT_MAX - settings->focusElement->number_data.float_value))){
          settings->focusElement->number_data.float_value += settings->focusElement->number_data.multiplyer;
        }else{
          settings->focusElement->number_data.float_value = INT_MAX-1.0f;
        }
      }
      if (component->settings_properties.fieldUpdated != NULL){
        component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
      }
      break;
    case 'l':
      //Up pressed
      switch(settings->focusElement->fieldType){
        case number_s:
          if (settings->focusElement->number_data.float_type == 0){
            if (settings->focusElement->number_data.multiplyer > 2) settings->focusElement->number_data.multiplyer /= 10;
          }else{
            float inputNumber = settings->focusElement->number_data.multiplyer;
            inputNumber = inputNumber < 0 ? -inputNumber : inputNumber;
            if (inputNumber > 0.00001f) settings->focusElement->number_data.multiplyer /= 10.0f;
            settings->focusElement->number_data.multiplyer = powf(10.0f, roundf(log10f(settings->focusElement->number_data.multiplyer)));
          }
        default:
          break;
      }
      break;
    case 'h':
      //Up pressed
      switch(settings->focusElement->fieldType){
        case number_s:
          if (settings->focusElement->number_data.multiplyer <= (INT_MAX * 0.15)){
            settings->focusElement->number_data.multiplyer *= 10.0f;
          }
          settings->focusElement->number_data.multiplyer = powf(10.0f, roundf(log10f(settings->focusElement->number_data.multiplyer)));
        default:
          break;
      }
      break;
    case 'c':
      if (settings->focusElement->number_data.float_type == 0){
        settings->focusElement->number_data.int_value = 0;
      }else{
        settings->focusElement->number_data.float_value = 0;
      }
      settings->focusElement->number_data.multiplyer = 1.0f;
      if (component->settings_properties.fieldUpdated != NULL){
        component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
      }
      break;
    case '0'...'9':
      //To keep it simple, set the pressed number as the current multiplyer number.
      //Take what's on the left and what's on the right. Add those up with the new input value
      float multiplyer = settings->focusElement->number_data.multiplyer;
      int pressedNumber = keypress - '0';
      if (settings->focusElement->number_data.float_type == 1){
        //Float number
        float inputNumber = settings->focusElement->number_data.float_value;
        int leftPart = (int) floor(inputNumber/(multiplyer*10.0f));
        int currentPart = (int) floor(inputNumber/multiplyer);
        float rightPart = inputNumber - (currentPart*multiplyer);
        settings->focusElement->number_data.float_value = leftPart*multiplyer*10.0f +
          pressedNumber * multiplyer + 
          rightPart;
      }else{
        //Int Number
        int inputNumber = settings->focusElement->number_data.int_value;
        int leftPart = (int) floor(inputNumber/(multiplyer*10.0f));
        int currentPart = (int) floor(inputNumber/multiplyer);
        float rightPart = inputNumber - (currentPart*multiplyer);
        settings->focusElement->number_data.float_value = leftPart*multiplyer*10 +
          pressedNumber * multiplyer + 
          rightPart;

      }
      if (component->settings_properties.fieldUpdated != NULL){
        component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
      }
      break;
    default:
      keyHandled = 0;
      break;
  }
  return keyHandled;
}



int handleSettingsLineTextKeypress(Component * component, char keypress){
  debug("Handling keypress on line text input");
  Settings * cmpSettings = &component->settings_properties;
  LineTextSetting * lineSettings = &cmpSettings->focusElement->line_text_data;

  int line_width = lineSettings->width != -1 ? lineSettings->width : component->real_width;

  int keyHandled = 1;
  switch(keypress){
    case 27:
      //Exit focused input
      cmpSettings->editing = 0;
      if (component->settings_properties.fieldUpdated != NULL){
        component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
      }
      break;
    case (char) 255:
    case (char) 254:
      //Ignore up and down arrows
      break;
    case (char) 253:
      //Move cursor left
      if (lineSettings->cursorPosition == (strlen(lineSettings->textContent))){
        break;
      }
      lineSettings->cursorPosition++;
      if (lineSettings->cursorPosition > (lineSettings->offset + line_width -1)){
        lineSettings->offset++;
      }
      break;
    case (char) 252:
      //Move cursor right
      if (lineSettings->cursorPosition == 0){
        break;
      }
      lineSettings->cursorPosition--;
      if (lineSettings->cursorPosition < lineSettings->offset){
        lineSettings->offset--;
      }
      break;
      
    case '\n':
      //Prevent the enter from doing something
      break;

    case '':
      //Backspace, shift all buffer from cursor to the left
      if (lineSettings->cursorPosition == 0) break;
      memmove(lineSettings->textContent + lineSettings->cursorPosition-1,
          lineSettings->textContent + lineSettings->cursorPosition,
          strlen(lineSettings->textContent) - lineSettings->cursorPosition +1
          );

      //Move cursor one position left
      if (lineSettings->cursorPosition > 0){
          lineSettings->cursorPosition--;
      }
      break;
    case (char) 251:
      //Sup, shift all buffer from cursor to the left
      memmove(lineSettings->textContent + lineSettings->cursorPosition,
          lineSettings->textContent + lineSettings->cursorPosition+1,
          strlen(lineSettings->textContent) - lineSettings->cursorPosition
          );
      break;
    default:
      //Any key press
      //Shift all chars to right from the cursor position onwards
      int contentEnd = strlen(lineSettings->textContent)-1;
      lineSettings->textContent[contentEnd+1] = '\0';
      if (contentEnd > (lineSettings->maxTextSize-2)) contentEnd = lineSettings->maxTextSize - 2;
      memmove(lineSettings->textContent + lineSettings->cursorPosition + 1,
          lineSettings->textContent + lineSettings->cursorPosition,
          contentEnd - lineSettings->cursorPosition +1
          );
      lineSettings->textContent[lineSettings->cursorPosition] = keypress;

      //Move cursor one position right
      if (lineSettings->cursorPosition < (lineSettings->maxTextSize - 1)){
          lineSettings->cursorPosition++;
      }

      break;
  }
  return keyHandled;
}

int handleSettingsCheckKeypress(Component * component, char keypress){
  Settings * cmpSettings = &component->settings_properties;
  LineTextSetting * lineSettings = &cmpSettings->focusElement->line_text_data;


  int keyHandled = 1;
  switch(keypress){
    case 27:
      //Exit focused input
      cmpSettings->editing = 0;
      if (component->settings_properties.fieldUpdated != NULL){
        component->settings_properties.fieldUpdated(component->settings_properties.focusElementIndex, component->settings_properties.focusElement);
      }
      break;
    case (char) 253:
      //Move cursor left
      if (lineSettings->cursorPosition == (strlen(lineSettings->textContent))){
        break;
      }
      lineSettings->cursorPosition++;
      if (lineSettings->cursorPosition > (lineSettings->offset + lineSettings->width-1)){
        lineSettings->offset++;
      }
      break;
    case (char) 252:
      //Move cursor right
      if (lineSettings->cursorPosition == 0){
        break;
      }
      lineSettings->cursorPosition--;
      if (lineSettings->cursorPosition < lineSettings->offset){
        lineSettings->offset--;
      }
      break;
      
    case '\n':
      //Prevent the enter from doing something
      break;

    case '':
      //Backspace, shift all buffer from cursor to the left
      if (lineSettings->cursorPosition == 0) break;
      memmove(lineSettings->textContent + lineSettings->cursorPosition-1,
          lineSettings->textContent + lineSettings->cursorPosition,
          strlen(lineSettings->textContent) - lineSettings->cursorPosition +1
          );

      //Move cursor one position left
      if (lineSettings->cursorPosition > 0){
          lineSettings->cursorPosition--;
      }
      break;
    default:
      //Any key press
      //Shift all chars to right from the cursor position onwards
      int contentEnd = strlen(lineSettings->textContent)-1;
      lineSettings->textContent[contentEnd+1] = '\0';
      if (contentEnd > (lineSettings->maxTextSize-2)) contentEnd = lineSettings->maxTextSize - 2;
      memmove(lineSettings->textContent + lineSettings->cursorPosition + 1,
          lineSettings->textContent + lineSettings->cursorPosition,
          contentEnd - lineSettings->cursorPosition +1
          );
      lineSettings->textContent[lineSettings->cursorPosition] = keypress;

      //Move cursor one position right
      if (lineSettings->cursorPosition < (lineSettings->maxTextSize - 1)){
          lineSettings->cursorPosition++;
      }

      break;
  }
  return keyHandled;
}

int handleSettingsListKeypress(Component * component, char keypress){
  Settings * cmpSettings = &component->settings_properties;
  ListSetting * listSettings = &cmpSettings->focusElement->list_data;
  int keyHandled = 1;
  switch(keypress){
    case 'j':
      listSettings->selectedIndex++;
      if (listSettings->entries.length <= listSettings->selectedIndex){
        listSettings->selectedIndex--;
      }
    break;
    case 'k':
      listSettings->selectedIndex--;
      if (0 > listSettings->selectedIndex){
        listSettings->selectedIndex = 0;
      }
    break;
    case 27:
      cmpSettings->editing = 0;
      break;
    default:
      keyHandled = 0;
      break;
  }
  
  return keyHandled;
}

int handleDropDownInput(Component *component, char keypress) {
  debug("Handling keypress on drop down menu input: %c", keypress);
  DropDownMenu * settings = &component->dd_menu_properties;
  int currentLevel = 0;
  for (int i = 0; i<10; i++){
    if (settings->selectedIndex[i] == -1){
      break;
    }
    currentLevel = i;
  }
  int keyHandled = 1;
  if (component->isVisible == 0){
    return 0;
  }
  memcpy(settings->oldSelectedIndex, settings->selectedIndex, 10);
  DropDownEntry * auxEntry = NULL;
  int populateTreeView = 0;
  Component * entriesTreeView = NULL;
  DropDownEntry * currentEntry = NULL;
  if(currentLevel == 0){
    //Root level
    auxEntry = settings->entry;
    int entryCounter = -1;
    switch(keypress){
      case 'l':
        // Increase selected index respeting boundries
        settings->selectedIndex[0]++;
        while(auxEntry != NULL){
          entryCounter++;
          if(entryCounter == settings->selectedIndex[0]){
            break;
          }
          auxEntry = auxEntry->next;
        }
        if (settings->selectedIndex[0] > entryCounter){
          settings->selectedIndex[0]--;
        }
        break;
      case 'h':
        // Decrease selected index respeting boundries
        settings->selectedIndex[0]--;
        if (settings->selectedIndex[0] < 0){
          settings->selectedIndex[0] = 0;
        }
        break;
      case '\n':
        //Enter pressed, create the window and go down a level
        Component * floatingWindow = createFloatingWindow();
        Component * actualFloatingWindow = floatingWindow->children[0];
        actualFloatingWindow->heightBias = 0.9f;
        actualFloatingWindow->widthBias = 0.5f;
        
        Component * title = newTextComponent("Title", actualFloatingWindow);
        title->topToTopOf = actualFloatingWindow;
        title->startToStartOf = actualFloatingWindow;
        title->endToEndOf = actualFloatingWindow;
        title->text_properties.bgColor = actualFloatingWindow->backgroundColor;

        Component * treeView = newTreeViewComponent(actualFloatingWindow);
        treeView->topToBottomOf = title;
        treeView->startToStartOf = actualFloatingWindow;
        treeView->endToEndOf = actualFloatingWindow;
        treeView->autoWidth = 2;
        treeView->autoHeight = 2;

        Component * commandHint = newTextComponent("hjkl) Navigate   \u21B5) Execute action    ESC) Exit", actualFloatingWindow);
        commandHint->startToStartOf = actualFloatingWindow;
        commandHint->endToEndOf = actualFloatingWindow;
        commandHint->bottomToBottomOf = actualFloatingWindow;
        commandHint->height = 1;
        commandHint->autoHeight = 0;
        

        treeView->bottomToTopOf = commandHint;

        actualFloatingWindow->childCount = 3;
        actualFloatingWindow->children = malloc(sizeof(Component *)*actualFloatingWindow->childCount);
        actualFloatingWindow->children[0] = title;
        actualFloatingWindow->children[1] = treeView;
        actualFloatingWindow->children[2] = commandHint;


        settings->floatingWindow = floatingWindow;
        entriesTreeView = treeView; 
        populateTreeView = 1;
        settings->selectedIndex[currentLevel+1] = 0;
        focusBuffer(floatingWindow);
        updateComponent(floatingWindow, 1);
        focusComponent = topMenu;
        //focusCmp(topMenu);
        break;
      case 27:
        settings->focused = 0;
        focusCmp(NULL);
        break;
    }
    updateComponent(component, 0);
  }else{
    //Get the floating window
    Component * floatingWindow = (Component *) settings->floatingWindow;
    Component * actualFloatingWindow = floatingWindow->children[0];
    entriesTreeView = actualFloatingWindow->children[1];
    TreeView * treeSettings = &entriesTreeView->treeview_properties;
    TreeViewElement * auxTreeElem = NULL;

    switch(keypress){
      case 27:
        //Back to root level
        //Get rid of the floating window and focus root
        deleteBufferStackComponent(floatingWindow);
        settings->floatingWindow = NULL;
        for(int i = 1; i<10; i++){
          settings->selectedIndex[i] = -1;
        }
        //updateComponent(component, 0);
        break;
      case 'j':
        auxTreeElem = getNextTreeViewElement(treeSettings->selectedElement, 1);
        if (auxTreeElem != NULL){
          treeSettings->selectedElement = auxTreeElem;
        }
        updateComponent(entriesTreeView, 0);
        break;
      case 'k':
        auxTreeElem = getPrevTreeViewElement(treeSettings->selectedElement, 1);
        if (auxTreeElem != NULL){
          treeSettings->selectedElement = auxTreeElem;
        }
        updateComponent(entriesTreeView, 0);
        break;
      case 'l':
        currentEntry = *((DropDownEntry**)treeSettings->selectedElement->data);
        if (currentEntry->child != NULL){
          populateTreeView = 1;
          settings->selectedIndex[currentLevel+1] = 0;
          //updateComponent(entriesTreeView, 0);
        }
        break;
      case 'h':
        if (currentLevel == 1){
          //Back to root level
          //Get rid of the floating window and focus root
          deleteBufferStackComponent(floatingWindow);
          settings->floatingWindow = NULL;
          for(int i = 1; i<10; i++){
            settings->selectedIndex[i] = -1;
          }
        }else{
          populateTreeView = 1;
          settings->selectedIndex[currentLevel] = -1;
          //updateComponent(entriesTreeView, 0);
        }
        break;
      case '\n':
        currentEntry = *((DropDownEntry**)treeSettings->selectedElement->data);
        if (currentEntry->child == NULL){
          //Perform action
          if(currentEntry->action != NULL){
            deleteBufferStackComponent(floatingWindow);
            settings->floatingWindow = NULL;
            focusCmp(NULL);
            currentEntry->action(currentEntry);
            for(int i = 1; i<10; i++){
              settings->selectedIndex[i] = -1;
            }
          }
        }else{
          //Navigate down a level
          populateTreeView = 1;
          settings->selectedIndex[currentLevel+1] = 0;
          //updateComponent(entriesTreeView, 0);
        }
        break;

      default:
        break;
    }

  }

  if (populateTreeView){
    // Here we asume the tree view always has data to fill
    //Get current entry
    char parentName[1024];
    currentEntry = settings->entry;
    if (currentEntry == NULL) return 1;
    for (int i = 0; i<10; i++){
      if (i == 9 || settings->selectedIndex[i+1] == -1) break;
      for (int j = 0; j<settings->selectedIndex[i]; j++){
        currentEntry = currentEntry->next;
      }
      debug("Current entry: %s", currentEntry->title);
      sprintf(parentName, "-- %s --", currentEntry->title);
      currentEntry = currentEntry->child;
    }
    debug("Final title: %s", parentName);
    debug("Final child: %s", currentEntry->title);
    if (currentEntry == NULL) return 1;
    
    Component * floatingWindow = (Component *) settings->floatingWindow;
    Component * actualFloatingWindow = floatingWindow->children[0];
    entriesTreeView = actualFloatingWindow->children[1];
    Component * textCmp = actualFloatingWindow->children[0];
    insertString(parentName, &(textCmp->text_properties.content));
    updateComponent(entriesTreeView, 0);
    updateComponent(textCmp, 1);

    //Populate treeview
    // Clear tree view
    TreeViewElement * parentElement = entriesTreeView->treeview_properties.child;
    if (entriesTreeView->treeview_properties.child != NULL){
      clearTreeViewElements(entriesTreeView);
      parentElement = NULL;
      entriesTreeView->treeview_properties.child = NULL;
    }
    
    //entriesTreeView->treeview_properties.child = element;
    //parentElement = element;
    TreeViewElement * element = NULL;
    while(currentEntry != NULL){
      // Add one entry
      element = newTreeViewElement(parentElement, false);
      if (entriesTreeView->treeview_properties.child == NULL){
        entriesTreeView->treeview_properties.child = element;
        entriesTreeView->treeview_properties.selectedElement = element;
      }
      element->data = malloc(sizeof(DropDownEntry*));
      *((DropDownEntry**) element->data) = currentEntry;
      char auxName[1024];
      if (currentEntry->child != NULL){
        sprintf(auxName, "󰉋 %s", currentEntry->title);
      }else{
        sprintf(auxName, "%s", currentEntry->title);
      }
      addStringToTable(auxName, &element->texts);

      parentElement = element;
      currentEntry = currentEntry->next;
    }
    entriesTreeView->treeview_properties.selectedElement = entriesTreeView->treeview_properties.child;

  }
  return 1;

}

//**************************************************************
//            Top Menu Action Functions
//**************************************************************
void importSTLAction(DropDownEntry * ddEntry){
  showImportSTLWindow();
}

/*Function that imports a new object to the scene
 * uri: path to the object
 * format: 0 stl*/
void loadNewObject(char * uri, int format){
  debug("Loading new object: %s", uri);
  Object * createdObject;
  if(format == 0){
    createdObject = importStl(uri, (Vector3d){1, 1, 1}, (Vector3d){0, 0, 0}, NULL);
    createdObject->visible = 1;
    createdObject->overlay = 0;
  }



  debug("Object created: %d", createdObject);
  if(createdObject == NULL) return;
  debug("Object imported! Adding object to object manager");

  
  //Add element to top of the object manager
  //TODO: Move this to a new function
  TreeViewElement * treeViewElem = newTreeViewElement(NULL, 0);
  if (objectTreeView->treeview_properties.child == NULL){
    objectTreeView->treeview_properties.child = treeViewElem;
  }else{
    //First item has new previous
    objectTreeView->treeview_properties.child->prevElement = treeViewElem;
    //objectTreeView->treeview_properties.child->status = 0;
    treeViewElem->parentElement = objectTreeView->treeview_properties.child->parentElement;
    //objectTreeView->treeview_properties.child->parentElement = NULL;
    //New inserted item has the previous first as next
    treeViewElem->nextElement = objectTreeView->treeview_properties.child;
    
    //The new object base child has changed
    objectTreeView->treeview_properties.child = treeViewElem;
  }

  //Get the file name
  char objectName[1024];
  int nameStartIndex = 0;
  int nameEndIndex = 0;
  int uriLen = strlen(uri);
  for (int i = uriLen; i>0; i--){
    if(uri[i] == '.'){
      nameEndIndex = i;
    }
    if(uri[i] == '/'){
      break;
    }
     nameStartIndex = i;
  }

  strncpy(objectName, uri + nameStartIndex, nameEndIndex - nameStartIndex);


  addStringToTable(objectName, &(treeViewElem->texts));
  treeViewElem->data = createdObject;
  objectTreeView->treeview_properties.selectedElement = treeViewElem;
  selectedTreeElem = treeViewElem;
  selectedObject = createdObject;

  //Udate the tree view to add this new item
  updateComponent(objectTreeView, 0);
}

void rotateObject(Object * object, vec3 axis, float angle){
  //Calculate current rotation matrix
  mat4 rotationMatrix;
  glm_euler_xyz((vec3){deg2rad(object->rot.x),
                  deg2rad(object->rot.y),
                  deg2rad(object->rot.z)},
                  rotationMatrix);

  //Make the rotation along the specified axis;
  //Calculate the delta rotation matrix newRot
  mat4 deltaRotation;
  glm_rotate_make(deltaRotation, deg2rad(angle), axis);


  //Calculate the new rotation matrix newRot*newRot
  mat4 finalRotation;
  glm_mat4_mul(rotationMatrix, deltaRotation, finalRotation);

  vec3 finalAngles;
  glm_euler_angles(finalRotation, finalAngles);
  object->rot.x = rad2deg(finalAngles[0]);
  object->rot.y = rad2deg(finalAngles[1]);
  object->rot.z = rad2deg(finalAngles[2]);
}

/*Creates and focuses the impost stl window*/
void showImportSTLWindow(){
  Component * floatingWindow = importSTLWindow;
  if (floatingWindow == NULL){
    floatingWindow = createFloatingWindow();
    Component * actualFloatingWindow = floatingWindow->children[0];
    //Create the actual floating window content
    //Search URL
    Component * urlBox = newContainerCmp(actualFloatingWindow);
    urlBox->height = 3;
    urlBox->border = 1;
    urlBox->autoWidth = 2;
    urlBox->topToTopOf = actualFloatingWindow;
    urlBox->startToStartOf = actualFloatingWindow;
    urlBox->endToEndOf = actualFloatingWindow;
    urlBox->childCount = 2;
    urlBox->children = malloc(sizeof(Component*)*urlBox->childCount);

    Component * urlComponent = newSettingsComponent(urlBox);
    SettingsElement * urlInput = newSettingsLineText("", -1, NULL, NULL);
    urlInput->line_text_data.width = -1;
    urlComponent->settings_properties.child = urlInput;
    //urlComponent->settings_properties.focusElement = urlInput;
    urlComponent->topToTopOf = urlBox;
    urlComponent->startToStartOf = urlBox;
    urlComponent->endToEndOf = urlBox;
    urlComponent->bottomToBottomOf = urlBox;
    urlComponent->autoWidth = 2;
    urlComponent->autoHeight = 0;
    urlComponent->height = 1;
    urlComponent->margin = 1;
    urlComponent->onKeyPress = handleSettingInput;

    Component * urlTitle = newTextComponent(" URL ", urlBox);
    urlTitle->topToTopOf = urlBox;
    urlTitle->startToStartOf = urlBox;
    urlTitle->marginStart = 3;
    //urlTitle->marginTop = 1;
    //


    urlBox->children[0] = urlTitle;
    urlBox->children[1] = urlComponent;

    Component * treeViewBox = newContainerCmp(actualFloatingWindow);
    treeViewBox->topToBottomOf = urlBox;
    treeViewBox->startToStartOf = actualFloatingWindow;
    //treeViewBox->bottomToBottomOf= actualFloatingWindow;
    treeViewBox->endToEndOf = actualFloatingWindow;
    treeViewBox->autoHeight = 2;
    treeViewBox->autoWidth = 2;
    treeViewBox->widthBias = 0.5;
    treeViewBox->xBias = 0;
    treeViewBox->border = 1;
    treeViewBox->padding = 1;
    treeViewBox->borderColor = BORDER_SELECTED;

    Component * treeView = newTreeViewComponent(treeViewBox);
    treeView->topToTopOf = treeViewBox;
    treeView->bottomToBottomOf = treeViewBox;
    treeView->startToStartOf = treeViewBox;
    treeView->endToEndOf = treeViewBox;
    treeView->autoHeight = 2;
    treeView->autoWidth = 2;
    treeView->border = 1;

    treeViewBox->childCount = 1;
    treeViewBox->children = malloc(sizeof(Component *) * treeViewBox->childCount);
    treeViewBox->children[0] = treeView;

    Component * viewport = newContainerCmp(actualFloatingWindow);
    viewport->endToEndOf = actualFloatingWindow;
    viewport->topToBottomOf = urlBox;
    //viewport->bottomToBottomOf = actualFloatingWindow;
    viewport->endToEndOf = actualFloatingWindow;
    viewport->startToEndOf = treeViewBox;
    viewport->autoHeight = 2;
    viewport->autoWidth = 2;
    viewport->padding = 1;

    Component * viewportPreview = newViewport(viewport);
    viewportPreview->topToTopOf = viewport;
    viewportPreview->bottomToBottomOf = viewport;
    viewportPreview->startToStartOf = viewport;
    viewportPreview->endToEndOf = viewport;
    viewportPreview->autoHeight = 2;
    viewportPreview->autoWidth = 2;
    viewport->childCount = 1;
    viewport->children = malloc(sizeof(Component *) * viewport->childCount);
    viewport->children[0] = viewportPreview;
    /***************Movement Axis*********************/
    Object * object = importStl("../assets/AxisArrow.stl", (Vector3d){1, 1, 1},
             (Vector3d){0, 0, 0}, viewportPreview->viewport_properties.vp_settings);
    object->material->lighting = 0;
    object->material->color = (Vector3d){0, 0, 1};
    object->visible = 0;
    object->overlay = 1;


    // Comand hints
    Component * commandHintBox = newContainerCmp(actualFloatingWindow);
    commandHintBox->bottomToBottomOf = actualFloatingWindow;
    commandHintBox->startToStartOf = actualFloatingWindow;
    commandHintBox->endToEndOf = actualFloatingWindow;
    commandHintBox->height = 1;
    commandHintBox->autoHeight = 0;
    commandHintBox->autoWidth = 2;
    commandHintBox->border = 0;
    treeViewBox->bottomToTopOf = commandHintBox;
    viewport->bottomToTopOf = commandHintBox;

    Component * commandHint = newTextComponent("hjkl) Navigate tree  l) Preview model  ESC) Cancel", commandHintBox);
    commandHint->bottomToBottomOf = commandHintBox;
    commandHint->startToStartOf = commandHintBox;
    commandHint->endToEndOf = commandHintBox;
    commandHint->topToTopOf = commandHintBox;
    commandHint->autoHeight = 2;
    commandHint->autoWidth = 2;
    commandHint->border = 0;

    commandHintBox->childCount = 1;
    commandHintBox->children = malloc(sizeof(Component * ) * commandHintBox->childCount);
    commandHintBox->children[0] = commandHint;

    actualFloatingWindow->childCount = 4;
    actualFloatingWindow->children = malloc(sizeof(Component * ) * actualFloatingWindow->childCount);
    actualFloatingWindow->children[0] = urlBox;
    actualFloatingWindow->children[1] = treeViewBox;
    actualFloatingWindow->children[2] = viewport;
    actualFloatingWindow->children[3] = commandHintBox;

    //Fill tree view
    char cwd[1024];

    if (getcwd(cwd, sizeof(cwd)) != NULL) {
      printf("Current working directory: %s\n", cwd);
      scanAndFillDirectoryTreeView(cwd, treeView);
    } else {
      perror("getcwd() error");
      scanAndFillDirectoryTreeView("~", treeView);
    }
    updateUrlInputFromTreeview(treeView, urlInput);

    Camera myCam;
    // myCam.pos = (Vector3d){15, 0, 8};
    // myCam.pos = (Vector3d){70, 0, 50};
    myCam.pos = (Vector3d){50, 50, 50};
    myCam.dir = (Vector3d){0, 0, 0};
    myCam.fov = 45;
    myCam.dir = normalizeVector(vect_sum((Vector3d){0, 0, 0}, myCam.pos, -1));
    myCam.side = normalizeVector(vectProd(myCam.dir, (Vector3d){0, 0, 1}));
    myCam.up = normalizeVector(vectProd(myCam.dir, myCam.side));
    viewportPreview->viewport_properties.vp_settings->render_settings->active_camera =
        myCam;

    floatingWindow->onKeyPress = handleImportSTLInput;
    importSTLWindow = floatingWindow;
    updateComponent(floatingWindow, 1);
  }
  floatingWindow->extraData = malloc(sizeof(ImportStlWindowData));
  ((ImportStlWindowData *) floatingWindow->extraData)->lastUri = NULL;
  ((ImportStlWindowData *) floatingWindow->extraData)->currentState = 0;

  focusBuffer(floatingWindow);
}

/**
 * @brief Scans a directory and fills a tree view based on that data
 *
 * @param path Path to the directory to scan
 * @param treeView TreeView component to fill
 */
void scanAndFillDirectoryTreeView(char * path, Component * treeView){
  //Populate the treeView
  size_t files_count = 0;
  FileEntry * files = scan_directory(path, "", true, &files_count);
  debug("Files found: %d", files_count);
  TreeViewElement * parentElement = treeView->treeview_properties.child;

  // Clear tree view
  if (treeView->treeview_properties.child != NULL){
    clearTreeViewElements(treeView);
    parentElement = NULL;
  }
  int showingFolders = 1;
  while (1){
    for (int i = 0; i < files_count; i++){
      if (files[i].is_folder && !showingFolders) continue;
      if (!files[i].is_folder && showingFolders) continue;
      debug("Inserting folder/file %s", files[i].path);
      TreeViewElement * element = newTreeViewElement(parentElement, false);
      if (treeView->treeview_properties.child == NULL){
        treeView->treeview_properties.child = element;
        treeView->treeview_properties.selectedElement = element;
      }

      element->data = strdup("Hello");
      insertString(files[i].path, (char**)(&element->data));
      char auxName[1024];
      if (files[i].is_folder){
        sprintf(auxName, "󰉋 %s", files[i].local_path);
      }else{
        sprintf(auxName, "%s", files[i].local_path);
      }
      addStringToTable(auxName, &element->texts);
      parentElement = element;
      //element->texts

    }
    if (showingFolders == 1) showingFolders = 0;
    else break;
  }
  updateComponent(treeView->parent, 0);
  free_scan_results(files,files_count);
}

Component * createFloatingWindow(){
  Component * floatWindow = newContainerCmp(NULL);
  floatWindow->height = parentComponent.real_height;
  floatWindow->width = parentComponent.real_width;
  floatWindow->real_width = parentComponent.real_width;
  floatWindow->real_height = parentComponent.real_height;
  floatWindow->x = 0;
  floatWindow->y = 0;
  floatWindow->isUpdated = 3;
  floatWindow->component_type = container_t;
  floatWindow->backgroundColor = BG_DISABLE_COLOR;
  floatWindow->border = 0;
  floatWindow->padding = 0;
  floatWindow->parent = floatWindow;
  floatWindow->container_properties.transparent = 1;
  
  floatWindow->childCount = 1;
  floatWindow->children = malloc(sizeof(Component *) * 1);

  Component * actualFloatWindow = newContainerCmp(floatWindow);
  actualFloatWindow->autoHeight = 2;
  actualFloatWindow->autoWidth = 2;
  actualFloatWindow->heightBias = 0.9f;
  actualFloatWindow->widthBias = 0.9f;
  actualFloatWindow->border = 1;
  actualFloatWindow->padding = 1;
  actualFloatWindow->topToTopOf = floatWindow;
  actualFloatWindow->bottomToBottomOf = floatWindow;
  actualFloatWindow->startToStartOf = floatWindow;
  actualFloatWindow->endToEndOf = floatWindow;
  actualFloatWindow->parent = floatWindow;
  actualFloatWindow->backgroundColor = BG_2_COLOR;
  floatWindow->children[0] = actualFloatWindow;

  return floatWindow;
}



/*Here starts the Library related functions*/
int main() {
  setlocale(LC_ALL, "");
  setbuf(stdout, NULL);
  DEBUG = 1;
  initUI();
  // getchar();
  // ViewportSettings viewport;
  // vp_create_viewport(&viewport);
  // vp_init_viewport(&viewport);
  // viewport.x = 5;
  // viewport.y = 5;

  // Define the camera
  //loadNewObject("../assets/eevee2.stl", 0);
  //(Vector3d){-130, 214, 0});
           //(Vector3d){0, 0, 0});
  //object->material->lighting = 0;


  printf("\033[2J");
  while (1) {
    if (resize_pending){
      resize_pending = 0;
      handle_resize(0);
    }
    if (handleInput())
      break;
    // viewport.render_settings->active_camera = myCam;

    drawUI();
    sleep_us(5*1000);
    // getchar();
    // int aux = 0/0;
    // vp_render_viewport(&viewport);
  }
}

void initUI() {
  // Prepares the terminal
  prepareTerminal();

  parentComponent = *newContainerCmp(NULL);
  parentComponent.parent = &parentComponent;
  // Calculates component table
  parentComponent.x = 0;
  parentComponent.y = 0;

  int rows, cols;
  get_terminal_size(&rows, &cols);
  parentComponent.height = rows;
  parentComponent.width = cols;
  parentComponent.real_width = cols;
  parentComponent.isUpdated = 3;
  parentComponent.childCount = 6;
  parentComponent.component_type = container_t;
  parentComponent.backgroundColor = BG_COLOR;
  parentComponent.border = 0;
  parentComponent.padding = 0;

  /*Commands bar container*/
  Component *child = newContainerCmp(&parentComponent);
  child->bottomToBottomOf = &parentComponent;
  child->marginTop = 0;
  child->startToStartOf = &parentComponent;
  child->endToEndOf = &parentComponent;
  child->autoHeight = 0;
  child->height = 2;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->width = 10;
  child->backgroundColor = BG_COLOR;
  child->border = 0;

  parentComponent.children = malloc(6 * sizeof(Component *));
  parentComponent.children[0] = child;



  Component * text = newTextComponent("Actions", child);
  actionHintsComponent = text;
  actionHintsComponent->parent = child;
  text->topToTopOf = child;
  text->startToStartOf = child;
  text->endToEndOf = child;
  text->bottomToBottomOf = child;
  text->autoWidth = 2;
  text->autoHeight = 2;
  //text->height = 5;
  text->margin = 0;
  text->border = 0;
  //text->text_properties.bgColor = BG_4_COLOR;
  child->childCount = 1;
  child->children = malloc(sizeof(Component*));
  child->children[0] = text;


  /*Status bar container*/
  child = newContainerCmp(&parentComponent);
  child->bottomToTopOf = parentComponent.children[0];
  child->startToStartOf = &parentComponent;
  child->endToEndOf = &parentComponent;
  child->height = 1;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->backgroundColor = BG_2_COLOR;
  child->border = 0;

  parentComponent.children[1] = child;

  Component * text3 = newTextComponent("", child);
  commandHintComponent = text3;
  text3->parent = child;
  text3->topToTopOf = child;
  text3->bottomToBottomOf = child;
  text3->endToEndOf = child;
  text3->autoWidth = 2;
  text3->autoHeight = 2;
  text3->startToStartOf = child;
  text3->text_properties.bgColor = BG_2_COLOR;
  child->childCount = 1;
  child->children = malloc(sizeof(Component*));
  child->children[0] = text3;


  /*Top Menu container*/
  child = newContainerCmp(&parentComponent);
  child->topToTopOf = &parentComponent;
  child->startToStartOf = &parentComponent;
  child->endToEndOf = &parentComponent;
  child->height = 3;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->backgroundColor = BG_COLOR;
  child->border = 1;
  child->padding = 1;

  parentComponent.children[2] = child;

  Component * topBarMenu = newDropDownMenu(child);
  topMenu = topBarMenu;
  topBarMenu->topToTopOf = child;
  topBarMenu->bottomToTopOf = child;
  topBarMenu->startToStartOf = child;
  topBarMenu->endToEndOf = child;

  topBarMenu->autoWidth = 2;
  topBarMenu->autoHeight = 2;
  insertString("hl) Navigate   \u21B5) Open Menu", &topBarMenu->actionHint);
  topBarMenu->onKeyPress = handleDropDownInput;
  child->childCount = 1;
  child->children = malloc(sizeof(Component)*child->childCount);
  child->children[0] = topBarMenu;


  DropDownEntry * fileTab = newDropDownEntry(topBarMenu, NULL, " File ");
  newDropDownEntry(topBarMenu, fileTab, "Save");
  newDropDownEntry(topBarMenu, fileTab, "Safe as");
  newDropDownEntry(topBarMenu, fileTab, "Open");
  DropDownEntry * objTab = newDropDownEntry(topBarMenu, NULL, " Objects ");
  DropDownEntry * newObjTab = newDropDownEntry(topBarMenu, objTab, "New");
  //newDropDownEntry(topBarMenu, newObjTab, "Cube");
  //newDropDownEntry(topBarMenu, newObjTab, "Plane");
  //newDropDownEntry(topBarMenu, newObjTab, "Sphere");
  //newDropDownEntry(topBarMenu, newObjTab, "Light");
  DropDownEntry * importSTLEntry = newDropDownEntry(topBarMenu, objTab, "Import STL");
  importSTLEntry->action = importSTLAction;
  
  DropDownEntry * tab3 = newDropDownEntry(topBarMenu, NULL, " tab 3 ");
  newDropDownEntry(topBarMenu, tab3, "Test c");

  /*Object container*/
  child = newContainerCmp(&parentComponent);
  child->topToBottomOf = parentComponent.children[2];
  child->bottomToTopOf = parentComponent.children[1];
  child->startToStartOf = &parentComponent;
  child->endToEndOf = &parentComponent;
  // child->height = 3;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->autoHeight = 2;
  child->widthBias = 0.3;
  child->xBias = 1;
  child->backgroundColor = BG_COLOR;
  child->border = 1;

  parentComponent.children[3] = child;

  /*Main buttons container*/
  child = newContainerCmp(&parentComponent);
  child->topToBottomOf = parentComponent.children[2];
  child->startToStartOf = &parentComponent;
  child->endToStartOf = parentComponent.children[3];
  child->height = 5;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->autoHeight = 0;
  child->backgroundColor = BG_2_COLOR;
  child->border = 0;
  parentComponent.children[4] = child;

  //Component * modeParent = newContainerCmp(child);

  Component * text2 = newTextComponent("Modes", child);
  modeHintsComponent = text2;
  text2->parent = child;
  text2->topToTopOf = child;
  text2->bottomToBottomOf = child;
  text2->endToEndOf = child;
  text2->startToStartOf = child;
  text2->text_properties.bgColor = BG_2_COLOR;
  text2->autoWidth = 2;
  text2->autoHeight = 2;
  child->childCount = 1;
  child->children = malloc(sizeof(Component*));
  child->children[0] = text2;



  /*Viewport container*/
  child = newContainerCmp(&parentComponent);
  child->topToBottomOf = parentComponent.children[4];
  child->startToStartOf = &parentComponent;
  child->endToStartOf = parentComponent.children[3];
  child->bottomToTopOf = parentComponent.children[1];
  // child->height = 5;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->autoHeight = 2;
  child->padding = 1;
  child->backgroundColor = BG_COLOR;
  child->border = 1;
  child->childCount = 1;
  child->children = malloc(sizeof(Component *));
  parentComponent.children[5] = child;

  /*viewport*/
  child = newViewport(parentComponent.children[5]);
  child->topToTopOf = parentComponent.children[5];
  child->startToStartOf = parentComponent.children[5];
  child->endToEndOf = parentComponent.children[5];
  child->bottomToBottomOf = parentComponent.children[5];
  // child->height = 5;
  // child->real_width = 3;
  child->autoWidth = 2;
  child->autoHeight = 2;
  child->backgroundColor = BG_COLOR;
  child->isUpdated = 1;
  child->onKeyPress = handleViewportInput;

  Camera myCam;
  // myCam.pos = (Vector3d){15, 0, 8};
  // myCam.pos = (Vector3d){70, 0, 50};
  myCam.pos = (Vector3d){50, 50, 50};
  myCam.dir = (Vector3d){0, 0, 1};
  myCam.fov = 45;
  myCam.dir = normalizeVector(vect_sum((Vector3d){0, 0, 1}, myCam.pos, -1));
  myCam.side = normalizeVector(vectProd(myCam.dir, (Vector3d){0, 0, 1}));
  myCam.up = normalizeVector(vectProd(myCam.dir, myCam.side));
  child->viewport_properties.vp_settings->render_settings->active_camera =
      myCam;
  child->viewport_properties.movementScaler = 1.0f;
  child->viewport_properties.rotationPoint = (Vector3d){0, 0, 0};


  parentComponent.children[5]->children[0] = child;
  viewport = child;
  //viewport->actionHint = "wasd) Move camera    WASD) Rotate Camera    +-) Change multiplier    io) Zoom In/Out";
  insertString("wasd) Move camera    WASD) Rotate Camera    +-) Change multiplier    io) Zoom In/Out", &(viewport->actionHint));
  //insertString("", &(viewport->actionHint));

  /*Object Manager*/
  Component *objectContainer = parentComponent.children[3];
  objectContainer->padding = 1;
  objectContainer->children = malloc(sizeof(Component *));
  objectContainer->childCount = 1;

  objectContainer->children[0] = newTabView(objectContainer->children[0]);
  objectContainer->children[0]->topToTopOf = objectContainer;
  objectContainer->children[0]->bottomToBottomOf = objectContainer;
  objectContainer->children[0]->startToStartOf = objectContainer;
  objectContainer->children[0]->endToEndOf = objectContainer;
  objectContainer->children[0]->autoHeight = 2;
  objectContainer->children[0]->autoWidth = 2;
  objectContainer->children[0]->tabview_properties.selectedTab = 0;
  objectContainer->children[0]->onKeyPress = handleObjectManajerKeyPress;

  Component *tabView = objectContainer->children[0];
  tabView->tabview_properties.tabTitles = newStringTable(" Objects ");
  addStringToTable(" Materials ", &tabView->tabview_properties.tabTitles);
  tabView->tabview_properties.tabCount = 2;

  /*Object tree*/
  tabView->children = malloc(sizeof(Component *) * 2);
  tabView->childCount = 2;

  tabView->children[0] = newContainerCmp(tabView);

  tabView->children[0]->topToTopOf = tabView;
  tabView->children[0]->bottomToBottomOf = tabView;
  tabView->children[0]->startToStartOf = tabView;
  tabView->children[0]->endToEndOf = tabView;
  tabView->children[0]->autoWidth = 2;
  tabView->children[0]->autoHeight = 2;
  tabView->children[0]->border = 0;

  tabView->children[0]->children = malloc(sizeof(Component *)*2);
  tabView->children[0]->childCount = 2;
  tabView->children[0]->children[0] = newTreeViewComponent(tabView->children[0]);
  Component *treeView = tabView->children[0]->children[0];
  treeView->topToTopOf = tabView->children[0];
  treeView->bottomToBottomOf = tabView->children[0];
  treeView->startToStartOf = tabView->children[0];
  treeView->endToEndOf = tabView->children[0];
  treeView->autoWidth = 2;
  treeView->autoHeight = 2;
  treeView->parent = tabView->children[0];
  treeView->onKeyPress = handleTreeViewInput;
  treeView->treeview_properties.highlightMode = 1;
  //treeView->actionHint = "";
  insertString("", &(treeView->actionHint));
  //treeView->modeHint = "t) Translate  r) Rotate  q) Scale";
  insertString("t) Translate  r) Rotate  q) Scale", &(treeView->modeHint));
  objectTreeView = treeView;
  objectManagerData = malloc(sizeof(ObjectManagerData));
  objectManagerData->movementMode = 1;
  objectManagerData->scaler = 1.0f;
  objectManagerData->global = 0;
  objectManagerData->lastSelectedElement = NULL;


  /*Object properties component*/
  Component * objectPropertiesCmp = newSettingsComponent(tabView->children[0]);
  tabView->children[0]->children[1] = objectPropertiesCmp;
  objectPropertiesCmp->topToTopOf = tabView->children[0];
  objectPropertiesCmp->bottomToBottomOf = tabView->children[0];
  objectPropertiesCmp->startToStartOf = tabView->children[0];
  objectPropertiesCmp->endToEndOf = tabView->children[0];
  objectPropertiesComponent = objectPropertiesCmp;

  objectPropertiesCmp->autoHeight = 2;
  objectPropertiesCmp->autoWidth = 2;
  objectPropertiesCmp->isVisible = 0;
  objectPropertiesCmp->border = 0;
  objectPropertiesCmp->onKeyPress = handleObjectPropertiesKeyPress;

  objectPropertiesCmp->settings_properties.child = newSettingsLineText("Object Name", 10, NULL, NULL);
  objectPropertiesCmp->settings_properties.fieldUpdated = handleObjectPropertiesUpdate;
  SettingsElement * settingElement = newSettingsTitleElement("Position", objectPropertiesCmp->settings_properties.child, NULL);
  settingElement = newSettingsNumberInput("x", 1, settingElement, NULL);
  settingElement = newSettingsNumberInput("y", 1, settingElement, NULL);
  settingElement = newSettingsNumberInput("z", 1, settingElement, NULL);
  settingElement = newSettingsTitleElement("Scale", settingElement, NULL);
  settingElement = newSettingsNumberInput("x", 1, settingElement, NULL);
  settingElement = newSettingsNumberInput("y", 1, settingElement, NULL);
  settingElement = newSettingsNumberInput("z", 1, settingElement, NULL);
  settingElement = newSettingsTitleElement("Rotation", settingElement, NULL);
  settingElement = newSettingsNumberInput("x", 1, settingElement, NULL);
  settingElement = newSettingsNumberInput("y", 1, settingElement, NULL);
  settingElement = newSettingsNumberInput("z", 1, settingElement, NULL);
  settingElement = newSettingsTitleElement("", settingElement, NULL);
  settingElement = newSettingsCheck("Visible", 0, settingElement, NULL);

  /*
  TreeViewElement *treeViewElem = newTreeViewElement(NULL, 0);
  treeView->treeview_properties.child = treeViewElem;
  addStringToTable("Elemento 1", &(treeViewElem->texts));
  treeView->treeview_properties.selectedElement = treeViewElem;

  treeViewElem = newTreeViewElement(treeViewElem, 0);
  addStringToTable("Elemento 2", &(treeViewElem->texts));

  TreeViewElement *childTreeView = newTreeViewElement(treeViewElem, 1);
  addStringToTable("Este es un child element y su contenido es muy largo y "
                   "sobre sale del espacio",
                   &(childTreeView->texts));
  TreeViewElement *childTreeView2 = newTreeViewElement(childTreeView, 1);
  addStringToTable("Este es nieto", &(childTreeView2->texts));
  childTreeView = newTreeViewElement(childTreeView, 0);
  addStringToTable("Este es otro hijo", &(childTreeView->texts));
  childTreeView = newTreeViewElement(childTreeView, 0);
  addStringToTable("y otro hijo", &(childTreeView->texts));

  treeViewElem = newTreeViewElement(treeViewElem, 0);
  addStringToTable("Elemento 3", &(treeViewElem->texts));

  for (int i = 0; i < 30; i++) {
    treeViewElem = newTreeViewElement(treeViewElem, 0);
    addStringToTable("Test Parent element", &(treeViewElem->texts));
    treeViewElem->collapsed = 1;
    childTreeView = newTreeViewElement(treeViewElem, 1);
    addStringToTable("Test element", &(childTreeView->texts));
    childTreeView2 = newTreeViewElement(childTreeView, 1);
    addStringToTable("Este es nieto", &(childTreeView2->texts));
    childTreeView = newTreeViewElement(childTreeView, 0);
    addStringToTable("Este es otro hijo", &(childTreeView->texts));
    childTreeView = newTreeViewElement(childTreeView, 0);
    addStringToTable("y otro hijo", &(childTreeView->texts));
  }
  */

  /*Material tab*/
  tabView->children[1] = newContainerCmp(tabView);
  tabView->children[1]->topToTopOf = tabView;
  tabView->children[1]->bottomToBottomOf = tabView;
  tabView->children[1]->endToEndOf = tabView;
  tabView->children[1]->startToStartOf = tabView;
  tabView->children[1]->autoHeight = 2;
  tabView->children[1]->autoWidth = 2;
  tabView->children[1]->border = 1;
  tabView->children[1]->backgroundColor = BG_COLOR;
  //tabView->children[1]->actionHint = "";
  insertString("", &(tabView->children[1]->actionHint));
  //tabView->children[1]->modeHint = "";
  insertString("", &(tabView->modeHint));

  /*Material tab content*/
  Component *matCont = tabView->children[1];
  matCont->childCount = 1;
  matCont->children = malloc(sizeof(Container *));
  Component * text1 = newTextComponent("Materials tab is under development", matCont);
  text1->topToTopOf = matCont;
  text1->bottomToBottomOf = matCont;
  text1->startToStartOf = matCont;
  text1->endToEndOf = matCont;
  text1->autoHeight = 1;
  text1->autoWidth = 1;
  text1->margin = 5;
  text1->text_properties.oneLine = 0;
  // text1->width = 25; 
  matCont->children[0] = text1;

  objectManagerComponent = objectContainer;
  focusComponent = objectManagerComponent;
  focusComponent->borderColor = BORDER_SELECTED;

  // updateComponent(&parentComponent, 1);
  addComponentToTable(&parentComponent, &cmpsToUpdate);

  createAxis(NULL);

  bufferStackLength = 1;
  bufferStack = malloc(sizeof(Component *) * bufferStackLength);

  


  lowerBufferToUpdate = 0;
  bufferStack[0] = &parentComponent;
  //bufferStack[1] = floatWindow;

}

void createAxis(Viewport * viewport){
  ViewportSettings * vp_settings = NULL;
  if (viewport!=NULL){
    vp_settings = viewport->vp_settings;
  }
  Object * object;
  /***************Movement Axis*********************/
  object = importStl("../assets/AxisArrow.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->material->color = (Vector3d){0, 0, 1};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[0] = object;

  object = importStl("../assets/AxisArrow.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.x = 90;
  object->material->color = (Vector3d){0, 1, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[1] = object;

  object = importStl("../assets/AxisArrow.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.y = 90;
  object->material->color = (Vector3d){1, 0, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[2] = object;


  /***************Rotation axis*********************/
  object = importStl("../assets/Rotation.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->material->color = (Vector3d){0, 0, 1};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[3] = object;

  object = importStl("../assets/Rotation.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.x = 90;
  object->material->color = (Vector3d){0, 1, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[4] = object;

  object = importStl("../assets/Rotation.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.y = 90;
  object->material->color = (Vector3d){1, 0, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[5] = object;

  object = importStl("../assets/Rotation_limit.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->material->color = (Vector3d){0, 0, 1};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[9] = object;

  object = importStl("../assets/Rotation_limit.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.x = 90;
  object->material->color = (Vector3d){0, 1, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[10] = object;

  object = importStl("../assets/Rotation_limit.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.y = 90;
  object->material->color = (Vector3d){1, 0, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[11] = object;

  /***************Scale axis*********************/
  object = importStl("../assets/Scale.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->material->color = (Vector3d){0, 0, 1};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[6] = object;

  object = importStl("../assets/Scale.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.x = 90;
  object->material->color = (Vector3d){0, 1, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[7] = object;

  object = importStl("../assets/Scale.stl", (Vector3d){1, 1, 1},
           (Vector3d){0, 0, 0}, vp_settings);
  object->material->lighting = 0;
  object->rot.y = 90;
  object->material->color = (Vector3d){1, 0, 0};
  object->visible = 0;
  object->overlay = 1;
  axisObjects[8] = object;
}

void updateAxis(){
  for( int i = 0; i<12; i++){
    axisObjects[i]->visible = 0;
  }

  if (selectedObject == NULL){
    return;
  }

  //Show the correct axis depending on the selected mode
  int axis_index = (objectManagerData->movementMode-1)*3;
  axisObjects[axis_index]->visible = 1;
  axisObjects[axis_index+1]->visible = 1;
  axisObjects[axis_index+2]->visible = 1;

  //Calculate scale based on distance to the object
  Camera activeCamera = viewport->viewport_properties.vp_settings->render_settings->active_camera;
  float axisScale = moduloVector(vect_sum(selectedObject->pos, activeCamera.pos, -1.0f)) * tan(deg2rad(activeCamera.fov)) * 0.01 * 0.5 * 0.25;
  if (objectManagerData->movementMode == 2) axisScale *= 0.75;
  //activeCamera.pos = selectedObject->pos;

  axisObjects[axis_index]->pos = selectedObject->pos;
  axisObjects[axis_index]->scale.x = axisScale;
  axisObjects[axis_index]->scale.y = axisScale;
  axisObjects[axis_index]->scale.z = axisScale;

  axisObjects[axis_index+1]->pos = selectedObject->pos;
  axisObjects[axis_index+1]->scale.x = axisScale;
  axisObjects[axis_index+1]->scale.y = axisScale;
  axisObjects[axis_index+1]->scale.z = axisScale;

  axisObjects[axis_index+2]->pos = selectedObject->pos;
  axisObjects[axis_index+2]->scale.x = axisScale;
  axisObjects[axis_index+2]->scale.y = axisScale;
  axisObjects[axis_index+2]->scale.z = axisScale;


  if (objectManagerData->global == 0){
    axisObjects[axis_index]->rot = selectedObject->rot;
    axisObjects[axis_index+1]->rot = selectedObject->rot;
    rotateObject(axisObjects[axis_index+1], (vec3){1, 0, 0}, -90);
    axisObjects[axis_index+2]->rot = selectedObject->rot;
    rotateObject(axisObjects[axis_index+2], (vec3){0, 1, 0}, 90);
  }else{
    axisObjects[axis_index]->rot = (Vector3d){0, 0, 0};
    axisObjects[axis_index+1]->rot = (Vector3d){-90, 0, 0};
    axisObjects[axis_index+2]->rot = (Vector3d){0, 90, 0};

  }

  if (objectManagerData->movementMode == 2){
    Vector3d objectCameraVector = vect_sum(selectedObject->pos, activeCamera.pos, -1.0f);
    objectCameraVector = normalizeVector(objectCameraVector);
    Vector3d objectAxis;
    for (int i = 0; i<3; i++){
      mat4 rotationMatrix;
      glm_euler_xyz((vec3){deg2rad(axisObjects[axis_index+i]->rot.x),
                      deg2rad(axisObjects[axis_index+i]->rot.y),
                      deg2rad(axisObjects[axis_index+i]->rot.z)},
                      rotationMatrix);
      objectAxis.x = rotationMatrix[2][0];
      objectAxis.y = rotationMatrix[2][1];
      objectAxis.z = rotationMatrix[2][2];

      objectAxis = normalizeVector(objectAxis);

      float angle = rad2deg(anguloEntreVectores(objectAxis, objectCameraVector));
      debug("Angulo entre eje y camara: %f", angle);
      if (angle < 20.0f || angle > 160.0f){
        Object * newRotObject = axisObjects[9+i];
        Object * oldRotObject = axisObjects[axis_index+i];
        newRotObject->pos = oldRotObject->pos;
        newRotObject->rot = oldRotObject->rot;
        newRotObject->scale = oldRotObject->scale;
        newRotObject->visible = 1;
        oldRotObject->visible = 0;
      }
    }
  }
}

void handle_resize_cb(int sig) {
    (void)sig;
    resize_pending = 1; // Async-signal-safe
}

void setup_resize_handler(void) {
    struct sigaction sa;
    sa.sa_handler = handle_resize_cb;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART; // Restarts interrupted syscalls like read()
    sigaction(SIGWINCH, &sa, NULL);
}

void prepareTerminal() {
  // Swaps buffer
  //printf("\033[?1049h");
  fflush(stdout);
  //printf("\033[?25l");
  fflush(stdout);

  // Enable raw input mode
  enable_raw_mode();

  // Set not blocking input
  set_nonblocking_mode();

  // Resize window handler
  //signal(SIGWINCH, handle_resize_cb);
  setup_resize_handler();
}


void handle_resize(int a) {
  debug("Resizing window");
  printf("\033[2J");
  int rows, cols;
  get_terminal_size(&rows, &cols);
  // marco elementos como por updatear
  for (int i = 0; i<bufferStackLength; i++){
    updateComponent(bufferStack[i], 1);
    bufferStack[i]->height = rows;
    bufferStack[i]->width = cols;
    bufferStack[i]->real_width = cols;
  }

}

void updateComponent(Component *component, int resize) {
  debug("Updating component %d", component);
  if (resize == 1) {
    markComponentResized(getRootComponent(component));
    redrawBuffers = 1;
    debug("Marked component %s as resized", component);
  }else{
    int auxBuffIdex = findBufferStackIndex(getRootComponent(component));
    debug("Update req on cmp at buffer %d. Lowest buffer to update: %d", auxBuffIdex, lowerBufferToUpdate);
    if ( auxBuffIdex != -1 &&
        (lowerBufferToUpdate == -1 || 
         auxBuffIdex < lowerBufferToUpdate)){
      debug("Marking component as updated on buffer %d", auxBuffIdex);
      lowerBufferToUpdate = auxBuffIdex;
    }

    if(component->component_type == text_t){
      debug("Marking text component as resized: %d, p - %d", component, component->parent);
      updateComponent(component->parent, 0);
      markComponentResized(component);
    }
  }
  markComponentUpdated(component);
  // Add component to updated list
  int cmpPresent = 0;
  for(int i = 0; i< cmpsToUpdate.length; i++){
    if(cmpsToUpdate.table[i] == component){
      cmpPresent++;
      break;
    }
  }
  if (cmpPresent == 0){
    addComponentToTable(component, &cmpsToUpdate);
  }
}

void markComponentUpdated(Component *component) {
  component->isUpdated = 1;
  if (component->component_type == viewport_t) {
    component->isUpdated = 1;
  }

  switch (component->component_type) {
  case tabview_t:
    if (component->tabview_properties.selectedTab < component->childCount &&
        component->children[component->tabview_properties.selectedTab] != NULL)
      markComponentUpdated(
          component->children[component->tabview_properties.selectedTab]);
    break;
  default:
    for (int i = 0; i < component->childCount; i++) {
      markComponentUpdated(component->children[i]);
    }
    break;
  }
}

void markComponentResized(Component *component) {
  component->real_height = -1;
  component->real_width = -1;

  for (int i = 0; i < component->childCount; i++) {
    markComponentResized(component->children[i]);
  }
}

void restoreTerminal() {
  // glfwDestroyWindow(window);
  glfwTerminate();
  // signal(SIGWINCH, handle_resize);
  disable_raw_mode();

  // Restores buffer
  printf("\033[?1049l");
  fflush(stdout);
  printf("\033[?25h");
  fflush(stdout);
}
void enable_raw_mode() {
  struct termios term;
  tcgetattr(STDIN_FILENO, &term);          // Get terminal settings
  term.c_lflag &= ~(ICANON | ECHO | ISIG);        // Disable canonical mode & echo
  term.c_cc[VMIN] = 0;
  term.c_cc[VTIME] = 0;
  tcsetattr(STDIN_FILENO, TCSANOW, &term); // Apply changes
}

void disable_raw_mode() {
  struct termios term;
  tcgetattr(STDIN_FILENO, &term);
  term.c_lflag |= (ICANON | ECHO); // Restore canonical mode & echo
  tcsetattr(STDIN_FILENO, TCSANOW, &term);
}

void set_nonblocking_mode() {
  int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
  fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
}

int handleInput() {
  char ch;
  int readRes = read(STDIN_FILENO, &ch, 1);
  
  //EAGAIN
  //debug("ReadRes: %d", readRes);

  if (readRes > 0) {
    debug("Char presser: %c", ch);
    int charUpdated = 1;
    switch (ch) {
      case 'Q': 
        // Process closing
        closeProgram();
        return 1;
        break;
      case '':
        ch = 27;
        // Check if more chars are input
        if (read(STDIN_FILENO, &ch, 1) == 0) break;

        //Check if input was an arrow
        if (ch == '['){
          if (read(STDIN_FILENO, &ch, 1) == 0) return 0;
          debug("Char presser: %d", ch);
          switch (ch){
            case 'A':
            case 'B':
            case 'C':
            case 'D':
              ch = 255 - (ch - 'A');
              break;
            case (char) 51:
              while (read(STDIN_FILENO, &ch, 1) > 0);
              ch = (char) 251;
              break;
          }
        }
        break;
      case '[':
        break;
      default:
        charUpdated = 0;
        break;
    }
    if (charUpdated) debug("Char presser: %c", ch);
    // Pass the event to the focused component
    if (focusComponent == NULL || focusComponent == &parentComponent) handleInputNoFocus(ch);
    else focusComponent->onKeyPress(focusComponent, ch);
  }
  return 0;
}

void closeProgram() { 
  //Clean UI
  for (int i = 0; i<bufferStackLength; i++){
    deleteBufferStackComponent(bufferStack[0]);
  }

  ObjectListNode * current = getAllObjects();
  ObjectListNode * next = NULL;
  while(current != NULL){
    next = current->next;
    if(current->object.tipo == Malla){
      free(current->object.p_malla);
    }
    if(current->object.material != NULL){
      free(current->object.material);
    }
    free(current);
    current = next;
  }

  //Free the viewports buffers

  restoreTerminal(); 
}

void get_terminal_size(int *rows, int *cols) {
  struct winsize w;
  ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
  *rows = w.ws_row;
  *cols = w.ws_col;
  debug("Terminal size: %d, %d", w.ws_col, w.ws_row);
}

/*******************************************************************/
/********************* Component drawing ***************************/
/*******************************************************************/

void drawComponent(Component *component, Component *parent, int forceDraw) {
  debug("Drawing component %d.", component);
  if (component->isVisible == 0){
    return;
  }
  switch (component->component_type) {
  case container_t:
    drawContainer(component, parent, forceDraw);
    break;
  case viewport_t:
    drawViewport(component, parent, forceDraw);
    break;
  case tabview_t:
    drawTabView(component, parent, forceDraw);
    break;
  case text_t:
    drawTextComponent(component, forceDraw);
    break;
  case treeview_t:
    drawTreeView(component, forceDraw);
    break;
  case settings_t:
    drawSettingsComponent(component, forceDraw);
    break;
  case dd_menu_t:
    drawDrowDownMenu(component, forceDraw);
  }
}

void drawContainer(Component *component, Component *parent, int forceDraw) {
  debug("***Drawing container %d.\n X: %d, Y: %d,\n height: %d,\n width: %d",
        component, component->x, component->y, component->real_height,
        component->real_width);
  int updated = 0;
  if (component->isUpdated != 0) {
    updated = 1;
    clearPrintBuffer(component);
    component->isUpdated = 0;
    // Draws the border
    if (component == parent) {
      component->global_x = component->x;
      component->global_y = component->y;
      if (component->container_properties.transparent == 0){
        drawBox(component->x, component->y, component->real_height,
                component->real_width, component->border,
                component->backgroundColor, component->borderColor, 
                component);
      }
    } else if (parent != NULL) {
      component->global_x = component->x + parent->global_x;
      component->global_y = component->y + parent->global_y;
      if (component->container_properties.transparent == 0){
        drawBox(component->global_x, component->global_y, component->real_height,
                component->real_width, component->border,
                component->backgroundColor, component->borderColor,
                component);
      }
    }
  }
  //debug("Container print buffer %s", component->printBuffer);
  if(forceDraw || updated) printBuffer(component);

  // Iterates over every child component
  for (int i = 0; i < component->childCount; i++) {
    drawComponent(component->children[i], component, forceDraw || updated);
  }
}

void drawBox(int x, int y, int height, int width, int drawBorder, Color bgColor,
             Color borderColor, Component * component) {
  int true_x = x + 1;
  int true_y = y + 1;
  int true_end_x = x + width;
  int true_end_y = y + height;

  int max_x = parentComponent.x + parentComponent.width;
  int max_y = parentComponent.y + parentComponent.height;

  if (true_x < 0)
    true_x = 0;
  if (true_end_x > max_x)
    true_end_x = max_x;
  if (true_y < 0)
    true_y = 0;
  if (true_end_y > max_y)
    true_end_y = max_y;

  // Position cursor to start
  appendToPrintBuffer(component, "\033[%d;%dH", true_y, true_x);
  appendToPrintBuffer(component, "\e[38;2;%d;%d;%d;48;2;%d;%d;%dm", borderColor.r, borderColor.g, borderColor.b, bgColor.r, bgColor.g, bgColor.b);
  //fflush(stdout);
  for (int y_iter = true_y; y_iter <= true_end_y; y_iter++) {
    for (int x_iter = true_x; x_iter <= true_end_x; x_iter++) {
      // if(y_iter == true_y) printf("%s", ".");
      if (drawBorder == 1) {
        if (x_iter == true_x && y_iter == true_y) {
          appendToPrintBuffer(component, "╭");
          //fflush(stdout);
        } else if (x_iter == true_x && y_iter == true_end_y) {
          appendToPrintBuffer(component, "╰");
          //fflush(stdout);
        } else if (x_iter == true_end_x && y_iter == true_y) {
          appendToPrintBuffer(component, "╮");
          //fflush(stdout);
        } else if (x_iter == true_end_x && y_iter == true_end_y) {
          appendToPrintBuffer(component, "╯");
          //fflush(stdout);
        } else if (y_iter == true_y || y_iter == true_end_y) {
          appendToPrintBuffer(component, "─");
          //fflush(stdout);
        } else if (x_iter == true_x || x_iter == true_end_x) {
          appendToPrintBuffer(component, "│");
          //fflush(stdout);
        } else {
          appendToPrintBuffer(component, " ");
          //fflush(stdout);
        }
      } else {
        appendToPrintBuffer(component, " ");
        //fflush(stdout);
      }
    }
    appendToPrintBuffer(component, "\033[%d;%dH", y_iter + 1, true_x);
    //fflush(stdout);
  }
}

/*Function that prints some text with color at a desired position*/
void printText(int x, int y, char *text, Color bg, Color fg, Component * component) {
  // printf("\033[%d;%dH", y, x);
  appendToPrintBuffer(component, "\033[%d;%dH\e[38;2;%d;%d;%d;48;2;%d;%d;%dm%s", y, x, fg.r, fg.g, fg.b,
         bg.r, bg.g, bg.b, text);
  //fflush(stdout);
}

void drawViewport(Component *component, Component *parent, int forceDraw) {

  debug("Calling draw viewport");
  int updated = 0;
  if (component->isUpdated > 0 || forceDraw) {
    updated = 1;
    //clearPrintBuffer(component);
    component->isUpdated--;
    // Get the terminal cell size
    debug("Calculating viewport size");
    struct winsize ws;
    ioctl(0, TIOCGWINSZ, &ws);
    debug("Window Size: %d cols %d rows %dx %dy", ws.ws_col, ws.ws_row,
          ws.ws_xpixel, ws.ws_ypixel);
    debug("Component Size: %d cols %d rows", component->real_width,
          component->real_height);
    component->viewport_properties.vp_settings->y =
        component->y + parent->global_y;
    component->viewport_properties.vp_settings->x =
        component->x + parent->global_x;
    component->viewport_properties.vp_settings->screen_width =
        component->real_width * ws.ws_xpixel / ws.ws_col;
    component->viewport_properties.vp_settings->screen_height =
        component->real_height * ws.ws_ypixel / ws.ws_row;
    component->viewport_properties.vp_settings->render_settings->screen_height =
        component->viewport_properties.vp_settings->screen_height;
    component->viewport_properties.vp_settings->render_settings->screen_width =
        component->viewport_properties.vp_settings->screen_width;

    if (component->viewport_properties.vp_settings->window != NULL) {
      resizeWindow(component->viewport_properties.vp_settings);
    }

    debug("Viewport Size: %d x; %d y",
          component->viewport_properties.vp_settings->screen_width,
          component->viewport_properties.vp_settings->screen_height);

    //printBuffer(component);
    if (component->viewport_properties.vp_settings->window == NULL) {
      debug("Initializing viewport");
      vp_init_viewport(component->viewport_properties.vp_settings);
    }

    debug("%dx, %dy", component->viewport_properties.vp_settings->x,
          component->viewport_properties.vp_settings->y);
    Camera myCam = component->viewport_properties.vp_settings->render_settings->active_camera;
    debug("Camera direction: %f, %f, %f", myCam.dir.x, myCam.dir.y, myCam.dir.z);

    //vp_render_viewport(component->viewport_properties.vp_settings);
    
    //Only render the image when it's displayed
    Component *rootCmp = getRootComponent(component);
    for (int i = 0; i< bufferStackLength; i++){
      if (rootCmp == bufferStack[i]){
        if (bufferStackLength == (i+1)){
          debug("Actually drawing viewport");
          vp_render_viewport(component->viewport_properties.vp_settings);
          debug("Actually drawed viewport");
        }
        else{
          debug("Cleaning up viewport");
          vp_delete_frame();
        }
        break;
      }
    }
  }
}

/*Function that handles the drawing of a tabview*/
void drawTabView(Component *component, Component *parent, int forceDraw) {
  // TODO: Handle tab Height
  debug("***Drawing tabview***");
  int updated = 0;
  if (component->isUpdated != 0) {
    updated = 1;
    clearPrintBuffer(component);
    component->isUpdated = 0;
    /*Draws the actual tabs*/
    // Update the global coordinates
    component->global_x = component->x + parent->global_x;
    component->global_y = component->y + parent->global_y;

    int start_x = component->x + parent->global_x + 1;
    int start_y = component->y + parent->global_y + 1;

    int aux_x = start_x;
    int aux_y = start_y;
    
    int arrowLengthStart = strlen(component->tabview_properties.iconStart);
    int arrowLengthEnd = strlen(component->tabview_properties.iconEnd);

    int offset = component->tabview_properties.offset;
    int max_tab_sapce =
        component->real_width - arrowLengthEnd - arrowLengthStart;
    /*Calculates the offset to show the selected tab*/
    int auxOffset = 0;
    if (component->tabview_properties.snapTab) {
      for (int i = 0; i < component->tabview_properties.tabCount; i++) {
        if (i != component->tabview_properties.selectedTab) {
          auxOffset += strlen(component->tabview_properties.tabTitles.table[i]);
        } else {
          int len_tab =
              strlen(component->tabview_properties.tabTitles.table[i]);
          // If start of selected tab is less than offset, adjust offset
          if (auxOffset < offset) {
            offset = auxOffset;
          }
          // If end of selected tab is more than end, adjust offset
          else if (len_tab + auxOffset > max_tab_sapce + offset) {
            offset = auxOffset + len_tab - max_tab_sapce;
          }
        }
      }
      component->tabview_properties.offset = offset;
    }

    // Draw the first right icon
    debug("Drawing first icon at %d %d", aux_x, aux_y);
    printText(aux_x, aux_y, component->tabview_properties.iconStart,
              component->tabview_properties.bgColor,
              component->tabview_properties.txtColor,
              component);
    aux_x += strlen(component->tabview_properties.iconStart);

    // Draw the actual tabs
    debug("Drawing tabs");
    for (int i = 0; i < component->tabview_properties.tabCount; i++) {
      debug("tab %d", i + 1);
      Color bgColor;
      Color fwColor;
      debug(".. Title: %s", component->tabview_properties.tabTitles.table[i]);
      int max_titleLength =
          start_x + component->real_width - aux_x - arrowLengthEnd;
      int titleLength =
          strlen(component->tabview_properties.tabTitles.table[i]);
      debug(".. Title of length %d", titleLength);

      auxOffset = 0;
      if (offset > 0) {
        if (offset <= titleLength) {
          auxOffset = offset;
        }
        offset -= titleLength;
      }

      titleLength = max_titleLength >= (titleLength - auxOffset)
                        ? (titleLength - auxOffset)
                        : max_titleLength;
      char *title = malloc(sizeof(char) * (titleLength+1));
      // strncpy(title, component->tabview_properties.tabTitles.table[i],
      // titleLength);
      debug(".. titleLength: %d", titleLength);

      if (titleLength > 0) {
        strncpy(title,
                component->tabview_properties.tabTitles.table[i] + auxOffset,
                titleLength);
        title[titleLength] = '\0';
        // title[titleLength + auxOffset] = '\0';
      }

      if (i == component->tabview_properties.selectedTab) {
        bgColor = component->tabview_properties.bgSelectedColor;
        fwColor = component->tabview_properties.txtSelectedColor;
      } else if (i == component->tabview_properties.focusTab) {
        bgColor = component->tabview_properties.bgFocusColor;
        fwColor = component->tabview_properties.txtFocusColor;
      } else {
        bgColor = component->tabview_properties.bgColor;
        fwColor = component->tabview_properties.txtColor;
      }
      if (offset < 1) {
        debug(".. Drawing tab %s at %d %d",
              component->tabview_properties.tabTitles.table[i], aux_x, aux_y);
        printText(aux_x, aux_y, title, bgColor, fwColor,
                  component);
        aux_x += titleLength;
        debug("Aux_x: %d", aux_x);
      }
      free(title);

      if (aux_x == (start_x + component->real_width - arrowLengthEnd))
        break;
    }

    int leftTabToDraw =
        start_x + component->real_width - arrowLengthEnd - aux_x;
    for (int i = 0; i < leftTabToDraw; i++) {
      printText(aux_x, start_y, " ", component->tabview_properties.bgColor,
                component->tabview_properties.txtColor,
                component);
      aux_x++;
    }

    // Draw the final arrow
    aux_x = start_x + component->real_width - arrowLengthEnd;
    printText(aux_x, aux_y, component->tabview_properties.iconEnd,
              component->tabview_properties.bgColor,
              component->tabview_properties.txtColor,
              component);
  }

  if (forceDraw || updated){
    debug("Painting tab view component");
    printBuffer(component);
  }
  // Draws the component of the selected tab
  if (component->tabview_properties.selectedTab >= component->childCount)
    return;
  drawComponent(component->children[component->tabview_properties.selectedTab],
                component, forceDraw || updated);
}

/*Function that draws a text component*/
void drawTextComponent(Component *component, int forceDraw) {
  debug("Drawing text component");
  int updated = 0;
  if (component->isUpdated != 0) {
    component->isUpdated = 0;
    updated = 1;
    clearPrintBuffer(component);
    component->isUpdated--;
    debug("Printing text %s in text of size %dx %dy. Len: %d",
          component->text_properties.content, component->real_width,
          component->real_height, strlen(component->text_properties.content));
    char *stringToPrint = component->text_properties.content;
    int maxStrSize = (strlen(stringToPrint) * 4*2) + 10;
    char *finalString = malloc(sizeof(char) * maxStrSize);
    strcpy(finalString, "");
    debug("Final string: %s", finalString);
    char *wordToPrint = malloc(sizeof(char) * (strlen(stringToPrint) +1));
    char *currentColor = malloc(sizeof(char) * strlen(stringToPrint));
    int calculatedHeight = 1;
    int wordOffset = 0;
    int wordOffsetByte = 0;
    int lineOffset = 0;
    int lineOffsetByte = 0;
    int firstWord = 1;
    int maxWidth = 0;
    int readingColor = 0;
    int printingColor = 0;
    size_t symbol_bytes = 1;
    unsigned char c;
    char completeChar[5];
    int gathering_char_byte = 0;

    // Calculate string height
    for (int i = 0; i < strlen(stringToPrint) + 1; i++) {
      c = stringToPrint[i];
      if (gathering_char_byte == 0){
        // Check if byte starts a multi-byte sequence
        if ((c & 0x80) == 0x00) {      // 0xxxxxxx: 1-byte ASCII
            symbol_bytes = 1;
        } else if ((c & 0xE0) == 0xC0) { // 110xxxxx: 2-byte sequence
            symbol_bytes = 2;
        } else if ((c & 0xF0) == 0xE0) { // 1110xxxx: 3-byte sequence
            symbol_bytes = 3;
        } else if ((c & 0xF8) == 0xF0) { // 11110xxx: 4-byte sequence
            symbol_bytes = 4;
        }
        debug("Symbol bytes: %d", symbol_bytes);
        gathering_char_byte = symbol_bytes;
      }

      if (gathering_char_byte > 0){
        completeChar[symbol_bytes-gathering_char_byte] = c;
        gathering_char_byte--;
        if (gathering_char_byte > 0) continue;
      }
      completeChar[symbol_bytes-gathering_char_byte] = '\0';

      // For every letter, store each word, and if it fits in width, print it
      debug("Char to print: %s", completeChar);
      debug("..WordOffset %d", wordOffset);
      debug("..LineOffset %d", lineOffset);

      if (stringToPrint[i] == '\e'){
        readingColor = 1;
        printingColor = 1;
      }
      if (readingColor){
        currentColor[wordOffset] = stringToPrint[i];
        wordOffset++;
        if (stringToPrint[i] == 'm'){
          readingColor = 0;
          currentColor[wordOffset] = '\0';
          strncat(finalString, currentColor, wordOffset);
          wordOffset = 0;
        }
        continue;
      }

      if (stringToPrint[i] == ' ' || stringToPrint[i] == '\n' ||
          stringToPrint[i] == '\r' || stringToPrint[i] == '\t' ||
          stringToPrint[i] == '\0') {
        wordToPrint[wordOffsetByte] = '\0';
        // If word can be stored inside the remaining string, store it
        if ((stringToPrint[i] != '\0' &&
             wordOffset + 1 <= (component->real_width - lineOffset)) ||
            (stringToPrint[i] == '\0' &&
             wordOffset <= (component->real_width - lineOffset))) {
          // wordToPrint[wordOffset] = '\0';
          debug("Storing word in final string: %s", wordToPrint);
          debug("Final string: %s", finalString);
          // No need for adding new line
          if (!firstWord)
            strcat(finalString, " ");
          firstWord = 0;
          strncat(finalString, wordToPrint, wordOffsetByte);
          strcpy(wordToPrint, "");
          lineOffset += wordOffset + 1;
          lineOffsetByte += wordOffsetByte +1;
          wordOffset = 0;
          wordOffsetByte = 0;

          if (stringToPrint[i] == '\0') {
            strcat(finalString, "\0");
            break;
          }
        } else {
          // Store word in next line
          debug("New line jump for word: %s", wordToPrint);
          calculatedHeight++;
          if (lineOffset > maxWidth){
            maxWidth = lineOffset;
            debug("New max width = %d", maxWidth);
          }

          // If next line is over the limit, put '...'
          if (calculatedHeight > component->real_height || calculatedHeight > component->parent->real_height) {
            int remainingSpace = component->real_width - lineOffset;
            if (!firstWord && remainingSpace > 0)
              strcat(finalString, " ");
            firstWord = 0;
            if (remainingSpace == 0)
              remainingSpace = 1;
            strncat(finalString, wordToPrint, remainingSpace - 1);
            strcat(finalString, "…\0");
            debug("Remaining space: %d", remainingSpace);
            break;
          } else {
            // If next line is available, store the word in next line
            strcat(finalString, "\n\0");
            if (printingColor){
              debug("Inserting color %d into %d long string, max: %d", strlen(finalString), strlen(currentColor), maxStrSize);
              strcat(finalString, currentColor);
            }
            strncat(finalString, wordToPrint, wordOffset);
            lineOffset = wordOffset + 1;
            lineOffsetByte = wordOffsetByte +1;
            wordOffset = 0;
            wordOffsetByte = 0;
            strcpy(wordToPrint, "");
          }
        }

        if (stringToPrint[i] == '\n' || stringToPrint[i] == '\r') {
          strncat(finalString, stringToPrint + i, 1);
          calculatedHeight++;
          if (lineOffset > maxWidth) maxWidth = lineOffset;
          wordOffset = 0;
          wordOffsetByte = 0;
          lineOffset = 0;
          lineOffsetByte = 0;
          firstWord = 1;
        } else if (stringToPrint[i] == '\t') {
          strncat(finalString, stringToPrint + i, 1);
          // IDK what to do, treat it as 8 spaces
          lineOffset += 8;
          lineOffsetByte += 8;
          wordOffset = 0;
          wordOffsetByte = 0;
        }

      } else {
        // wordToPrint[wordOffset] = stringToPrint[i];
        for (int j = 0; j<symbol_bytes; j++){
          wordToPrint[wordOffsetByte+j] = completeChar[j];
        }
        wordToPrint[wordOffsetByte+symbol_bytes] = '\0';
        debug("Inserting char \'%s\' in word to print: \"%s\"", completeChar, wordToPrint); 
        wordOffset++;
        wordOffsetByte+=symbol_bytes;
        // lineOffset++;
      }
      // If word too long, split it with '-'
    }

    int start_x = component->x + component->parent->global_x;
    int preliminar_width = component->real_width;

    //component->global_x = start_x + (int)((preliminar_width - maxWidth)/2);
    component->global_x = start_x;
    debug("Preliminar width = %d", preliminar_width);
    debug("maxWidth = %d", maxWidth);
    
    int start_y = component->y + component->parent->global_y;
    int preliminar_height = component->real_height;

    //component->global_y = start_y + (int)((preliminar_height - calculatedHeight)/2);
    component->global_y = start_y;


    int init_line = 0;
    int line_index = 0;

    debug("Final String being printed: %s", finalString);
    int finalStringLength = strlen(finalString);
    for (int i = 0; i < finalStringLength + 1; i++) {
      debug("Char reading: %c", finalString[i]);
      if (finalString[i] == '\n' || finalString[i] == '\r' ||
          finalString[i] == '\0' || i == strlen(finalString)) {
        finalString[i] = '\0';
        debug("Printing final String: %s\n At: %dx, %dy",
              finalString + init_line, component->global_x,
              component->global_y + line_index);
        printText(component->global_x + 1, component->global_y + line_index + 1,
                  finalString + init_line, component->text_properties.bgColor,
                  component->text_properties.textColor,
                  component);
        init_line = i + 1;
        line_index++;
      }
    }
    // Free the strings
    free(finalString);
    free(wordToPrint);
    free(currentColor);
  }

  if (forceDraw || updated) printBuffer(component);

  for (int i = 0; i < component->childCount; i++) {
    if (component->children[i] != NULL) {
      drawComponent(component->children[i], component->parent, forceDraw || updated);
    }
  }
  // int i = 0/0;
}

/*Function that draws the TreeView*/
void drawTreeView(Component *component, int forceDraw) {
  debug("\n\n*** Drawing treeViewComponent at %dx %dy ***	\n", component->x,
        component->y);
  if (component->isUpdated == 0){
    if (forceDraw) printBuffer(component);
    return;
  }
  clearPrintBuffer(component);
  component->isUpdated = 0;
  preCalculateTreeViewComponent(component);

  component->global_x = component->parent->global_x + component->x;
  component->global_y = component->parent->global_y + component->y;
  drawBox(component->global_x,
      component->global_y,
      component->real_height, 
      component->real_width,
      0,
      component->parent->backgroundColor,
      component->parent->backgroundColor,
      component);
  debug("Parent local coords: %dx %dy", component->parent->x,
        component->parent->y);
  debug("Parent global coords: %dx %dy", component->parent->global_x,
        component->parent->global_y);
  debug("Available size %dx, %dy", component->real_width, component->real_height);
  int maxHeight = component->global_y + component->height;
  int maxWidth = component->global_x + component->width;

  char *stringToPrint = malloc(sizeof(char) * component->width);
  // Iterate over each element and draw it
  TreeViewElement *current = component->treeview_properties.child;
  int actualHeight = -1;
  int hierarchyLevel = 0;
  int alternateCounter = 0;
  int alternattingPattern = (component->treeview_properties.nColors - 4) / 2;
  int highlightContext = 0;
  int auxOffset = 0;
  int isScrolled = 0;

  // Check the offset
  if (component->treeview_properties.snapElement) {
    while (current != NULL) {
      if (auxOffset >= component->treeview_properties.offset) {
        actualHeight++;
      }
      if (current->status == 2) {
        // Calculate correct offset
        // If object is in upper bound
        if (actualHeight == -1) {
          component->treeview_properties.offset = auxOffset;
          isScrolled = 1;
        } else if (actualHeight >= component->real_height) {
          component->treeview_properties.offset =
              auxOffset - component->real_height + 1;
          isScrolled = 1;
        }
        break;
      }
      current = getNextTreeViewElement(current, current->collapsed);
      auxOffset++;
    }
  }

  /*Start drawing*/
  debug("Start drawing element by element. Current: %d. Size: %d", component->treeview_properties.child, actualHeight);
  actualHeight = 0;
  auxOffset = 0;
  current = component->treeview_properties.child;
  while (current != NULL) {
    if (auxOffset >= component->treeview_properties.offset) {
      //if (isScrolled || current->isUpdated) {
        //current->isUpdated = 0;
        // Set up the text element
        Component *textElement = ((Component *)current->textComponent);

        debug("Drawing text element %s", textElement->text_properties.content);
        textElement->parent = component;
        textElement->isUpdated = 1;
        textElement->y = actualHeight;
        textElement->real_height = 1;
        textElement->real_width = component->real_width - hierarchyLevel * 3;

        // Text content
        if (textElement->text_properties.content == NULL)
          free(textElement->text_properties.content);
        int textSizeColumns = getStringColumnWidth(current->texts.table[0]) +
                       getStringColumnWidth(current->texts.table[1]) +
                       getStringColumnWidth(current->texts.table[2]) + 3;
        int textSizeBytes = strlen(current->texts.table[0]) +
                       strlen(current->texts.table[1]) +
                       strlen(current->texts.table[2]) +10;
        if (textSizeColumns != (component->real_width - hierarchyLevel * 3)){
          int diff = component->real_width + 1 - hierarchyLevel * 3 - textSizeColumns;
          textSizeColumns += diff;
          textSizeBytes += diff;
        }

        if (textElement->text_properties.content != NULL){
          free(textElement->text_properties.content);
        }
        textElement->text_properties.content =
            malloc(sizeof(char) * (textSizeBytes));
        memset(textElement->text_properties.content, ' ', textSizeBytes - 1);
        int finalLength = 0;
        int finalLengthColumns = 0;
        if (current->childElement != NULL) {
          finalLength = strlen(current->texts.table[current->collapsed]) +
                        strlen(current->texts.table[2]) + 4;
          sprintf(textElement->text_properties.content, "[%s] %s",
                  current->texts.table[current->collapsed],
                  current->texts.table[2]);
        } else {
          finalLength = strlen(current->texts.table[2]) + 1;
          sprintf(textElement->text_properties.content, "%s",
                  current->texts.table[2]);
        }
        
        if (textSizeColumns == component->real_width + 1 - hierarchyLevel * 3) {
          textElement->text_properties.content[finalLength - 1] = ' ';
          textElement->text_properties.content[textSizeBytes-1] = '\0';
          int finalStringChar = getStringColumnIndex(textElement->text_properties.content, textSizeColumns-1);
          textElement->text_properties.content[finalStringChar] = '\0';
        }

        // Text color
        debug("Drawing tree element %d with status %d", current, current->status);
        switch (current->status) {
        case 0:
          // Idle status
          textElement->text_properties.bgColor =
              component->treeview_properties
                  .colors[4 + alternateCounter * alternattingPattern];
          textElement->text_properties.textColor =
              component->treeview_properties
                  .colors[5 + alternateCounter * alternattingPattern];
          break;
        case 1:
          // Hover status
          textElement->text_properties.bgColor =
              component->treeview_properties.colors[2];
          textElement->text_properties.textColor =
              component->treeview_properties.colors[3];
          break;
        case 2:
          // Selected/Focus
          textElement->text_properties.bgColor =
              component->treeview_properties.colors[0];
          textElement->text_properties.textColor =
              component->treeview_properties.colors[1];
          break;
        }
        // int i = 0/0;
        // Draw the hierarchy elements
        char *stringToDraw;
        for (int i = 0; i < hierarchyLevel; i++) {
          if (i < hierarchyLevel - 1)
            stringToDraw = " │ ";
          else if (current->nextElement == NULL)
            stringToDraw = " └ ";
          else
            stringToDraw = " ├ ";
          // Draw highlighted context only if we are at the correct level
          printText(
              component->global_x + i * 3 + 1,
              component->global_y + actualHeight + 1, stringToDraw,
              (highlightContext > 0 && i == (hierarchyLevel - highlightContext))
                  ? component->treeview_properties.colors[0]
                  : textElement->text_properties.bgColor,
              (highlightContext > 0 && i == (hierarchyLevel - highlightContext))
                  ? component->treeview_properties.colors[1]
                  : textElement->text_properties.textColor,
                  component);
        }

        textElement->x = 3 * hierarchyLevel;

        // Draw the text element
        drawTextComponent(textElement, 1);
        appendToPrintBuffer(component, *textElement->printBuffer);

      //}
      actualHeight++;
    }else{
      debug("Element out of offset: %d", component->treeview_properties.offset);
    }

    // Get next element
    if (!current->collapsed && current->childElement != NULL) {
      current = current->childElement;
      hierarchyLevel++;
      if (highlightContext > 0)
        highlightContext++;
    } else if (current->nextElement != NULL)
      current = current->nextElement;
    else if (current->parentElement != NULL &&
             current->parentElement->nextElement != NULL) {
      current = current->parentElement->nextElement;
      hierarchyLevel--;
      if (highlightContext > 0)
        highlightContext--;
    } else {
      break;
    }
    auxOffset++;
    if (actualHeight >= component->real_height)
      break;

    alternateCounter = alternateCounter == (alternattingPattern - 1)
                           ? 0
                           : alternateCounter + 1;

    // Hightlighting context
    if (highlightContext == 0) {
      if (component->treeview_properties.highlightMode == 0 &&
          current->parentElement != NULL &&
          current->parentElement->status == 2) {
        highlightContext = 1;
      } else if (component->treeview_properties.highlightMode == 1 &&
                 (component->treeview_properties.selectedElement != NULL &&
                    component->treeview_properties.selectedElement->parentElement == current->parentElement)
                ) {
        highlightContext = 1;
      }
    }
  }

  debug("Painting tree view component");
  printBuffer(component);


  free(stringToPrint);
}

void drawSettingsComponent(Component *component, int forceDraw) {
  if (component->isUpdated == 0){
    debug("Drawing setting component from buffer");
    if (forceDraw) printBuffer(component);
    return;
  }
  debug("Drawing setting component from scratch");
  component->isUpdated = 0;
  clearPrintBuffer(component);
  SettingsElement * currentRowElement = component->settings_properties.child;
  int localRow = 0;
  component->global_y = component->parent->global_y + component->y;
  component->global_x = component->parent->global_x + component->x;
  int globalY = component->global_y;
  int globalX = component->global_x;
  int width = component->real_width;
  int height = component->real_height;
  int editing = 0;
  //Iterate over every settings component
  while (currentRowElement != NULL){
    //Check if this needs to be the selected one
    if (component->settings_properties.focusElement == NULL &&
        currentRowElement->fieldType != title_s){
      component->settings_properties.focusElement = currentRowElement;
      component->settings_properties.focusElementIndex = localRow;
    }
    //Render each settings component
    //Create a text element with the width of the component
    Component * textComponent = currentRowElement->textComponent;

    int text_len = strlen(currentRowElement->title);
    
    //Fill the remaining space with blank spaces
    char * text = malloc(sizeof(char) * (width+1));
    memset(text, ' ', width);
    text[width] = '\0';
    sprintf(text, "%s", currentRowElement->title);
    fflush(stdout);
    if(text_len > 0) text[text_len] = ' ';
    if (textComponent == NULL){
      textComponent = newTextComponent(text, component);
      currentRowElement->textComponent = textComponent;

    }else{
      if(textComponent->text_properties.content != NULL){
        free(textComponent->text_properties.content);
        textComponent->text_properties.content = NULL;
      }
      //textComponent->text_properties.content = text;
      insertString(text, &(textComponent->text_properties.content));
    }
    free(text);

    textComponent->real_height = 1;
    textComponent->real_width = width;
    textComponent->x = 0;
    textComponent->y = localRow;
    textComponent->text_properties.textColor = component->settings_properties.colors[3];
    textComponent->text_properties.bgColor = component->settings_properties.colors[2];
    if (currentRowElement == component->settings_properties.focusElement && component->settings_properties.editing == 0){
      textComponent->text_properties.textColor = component->settings_properties.colors[1];
      textComponent->text_properties.bgColor = component->settings_properties.colors[0];
    }
    textComponent->isUpdated = 1;
    drawTextComponent(textComponent, 1);
    if (component->settings_properties.focusElement == currentRowElement &&
          component->settings_properties.editing == 1){
      editing = 1;
    }else{
      editing = 0;
    }

    //Draw the input widget
    switch (currentRowElement->fieldType) {
      case title_s:
        //Title component has nothing else
        break;
      case number_s:
        //Number input
        drawNumberInputSetting(component, currentRowElement, globalX, globalY, localRow, editing);
        break;
      
      case line_text_s:
        drawLineTextSetting(component, currentRowElement, globalX, globalY, localRow, editing);
        break;

      case check_s:
        drawCheckSetting(component, currentRowElement, globalX, globalY, localRow);
        break;

      case list_s:
        drawListSetting(component, currentRowElement, globalX, globalY, localRow, editing);
        break;

      default:
        break;
    }
    currentRowElement = currentRowElement->nextElement;
    localRow++;
  }
  debug("Painting settings component");
  printBuffer(component);
}

void drawLineTextSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow, int editing){
  debug("Drawing text settings");
  //Draw the text content from the offset and add white spaces if there is more space
  int start = strlen(currentRowElement->title)+1+globalX;
  int end = start + currentRowElement->line_text_data.width;
  if (currentRowElement->line_text_data.width == -1){
    end = -1;
  }
  if (end > (component->global_x + component->real_width) || end == -1){
    end = component->global_x + component->real_width;
  }
  int realInputWidth = end - start;

  char * printBuffer = malloc(sizeof(char) * realInputWidth+1);
  char * textContent = currentRowElement->line_text_data.textContent;
  int offset = currentRowElement->line_text_data.offset;
  if (strlen(textContent) < currentRowElement->line_text_data.cursorPosition){
    //currentRowElement->line_text_data.cursorPosition = strlen(textContent);
  }

  int textSizeToPrint = strlen(textContent) - offset;
  if (textSizeToPrint < 0) textSizeToPrint = 0;
  if (textSizeToPrint > realInputWidth) textSizeToPrint = realInputWidth;

  sprintf(printBuffer, "%.*s", textSizeToPrint, textContent+offset);
  
  if (realInputWidth > textSizeToPrint) {
    memset(printBuffer+textSizeToPrint, ' ', realInputWidth - textSizeToPrint);
  }
  printBuffer[realInputWidth] = '\0';

  debug("Printing textSetting content: %s", printBuffer);
  //Print the text component
  printText(start+1,
      globalY + localRow+1,
      printBuffer,
      component->settings_properties.colors[4], 
      component->settings_properties.colors[5],
      component
      );

  //Add the cursor if editing
  if (editing){
    char * hightlightChar = malloc(sizeof(char)*2);
    int highlightOffset = currentRowElement->line_text_data.cursorPosition - offset;
    if (highlightOffset >= 0 && highlightOffset < realInputWidth){
      hightlightChar[0] = printBuffer[highlightOffset];
      hightlightChar[1] = '\0';
      printText(start+1+highlightOffset,
          globalY + localRow+1,
          hightlightChar,
          component->settings_properties.colors[0], 
          component->settings_properties.colors[1],
          component
          );
    }
    free(hightlightChar);
  }
  free(printBuffer);
}

void drawCheckSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow){
  debug("Drawing check settings");
  //Draw the text content from the offset and add white spaces if there is more space
  char * printBuffer;
  int start = strlen(currentRowElement->title)+1+globalX;
  switch(currentRowElement->check_data.status){
    case -1:
      printBuffer = "[-]";
      break;
    case 0:
      printBuffer = "[ ]";
      break;
    case 1:
      printBuffer = "[]";
      break;
  }

  printText(start+1,
      globalY + localRow+1,
      printBuffer,
      component->settings_properties.colors[4], 
      component->settings_properties.colors[5],
      component
      );
}

void drawListSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow, int editing){
  debug("Drawing list settings");
  debug("Current Index %d", currentRowElement->list_data.selectedIndex);
  debug("Entries %d", currentRowElement->list_data.entries.length);
  debug("Hint %s", currentRowElement->list_data.hintMessage);
  ListSetting * listSettings = &(currentRowElement->list_data);
  char * dropDownIcon = "󰹹";
  int dropDownIconLenght = strlen(dropDownIcon);

  int start = strlen(currentRowElement->title)+1+globalX;
  int end = 0;
  for (int i = 0; i<listSettings->entries.length; i++){
    debug("Entry %d: %s", i, listSettings->entries.table[i]);
    int auxLength = strlen(listSettings->entries.table[i])+1;
    if (auxLength > end){
      end = auxLength;
    }
  }
  if (listSettings->hintMessage != NULL){
    int auxLength = strlen(listSettings->hintMessage)+1;
    if (auxLength > end){
      end = auxLength;
    }
  }
  end += start +1;

  if (end > (component->global_x + component->real_width)){
    end = component->global_x + component->real_width;
  }
  int realInputWidth = end - start;

  char * printBuffer; 
  if (!editing || editing){
    char * textToShow;
    printBuffer = malloc(sizeof(char) * realInputWidth+1);
    printBuffer[realInputWidth] = '\0';
    //No editing, show current element or hint
    if (listSettings->hintMessage == NULL){
      if (listSettings->selectedIndex == -1){
        listSettings->selectedIndex = 0;
      }
      textToShow = listSettings->entries.table[listSettings->selectedIndex];
    }else{
      if (listSettings->selectedIndex == -1){
        textToShow = listSettings->hintMessage;
      }else{
        textToShow = listSettings->entries.table[listSettings->selectedIndex];
      }
    }

    int textToShowLength = strlen(textToShow);
    if (textToShowLength > (realInputWidth-2)){
      textToShowLength = realInputWidth -2;
    }
    memcpy(printBuffer, textToShow, textToShowLength);

    char *auxBuffer;
    //Print the string
    Color textColor = component->settings_properties.colors[1];
    Color bgColor = component->settings_properties.colors[4];
    if (listSettings->selectedIndex == -1){
      textColor = component->settings_properties.colors[5];
    }
    if (editing){
      bgColor = component->settings_properties.colors[0];
    }
    printText(start+1,
      globalY + localRow+1,
      printBuffer,
      bgColor, 
      textColor,
      component
    );

    if (textToShowLength < strlen(textToShow)){
      auxBuffer = "…";
    }else{
      auxBuffer = " ";
    }
    printText(start+1+textToShowLength,
      globalY + localRow+1,
      auxBuffer,
      bgColor,
      textColor,
      component
    );

    //Print the icon
    printText(start + 1 + textToShowLength+1,
        globalY + localRow +1,
        dropDownIcon,
        component->settings_properties.colors[0],
        component->settings_properties.colors[1],
        component
    );
  }

  free(printBuffer);
}

void drawNumberInputSetting(Component * component, SettingsElement * currentRowElement, int globalX, int globalY, int localRow, int editing){
    //Draws at the end of the title
    int start = strlen(currentRowElement->title)+1+globalX;
    int end = start + currentRowElement->number_data.width;
    if (end > (component->global_x + component->real_width)){
      end = component->global_x + component->real_width;
    }
    int realInputWidth = end - start;
    float multiplier = currentRowElement->number_data.multiplyer;

    //Calculate the final string to print
    char * finalStringBufffer = malloc(sizeof(char)*100);
    char * numberStrBuffer = malloc(sizeof(char)*100);
    char * blankSpacesBuffer = malloc(sizeof(char)*100);

    int maxNumberStringBufferPos = 0;
    int minNumberStringBufferPos = 0;
    int multiplyerPos = floorf(log10f(multiplier));
    int isNegative = 0;
    if (currentRowElement->number_data.float_type == 0){
      //calculate the size of the number
      int inputNumber = currentRowElement->number_data.int_value;
      if (inputNumber < 0) isNegative = 1;
      int maxNumberPos = floorf(log10f(abs(inputNumber)));
      if (inputNumber == 0) maxNumberPos = 0;
      if (editing == 0) multiplyerPos = maxNumberPos;
      maxNumberStringBufferPos = maxNumberPos > multiplyerPos ?  maxNumberPos : multiplyerPos;

      if (maxNumberPos >= multiplyerPos){
        blankSpacesBuffer[0] = '\0';
      }else{
        memset(blankSpacesBuffer, ' ', multiplyerPos-maxNumberPos);
        blankSpacesBuffer[multiplyerPos-maxNumberPos] = '\0';
      }
      sprintf(numberStrBuffer, "%s%d", blankSpacesBuffer, inputNumber);
    }else{
      //calculate the size of the number
      float inputNumber = currentRowElement->number_data.float_value;
      float positiveNumber = currentRowElement->number_data.float_value < 0.0f ? -inputNumber : inputNumber;
      if (inputNumber < 0.0f) isNegative = 1;
      int maxNumberPos = floorf(log10f(positiveNumber));
      if (positiveNumber < 1.0f) maxNumberPos = 0;
      if (inputNumber == 0.0f) maxNumberPos = 0;
      if (editing == 0) multiplyerPos = maxNumberPos;
      else if(multiplyerPos<0) multiplyerPos -= 1;
      maxNumberStringBufferPos = maxNumberPos > multiplyerPos ?  maxNumberPos : multiplyerPos;

      if (maxNumberPos >= multiplyerPos){
        blankSpacesBuffer[0] = '\0';
      }else{
        memset(blankSpacesBuffer, ' ', multiplyerPos-maxNumberPos);
        blankSpacesBuffer[multiplyerPos-maxNumberPos] = '\0';
      }
      sprintf(numberStrBuffer, "%s%.5f", blankSpacesBuffer, inputNumber);
    }

    //Slice the final string to fit in the input
    int idealStartPos = multiplyerPos + realInputWidth-1;
    int numberStrBufferLen = strlen(numberStrBuffer);
    int numberStrStartPos = idealStartPos < maxNumberStringBufferPos ? idealStartPos : maxNumberStringBufferPos;
    int numberStrStartIndex = - numberStrStartPos + maxNumberStringBufferPos;


    for (int i = 0; i<realInputWidth; i++){
      if (i>=(numberStrBufferLen-numberStrStartIndex)){
        finalStringBufffer[i] = ' ';
      }else{
        finalStringBufffer[i] = numberStrBuffer[numberStrStartIndex + i];
      }
    }
    finalStringBufffer[realInputWidth] = '\0';
    printText(start+1,
        globalY + localRow+1,
        finalStringBufffer,
        component->settings_properties.colors[4], 
        component->settings_properties.colors[5],
        component
        );

    if (editing){
      //Hihglight the multiplyer
      char * hightlightChar = malloc(sizeof(char)*2);
      sprintf(hightlightChar, "%c", numberStrBuffer[-multiplyerPos + maxNumberStringBufferPos+isNegative]);
      printText(start+isNegative+1+(numberStrStartPos-multiplyerPos),
          globalY + localRow+1,
          hightlightChar,
          component->settings_properties.colors[0], 
          component->settings_properties.colors[1],
          component
          );
      free(hightlightChar);
    }
    free(numberStrBuffer);
    free(blankSpacesBuffer);
    free(finalStringBufffer);

}

void drawDrowDownMenu(Component *component, int forceDraw) {
  debug("Drawing DropDownMenu");
  if (component->isUpdated == 0){
    if (forceDraw) printBuffer(component);
    return;
  }
  component->isUpdated = 0;
  clearPrintBuffer(component);
  
  DropDownMenu * menuSettings = &component->dd_menu_properties;
  DropDownEntry * currentEntry = menuSettings->entry;
  Component * parent = component->parent;
  char * leftArrow = "<";
  char * rightArrow = ">";
  // Root level drawed only when
  // - Current level is root level
  // - Last level was root level
  if (menuSettings->selectedIndex[1] == -1 ||
      menuSettings->oldSelectedIndex[1] == -1){
    //Draw the root level
    // Update the global coordinates
    component->global_x = component->x + parent->global_x;
    component->global_y = component->y + parent->global_y;
    Color bgColor;
    Color fwColor;

    int start_x = component->x + parent->global_x + 1;
    int start_y = component->y + parent->global_y + 1;

    int aux_x = start_x;
    int aux_y = start_y;
    
    int arrowLengthStart = getStringColumnWidth(leftArrow);
    int arrowLengthEnd = getStringColumnWidth(rightArrow);

    int offset = menuSettings->offset;
    int max_tab_sapce =
        component->real_width - arrowLengthEnd - arrowLengthStart;
    /*Calculates the offset to show the selected tab*/
    int auxOffset = 0;
    int tabIndex = 0;
    while (currentEntry != NULL){
      if (tabIndex != menuSettings->selectedIndex[0]){
        auxOffset += getStringColumnWidth(currentEntry->title);
      }else{
        int len_tab = getStringColumnWidth(currentEntry->title);
        // If start of selected tab is less than offset, adjust offset
        if (auxOffset < offset) {
          offset = auxOffset;
        }
        // If end of selected tab is more than end, adjust offset
        else if (len_tab + auxOffset > max_tab_sapce + offset) {
          offset = auxOffset + len_tab - max_tab_sapce;
        }

      }
      currentEntry = currentEntry->next;
      tabIndex++;
    }
    menuSettings->offset = offset;

    // Draw the first right icon
    if (offset > 0){
      debug("Drawing first icon at %d %d", aux_x, aux_y);
      printText(aux_x, aux_y, leftArrow,
                menuSettings->colors[2],
                menuSettings->colors[3],
                component);
      aux_x += arrowLengthStart;
    }

    // Draw the actual tabs
    debug("Drawing tabs");
    tabIndex = 0;
    currentEntry = menuSettings->entry;
    while(currentEntry != NULL){
      int max_titleLength = start_x + component->real_width - aux_x - arrowLengthEnd;
      int titleLengthCols = getStringColumnWidth(currentEntry->title);

      auxOffset = 0;
      if (offset > 0) {
        if (offset <= titleLengthCols) {
          auxOffset = offset;
        }
        offset -= titleLengthCols;
      }

      titleLengthCols = max_titleLength >= (titleLengthCols - auxOffset)
                        ? (titleLengthCols - auxOffset)
                        : max_titleLength;
      int titleLengthBytes = getStringColumnIndex(currentEntry->title, titleLengthCols);
      char *title = malloc(sizeof(char) * (titleLengthBytes+1));
      debug(".. titleLengthCols: %d", titleLengthCols);
      debug(".. titleLengthBytes: %d", titleLengthBytes);
      //getStringColumnIndex(char *str, int target_col)

      if (titleLengthCols > 0) {
        strncpy(title,
                currentEntry->title + auxOffset,
                getStringColumnIndex(currentEntry->title, titleLengthCols));
        title[titleLengthBytes] = '\0';
        // title[titleLength + auxOffset] = '\0';
      }

      if (tabIndex == menuSettings->selectedIndex[0] && menuSettings->focused == 1) {
        bgColor = menuSettings->colors[0];
        fwColor = menuSettings->colors[1];
      } else {
        bgColor = menuSettings->colors[2];
        fwColor = menuSettings->colors[3];
      }
      if (offset < 1) {
        debug(".. Drawing tab %s at %d %d", currentEntry->title, aux_x, aux_y);
        printText(aux_x, aux_y, title, bgColor, fwColor, component);
        aux_x += titleLengthCols;
        debug("Aux_x: %d", aux_x);
      }
      free(title);

      if (aux_x == (start_x + component->real_width - arrowLengthEnd))
        break;
      if (currentEntry->next == NULL) break;
      currentEntry = currentEntry->next;
      tabIndex++;
    }

    int leftTabToDraw =
        start_x + component->real_width - arrowLengthEnd - aux_x;
    for (int i = 0; i < leftTabToDraw; i++) {
      printText(aux_x, start_y, " ", menuSettings->colors[2],
                menuSettings->colors[3],
                component);
      aux_x++;
    }

    // Draw the final arrow
    if (currentEntry->next != NULL){
      aux_x = start_x + component->real_width - arrowLengthEnd;
      printText(aux_x, aux_y, rightArrow,
                menuSettings->colors[2],
                menuSettings->colors[3],
                component);
    }
  }

  //Next levels are handeled on the input processing
  printBuffer(component);
}

void drawUI() {
  updateAxis();
  int updatingHints = 0;

  if (cmpsToUpdate.length > 0){
    debug("There are components to update");
    updatingHints = 1;
    
    //Only update hints when parent component buffer updated
    for (int i = 0; i < cmpsToUpdate.length; i++){
      if (getRootComponent(cmpsToUpdate.table[i]) == &parentComponent){
        calculateHintMessages(NULL, NULL, NULL, 0);
        break;
      }
    }

    for (int i = 0; i<bufferStackLength; i++){
      calculateComponentDimensions(bufferStack[i], bufferStack[i]);
    }
    for (int i = 0; i < cmpsToUpdate.length; i++){
      calculateComponentDimensions(cmpsToUpdate.table[i], cmpsToUpdate.table[i]->parent);
    }

    //calculateComponentDimensions(&parentComponent, &parentComponent);

    
    //if (viewport->isUpdated){
    //  drawViewport(viewport, viewport->parent);
      //viewport->isUpdated = 0;
    //}
    //TODO: Change this draw component for the actual search of the component on focus
    // Must make a function that recursively search for the focused component and builds the hints
    // Seach by pointer reference
    //drawComponent(focusComponent, focusComponent->parent);

    //drawComponent(&parentComponent, NULL, 0);

  }

  //addComponentToTable(&parentComponent, &cmpsToUpdate);
  // Add viewport to render
  //addComponentToTable(viewport, &cmpsToUpdate);
  // int i = 0/0;

  /*
  for (int i = 0; i < cmpsToUpdate.length; i++) {
    drawComponent(cmpsToUpdate.table[i], cmpsToUpdate.table[i]->parent, 0);
  }*/

  
  if (redrawBuffers){
    debug("Redrawing buffers");
    redrawBuffers = 0;
    for (int i = 0; i<bufferStackLength; i++){
      Component * auxParentCmp = bufferStack[i]->parent;
      if (bufferStack[i] == &parentComponent) auxParentCmp = &parentComponent;
      debug("Drawing buffer (Forced) %d", i);
      drawComponent(bufferStack[i], bufferStack[i], 1);
    }
  }else if(lowerBufferToUpdate != -1){
    debug("Drawing only needed buffers");
    debug("Drawing buffer %d (Regular)", lowerBufferToUpdate);
    for (int i = 0; i < cmpsToUpdate.length; i++){
      if (getRootComponent(cmpsToUpdate.table[i]) == bufferStack[lowerBufferToUpdate]){
        debug("- Component %d", cmpsToUpdate.table[i]);
        drawComponent(cmpsToUpdate.table[i], cmpsToUpdate.table[i]->parent, 0);
      }
    }
    //drawComponent(bufferStack[lowerBufferToUpdate], bufferStack[lowerBufferToUpdate], 0);
    for (int i = lowerBufferToUpdate+1; i<bufferStackLength; i++){
      Component * auxParentCmp = bufferStack[i]->parent;
      if (bufferStack[i] == &parentComponent) auxParentCmp = &parentComponent;
      debug("Drawing buffer %d (Forced)", i);
      drawComponent(bufferStack[i], bufferStack[i], 1);
    }
  }
  lowerBufferToUpdate = -1;
  //drawComponent(&parentComponent, &parentComponent, &actionHints, &modeHints);
  if (updatingHints == 1){
    // int i = 0/0;
    emptyComponentTable(&cmpsToUpdate);
  }
  /*  
    //Draw the hints components
    char * actionHintString = malloc(sizeof(char) * 2000);
    char * modeHintsString = malloc(sizeof(char) * 2000);
    actionHintString[0] = '\0';
    modeHintsString[0] = '\0';

    //Build the final string
    for (int i = 1; i < actionHints.length; i++){
      if (i == 1){
        sprintf(actionHintString, "%s", actionHints.table[i]);
      }else{
        sprintf(actionHintString, "%s  %s", actionHintString, actionHints.table[i]);
      }
    }
    actionHintsComponent->text_properties.content = actionHintString;
    debug("New Actions hint: %s", actionHintString);

    //Build the final string
    for (int i = 1; i < modeHints.length; i++){
      if (i == 1){
        sprintf(modeHintsString, "%s", modeHints.table[i]);
      }else{
        sprintf(modeHintsString, "%s  %s", modeHintsString, modeHints.table[i]);
      }
    }
    modeHintsComponent->text_properties.content = modeHintsString;
    debug("New Mode hint: %s", modeHintsString);

    // Mark components as updated and redraw all
    updateComponent(actionHintsComponent, 1);
    updateComponent(modeHintsComponent, 1);

    calculateComponentDimensions(&parentComponent, &parentComponent);
    //calculateComponentDimensions(actionHintsComponent->parent, actionHintsComponent->parent->parent);
    //calculateComponentDimensions(modeHintsComponent->parent, modeHintsComponent->parent->parent);

    drawComponent(actionHintsComponent->parent, actionHintsComponent->parent->parent);
    drawComponent(modeHintsComponent->parent, modeHintsComponent->parent->parent);


    emptyComponentTable(&cmpsToUpdate);

    free(actionHintString);
    free(modeHintsString);
  }*/
}

int calculateHintMessages(Component * component, StringTable * modeHint, StringTable * actionHint, int alreadyFound){
  if (component == NULL){
    //We are at root level
    StringTable actionHints;
    StringTable modeHints;
    actionHints = newStringTable("");
    modeHints = newStringTable("");
    for(int i = 0; i < parentComponent.childCount; i++){
      //TODO: Memory leak here, must free the memory whenever the tables are no longer used
      if (parentComponent.children[i]->isVisible == 1){
        calculateHintMessages(parentComponent.children[i], &modeHints, &actionHints, 0);
      }
    }

    //Built the final string
    char * actionHintString = malloc(sizeof(char) * 2000);
    char * modeHintsString = malloc(sizeof(char) * 2000);
    actionHintString[0] = '\0';
    modeHintsString[0] = '\0';

    //Build the final string
    for (int i = 1; i < actionHints.length; i++){
      if (i == 1 || strlen(actionHintString) == 0){
        sprintf(actionHintString, "%s", actionHints.table[i]);
      }else{
        sprintf(actionHintString, "%s  %s", actionHintString, actionHints.table[i]);
      }
    }
    //actionHintsComponent->text_properties.content = actionHintString;
    insertString(actionHintString, &(actionHintsComponent->text_properties.content));
    debug("New Actions hint: %s", actionHintString);

    //Build the final string
    for (int i = 1; i < modeHints.length; i++){
      if (i == 1){
        sprintf(modeHintsString, "%s", modeHints.table[i]);
      }else{
        sprintf(modeHintsString, "%s  %s", modeHintsString, modeHints.table[i]);
      }
    }
    if (focusComponent == NULL){
      insertString("1) Top Menu    2) Viewport    3) Object Manager", &(modeHintsComponent->text_properties.content));
      //modeHintsComponent->text_properties.content = "1) Viewport    2) Object Manager";
    }else{
      if (strlen(modeHintsString) == 0){
        sprintf(modeHintsString, "ESC) Exit window focus");
      }else{
        sprintf(modeHintsString, "%s  ESC) Exit window focus", modeHintsString);
      }
      //modeHintsComponent->text_properties.content = modeHintsString;
      insertString(modeHintsString, &(modeHintsComponent->text_properties.content));
    }
    debug("New Mode hint: %s", modeHintsString);


    // Mark components as updated and redraw all
    debug("Action hint: %d. Text: %s", actionHintsComponent, actionHintsComponent->text_properties.content);
    debug("Mode hint: %d. Text: %s", modeHintsComponent, modeHintsComponent->text_properties.content);
    debug("Command hint: %d. Text: %s", commandHintComponent, commandHintComponent->text_properties.content);
	  //actionHintsComponent->parent->backgroundColor = (Color) {255.0f* rand()/(float) RAND_MAX, 255.0f*rand()/(float) RAND_MAX, 255.0f*rand()/(float) RAND_MAX};
	  //modeHintsComponent->parent->backgroundColor = (Color) {255.0f* rand()/(float) RAND_MAX, 255.0f*rand()/(float) RAND_MAX, 255.0f*rand()/(float) RAND_MAX};
	  //commandHintComponent->parent->backgroundColor = (Color) {255.0f* rand()/(float) RAND_MAX, 255.0f*rand()/(float) RAND_MAX, 255.0f*rand()/(float) RAND_MAX};
    updateComponent(actionHintsComponent, 0);
    updateComponent(modeHintsComponent, 0);
    updateComponent(commandHintComponent, 0);
    free(actionHintString);
    free(modeHintsString);
    clearStringTable(&actionHints);
    clearStringTable(&modeHints);
    return 0;
    
  }else{
    //We are not at root level
    int alreadyFoundAux = alreadyFound;
    int foundInChild;
    if (component == focusComponent){
      alreadyFoundAux = 1;
    }
    
    //If already found, search on the selected child only
    switch (component->component_type) {
      case container_t:
        for (int i = 0; i < component->childCount; i++) {
          foundInChild = calculateHintMessages(component->children[i], modeHint, actionHint, alreadyFoundAux);
          alreadyFoundAux = alreadyFoundAux == 1 ? 1 : foundInChild;
        }
        break;
      case tabview_t: 
        alreadyFoundAux = calculateHintMessages(component->children[component->tabview_properties.selectedTab], modeHint, actionHint, alreadyFoundAux);
        break;
      default:
        break;
    }

    if (alreadyFoundAux == 1){
      // Add string if already found 
      if (component->modeHint != NULL && strcmp(component->modeHint, "") != 0) addStringToTable(component->modeHint, modeHint);
      if (component->actionHint != NULL && strcmp(component->actionHint, "") != 0) addStringToTable(component->actionHint, actionHint);
      return 1;
    }
    
    return alreadyFoundAux;
  }
}


/*******************************************************************/
/********************* Component preCalculation ********************/
/*******************************************************************/

/*Function that pre-process a component, updating properties for further
 * calculation*/
void preCalculateComponent(Component *component, Component *parent) {
  if (component->real_height != -1 && component->real_width != -1)
    return;
  component->parent = parent;

  if (component->component_type == tabview_t) {
    component->paddingTop = component->tabview_properties.tabHeight;
  } else if (component->component_type == text_t) {
    /*if (parent->real_height != -1 && parent->real_height != -1){
      debug("Pre calculating text component");
      debug("Parent dims: %dx %dy", parent->real_height, parent->real_width);
      //component->real_height = -1;
      //component->real_width = -1;
      //calculateComponentDimensionsWidth(component, parent);
      //calculateComponentDimensionsHeight(component, parent);
      //calculateComponentDimensions(component, parent);
      calculateTextComponent(component);
    }*/
  } else if (component->component_type == treeview_t) {
    preCalculateTreeViewComponent(component);
  }
}

/*Function that pre calculates the elements inside a treeview*/
void preCalculateTreeViewComponent(Component *component) {
  debug("Preparing treeView");
  // Change status to idle if not selected but status is selected
  TreeViewElement *current = component->treeview_properties.child;
  /*Iterates over every tree element, checking for its status*/
  int stat;
  debug("Tree elem %d", current);
  while (current != NULL) {
    stat = current->status;
    if (current->status == 2 &&
        current != component->treeview_properties.selectedElement) {
      current->status = 0;
      //current->isUpdated = 1;
    }
    if (current == component->treeview_properties.selectedElement) {
      current->status = 2;
      //current->isUpdated = 1;
    }
    debug("Tree elem %d %d->%d", current, stat, current->status);
    current = getNextTreeViewElement(current, 0);
  }
}

/*Function that pre calculates the text dimensions*/
void calculateTextComponent(Component *component) {
  debug("Calculating text component size");
  debug("Text: %s", component->text_properties.content);
  debug("H: %d, W: %d", component->real_height, component->real_width);
  /*IF fit content only width: width = calculated on draw
   *IF fit content only height: calculated on draw
   *IF fit content width AND height: width = string length
   */

  if (component->text_properties.oneLine == 0) {
    int longestSentence = 0;
    char *stringToPrint = component->text_properties.content;
    // char * wordToPrint = malloc(sizeof(char) * strlen(stringToPrint));
    int calculatedHeight = 1;
    int wordOffset = 0;
    int lineOffset = 0;
    
    size_t symbol_bytes = 1;
    unsigned char c;

    // Calculate string height
    for (int i = 0; i < strlen(stringToPrint) + 1; i++) {
      if (symbol_bytes > 1){
        symbol_bytes--;
        continue;
      }
      c = stringToPrint[i];
      // Check if byte starts a multi-byte sequence
      if ((c & 0x80) == 0x00) {      // 0xxxxxxx: 1-byte ASCII
          symbol_bytes = 1;
      } else if ((c & 0xE0) == 0xC0) { // 110xxxxx: 2-byte sequence
          symbol_bytes = 2;
      } else if ((c & 0xF0) == 0xE0) { // 1110xxxx: 3-byte sequence
          symbol_bytes = 3;
      } else if ((c & 0xF8) == 0xF0) { // 11110xxx: 4-byte sequence
          symbol_bytes = 4;
      }
      // For every letter, store each word, and if it fits in width, print it
      debug("Char to print: %c", stringToPrint[i]);
      // debug("..WordOffset %d", wordOffset);
      // debug("..LineOffset %d", lineOffset);
      if (stringToPrint[i] == ' ' || stringToPrint[i] == '\n' ||
          stringToPrint[i] == '\r' || stringToPrint[i] == '\t' ||
          stringToPrint[i] == '\0') {
        // If word can be stored inside the remaining string, store it
        if ((stringToPrint[i] != '\0' &&
             wordOffset + 1 <= (component->real_width - lineOffset)) ||
            (stringToPrint[i] == '\0' &&
             wordOffset <= (component->real_width - lineOffset))) {
          // wordToPrint[wordOffset] = '\0';
          // No need for adding new line
          if (stringToPrint[i] != '\0') {
            lineOffset += wordOffset + 1;
            wordOffset = 0;
          } else {
            lineOffset += wordOffset;
            wordOffset = 0;
          }
          longestSentence =
              longestSentence < lineOffset ? lineOffset : longestSentence;
          // store it in new line otherwise
        } else {
          // Add new line and store word
          longestSentence =
              longestSentence < lineOffset ? lineOffset : longestSentence;
          lineOffset = wordOffset + 1;
          wordOffset = 0;
          calculatedHeight++;
        }

        if (stringToPrint[i] == '\n' || stringToPrint[i] == '\r') {
          debug("Lane junp");
          longestSentence =
              longestSentence < lineOffset ? lineOffset : longestSentence;
          calculatedHeight++;
          wordOffset = 0;
          lineOffset = 0;
        } else if (stringToPrint[i] == '\t') {
          // IDK what to do, treat it as 8 spaces
          lineOffset += 8;
          wordOffset = 0;
        }
        // If word can't be stored in a single line
        // Split word in '-'? Just leave it there?
      } else {
        // wordToPrint[wordOffset] = stringToPrint[i];
        wordOffset++;
        // lineOffset++;
      }
      // If word too long, split it with '-'
    }

    component->real_height = calculatedHeight;
    component->real_width = longestSentence;
    debug("Calculated Height: %d", calculatedHeight);
    debug("Calculated Width: %d", longestSentence);
  } else {
    component->real_height = 1;
    component->real_width = getStringColumnWidth(component->text_properties.content);
    debug("Calculated Height: %d", component->real_height);
    debug("Calculated Width: %d", component->real_width);

    //component->autoHeight = 0;
  }
}

/*Function that calculates component dimensions and populates its properties*/
void calculateComponentDimensions(Component *component, Component *parent) {
  debug("Calculando componente con id %d????", component);
  if (component->real_height != -1 && component->real_width != -1){
    return;
  }

  debug("Calculando componente con id %d", component);
  preCalculateComponent(component, parent);

  if (component->real_width == -1)
    calculateComponentDimensionsWidth(component, parent);
  if (component->real_height == -1)
    calculateComponentDimensionsHeight(component, parent);

  // Process the children that are not processed yet
  debug("Numero hijos: %d", component->childCount);
  // debug("Hijos: %d", 1);
  for (int i = 0; i < component->childCount; i++) {
    debug("Calculando hijo %d", i);
    if (component->children[i]->real_height == -1 ||
        component->children[i]->real_width == -1)
      calculateComponentDimensions(component->children[i], component);
    else
      debug("Size already calculated");
  }
}

/*Function that calculates and populates the dimensions and positions of a
 * component y coordinate*/
void calculateComponentDimensionsHeight(Component *component,
                                        Component *parent) {

  debug("Calculating component height of type %d id and parent %d", component->component_type, component);
  // Skips this one if it's position depends on his parent height and it's not
  // yet been calculated
  if (parent->real_height == 0 && (component->topToBottomOf == parent ||
                                   component->bottomToBottomOf == parent))
    return;
  // Calculates the dimensions
  int componentMarginTop =
      component->marginTop == -1 ? component->margin : component->marginTop;
  int componentMarginBot =
      component->marginBot == -1 ? component->margin : component->marginBot;
  int componentPaddingTop =
      parent->paddingTop == -1 ? parent->padding : parent->paddingTop;
  int componentPaddingBot =
      parent->paddingBot == -1 ? parent->padding : parent->paddingBot;
  int min_y = -1;
  int max_y = -1;


  // Calculate the max and min coords of location
  // Top of component
  if (component->topToTopOf != NULL && component->topToTopOf != parent) {
    if (component->topToTopOf->real_height == -1) {
      calculateComponentDimensionsHeight(component->topToTopOf, parent);
    }
    min_y = component->topToTopOf->y + componentMarginTop;
  } else if (component->topToBottomOf != NULL) {
    if (component->topToBottomOf->real_height == -1) {
      calculateComponentDimensionsHeight(component->topToBottomOf, parent);
    }
    if (component->topToBottomOf == parent) {
      min_y = component->topToBottomOf->real_height;
    } else {
      min_y =
          component->topToBottomOf->y + component->topToBottomOf->real_height;
    }
    min_y += componentMarginTop;
  } else if ((component->bottomToBottomOf == NULL &&
              component->bottomToTopOf == NULL) ||
             component->topToTopOf == parent) {
    // Default: topToTopOf: Parent
    int parentPadding =
        parent->paddingTop != -1 ? parent->paddingTop : parent->padding;
    min_y = componentMarginTop + parentPadding;
  }
  debug("min_y = %d", min_y);

  // Bot of component
  if (component->bottomToTopOf != NULL) {
    if (component->bottomToTopOf->real_height == -1) {
      calculateComponentDimensionsHeight(component->bottomToTopOf, parent);
    }
    int auxHeight;
    if (component->bottomToTopOf == parent) {
      auxHeight = 0;
    } else {
      auxHeight = component->bottomToTopOf->y;
    }
    auxHeight -= componentMarginTop;
    max_y = auxHeight < 0 ? 0 : auxHeight;
  } else if (component->bottomToBottomOf != NULL) {
    if (component->bottomToBottomOf->real_height == -1) {
      calculateComponentDimensionsHeight(component->bottomToBottomOf, parent);
    }
    debug("Parent y size: %d", component->bottomToBottomOf->real_height);

    int auxHeight;
    if (component->bottomToBottomOf == parent) {
      auxHeight = component->bottomToBottomOf->real_height;
    } else {
      auxHeight = component->bottomToBottomOf->y +
                  component->bottomToBottomOf->real_height;
    }
    auxHeight -= componentMarginBot;
    if (component->bottomToBottomOf == parent) {
      int paddingParent =
          parent->paddingBot == -1 ? parent->padding : parent->paddingBot;
      auxHeight -= paddingParent;
    }
    max_y = auxHeight < 0 ? 0 : auxHeight;
  } else if (min_y != -1) {
    // max_y = component->real_height + min_y;
  }
  debug("max_y = %d", max_y);


  if (component == component->parent) {
    debug("Component is parent");
    component->real_height = component->height;
  } else if (component->autoHeight == 1) {
    if (component->component_type == text_t){
      calculateTextComponent(component);
      if (component->real_height < (min_y - min_y)){
        max_y = min_y + component->real_height;
      }
      //component->real_height = component->real_height > (parent->real_height - 2) ? parent->real_height-2 : component->real_height;
    }else{
      debug("Height dependant on childs");
      // Height dependant on children height
      component->real_height = 0;
      int auxHeight = 0;
      int maxHeight = 0;
      for (int i = component->childCount - 1; i >= 0; i--) {
        Component *child = component->children[i];
        if (child->real_height == -1)
          calculateComponentDimensionsHeight(child, component);
        int auxMargin = 0;
        auxMargin += child->marginBot == -1 ? child->margin : child->marginBot;
        auxHeight = child->y + child->real_height + auxMargin;
        maxHeight = maxHeight < auxHeight ? auxHeight : maxHeight;
        maxHeight += componentPaddingBot;
      }

      component->real_height = maxHeight;
      debug("  Height: %d", maxHeight);
    }
  } else {
    component->real_height = component->height;
  }


  // Top not deffined but buttom is -> stick to bottom (Need to know the height)
  // Bottom not deffinned but top is -> Stick to top (Need to know height)
  // None of them deffined: Stick to top //Already did at top

  // Depending on the mode, we calculate the height and position of the object
  if (component->autoHeight == 0 || component->autoHeight == 1) {
    // Apply max and min height
    if (component->maxHeight != -1) {
      if (component->real_height > component->maxHeight)
        component->real_height = component->maxHeight;
    }
    if (component->minHeight != -1) {
      if (component->real_height < component->minHeight)
        component->real_height = component->minHeight;
    }
    // Top not deffined -> stick to bottom
    if (min_y == -1) {
      // max_y -= componentMarginTop;
      min_y = max_y - component->real_height;
    }

    // Bot is not deffined -> stick to top
    if (max_y == -1) {
      // min_y += componentMarginTop;
      max_y = min_y + component->real_height;
    }

    // Both are deffined, we get the middle point (or biased)
    float auxBias = component->yBias != -1 ? component->yBias * 2 : 1;
    if (component != component->parent)
      component->y =
          min_y + auxBias * (max_y - min_y - component->real_height) / 2;

  } else if (component->autoHeight == 2) {
    // We set the top at the maximun, and also the max size
    component->y = min_y;
    // If some of them is not deffined, we assume it 0
    if (max_y == -1 || min_y == -1)
      component->real_height = 0;
    else
      component->real_height = max_y - min_y;

    // Adjust size according to bias

    component->real_height *=
        component->heightBias != -1 ? component->heightBias : 1;

    // Apply max and min height
    if (component->maxHeight != -1) {
      if (component->real_height > component->maxHeight)
        component->real_height = component->maxHeight;
    }
    if (component->minHeight != -1) {
      if (component->real_height < component->minHeight)
        component->real_height = component->minHeight;
    }
    // Both are deffined, we get the middle point (or biased)
    float auxBias = component->yBias != -1 ? component->yBias * 2 : 1;
    if (component != component->parent)
      component->y =
          min_y + auxBias * (max_y - min_y - component->real_height) / 2;
    // if (component != &parentComponent) component->y = middlePoint +
    // component->real_height/2;
  }
  debug("Final height component %d: %d", parent, component->real_height);
  debug("Final y component %d: %d", parent, component->y);
}

/*Function that calculates and populates the dimensions and positions of a
 * component x coordinate*/
void calculateComponentDimensionsWidth(Component *component,
                                       Component *parent) {


  debug("Calculating component width of type %d and parent id %d", component->component_type, parent);
  // Skips this one if it's position depends on his parent height and it's not
  // yet been calculated
  if (parent->real_width == 0 &&
      (component->startToEndOf == parent || component->endToEndOf == parent))
    return;
  // Calculates the dimensions
  int componentMarginStart =
      component->marginStart == -1 ? component->margin : component->marginStart;
  int componentMarginEnd =
      component->marginEnd == -1 ? component->margin : component->marginEnd;
  int componentPaddingStart =
      parent->paddingStart == -1 ? parent->padding : parent->paddingStart;
  int componentPaddingEnd =
      parent->paddingEnd == -1 ? parent->padding : parent->paddingEnd;
  int min_x = -1;
  int max_x = -1;

  // Calculate the max and min coords of location
  // Top of component
  if (component->startToStartOf != NULL &&
      component->startToStartOf != parent) {
    if (component->startToStartOf->real_width == -1) {
      calculateComponentDimensionsWidth(component->startToStartOf, parent);
    }
    min_x = component->startToStartOf->x + componentMarginStart;
  } else if (component->startToEndOf != NULL) {
    if (component->startToEndOf->real_width == -1) {
      calculateComponentDimensionsWidth(component->startToEndOf, parent);
    }
    if (component->startToEndOf == parent) {
      min_x = component->startToEndOf->real_width;
    } else {
      min_x =
          component->startToEndOf->x + component->startToEndOf->real_width;
    }
    min_x += componentMarginStart;
  } else if (component->endToEndOf == NULL && component->endToEndOf == NULL ||
             component->startToStartOf == parent) {
    // Default: topToTopOf: Parent
    int parentPadding =
        parent->paddingStart != -1 ? parent->paddingStart : parent->padding;
    min_x = componentMarginStart + parentPadding;
  }
  debug("min_x = %d", min_x);

  // Bot of component
  if (component->endToStartOf != NULL) {
    if (component->endToStartOf->real_width == -1) {
      calculateComponentDimensionsWidth(component->endToStartOf, parent);
    }
    int auxHeight;
    if (component->endToStartOf == parent) {
      auxHeight = 0;
    } else {
      auxHeight = component->endToStartOf->x;
    }
    auxHeight -= componentMarginStart;
    max_x = auxHeight < 0 ? 0 : auxHeight;
  } else if (component->endToEndOf != NULL) {
    if (component->endToEndOf->real_width == -1) {
      calculateComponentDimensionsWidth(component->endToEndOf, parent);
    }

    int auxHeight;
    if (component->endToEndOf == parent) {
      auxHeight = component->endToEndOf->real_width;
    } else {
      auxHeight = component->endToEndOf->x + component->endToEndOf->real_width;
    }
    auxHeight -= componentMarginEnd;
    if (component->endToEndOf == parent) {
      int paddingParent =
          parent->paddingEnd == -1 ? parent->padding : parent->paddingEnd;
      auxHeight -= paddingParent;
    }
    max_x = auxHeight < 0 ? 0 : auxHeight;
  } else if (min_x != -1) {
    //max_x = component->parent->real_width + min_x;
  }
  debug("max_x = %d", max_x);


  if (component->parent == component) {
    debug("Component is parent");
    component->real_width = component->width;
  } else if (component->autoWidth == 1) {
    debug("Width dependant on childs");
    // Height dependant on children height
    component->real_width = 0;
    int auxHeight = 0;
    int maxHeight = 0;
    for (int i = component->childCount - 1; i >= 0; i--) {
      Component *child = component->children[i];
      int auxMargin = 0;
      auxMargin += child->marginBot == -1 ? child->margin : child->marginBot;

      //If it's a text, precalculate the text size
      if (child->component_type == text_t && (child->autoWidth == 1 || child->autoWidth == 2)){
        int auxTextWidth;
        int auxParentWidth;

        int oneLine = child->text_properties.oneLine;
        child->text_properties.oneLine = 1;
        // Get max width of text component
        calculateTextComponent(child);
        auxTextWidth = child->real_width;

        //If it's a text component, calculate width assuming auto_width = 2 on parent
        if (max_x == -1 || min_x == -1)
           auxParentWidth = auxTextWidth;
        else
           auxParentWidth = max_x - min_x - 2;
        
        //Get the smallest of both
        auxHeight = auxTextWidth > auxParentWidth ? auxParentWidth : auxTextWidth;
        child->text_properties.oneLine = oneLine;
        child->real_width = -1;
        child->real_height = -1;

      }else{
        if (child->real_height == -1) calculateComponentDimensionsWidth(child, component);
        auxHeight = child->y + child->real_height + auxMargin;
      }
      maxHeight = maxHeight < auxHeight ? auxHeight : maxHeight;
      maxHeight += componentPaddingEnd;

    }

    //If it's a text with autoWidth == 1, get the min of available space or string size
    if (component->component_type == text_t){
      // We set the top at the maximun, and also the max size
      component->x = min_x;

      if (min_x == -1){
        min_x = componentMarginStart;
      }
      if (max_x == -1){
        max_x = min_x + component->parent->real_width - componentMarginEnd;
      }

      component->real_width = max_x - min_x;
      // Adjust size according to bias
      component->real_width *=
          component->widthBias != -1 ? component->widthBias : 1;


      calculateTextComponent(component);
      component->real_height = -1;
      //if (component->real_width < (max_x - min_x)){
      //  max_x = min_x + component->real_width;
      //}

      // Both are deffined, we get the middle point (or biased)
      float auxBias = component->xBias != -1 ? component->xBias * 2 : 1;
      if (component != component->parent)
        component->x =
            min_x + auxBias * (max_x - min_x - component->real_width) / 2.0f;
      }else{
        component->real_width = maxHeight;
      }
  } else {
    component->real_width = component->width;
  }


  // Top not deffined but buttom is -> stick to bottom (Need to know the height)
  // Bottom not deffinned but top is -> Stick to top (Need to know height)
  // None of them deffined: Stick to top //Already did at top

  // Depending on the mode, we calculate the height and position of the object
  if (component->autoWidth == 0 || (component->autoWidth == 1 && component->component_type != text_t)) {
    debug("Auto width set to %d", component->autoWidth);
    debug("Max: %d, Min: %d", max_x, min_x);
    // Top not deffined -> stick to bottom
    if (min_x == -1) {
      // max_y -= componentMarginTop;
      min_x = max_x - component->real_width;
    }

    // Bot is not deffined -> stick to top
    if (max_x == -1) {
      // min_y += componentMarginTop;
      max_x = min_x + component->real_width;
    }

    // Both are deffined, we get the middle point (or biased)
    float auxBias = component->xBias != -1 ? component->xBias * 2 : 1;
    if (component != component->parent)
      component->x =
          min_x + auxBias * (max_x - min_x - component->real_width) / 2.0f;

  } else if (component->autoWidth == 2) {
    // We set the top at the maximun, and also the max size
    component->x = min_x;
    // If some of them is not deffined, we assume it 0
    if (max_x == -1 || min_x == -1)
      component->real_width = 0;
    else
      component->real_width = max_x - min_x;

    // Adjust size according to bias

    component->real_width *=
        component->widthBias != -1 ? component->widthBias : 1;

    // Both are deffined, we get the middle point (or biased)
    float auxBias = component->xBias != -1 ? component->xBias * 2 : 1;
    if (component != component->parent)
      component->x =
          min_x + auxBias * (max_x - min_x - component->real_width) / 2.0f;
    // if (component != component->parent) component->y = middlePoint +
    // component->real_height/2;
  }
  debug("Final width component %d: %d", parent, component->real_width);
  debug("Final x component %d: %d", parent, component->x);
  component->calculatedMaxWidth = component->real_width;
}

/*******************************************************************/
/********************* Component creation **************************/
/*******************************************************************/

/*Creates a new container*/
Component *newContainer(Component * parent) {
  Component *cont = malloc(sizeof(Component));
  cont->x = 0;
  cont->y = 0;
  cont->height = 5;
  cont->width = 5;
  cont->autoHeight = 0;
  cont->autoWidth = 0;
  cont->margin = 0;
  cont->marginBot = -1;
  cont->marginStart = -1;
  cont->marginEnd = -1;
  cont->marginTop = -1;
  cont->paddingTop = -1;
  cont->paddingBot = -1;
  cont->paddingStart = -1;
  cont->paddingEnd = -1;
  cont->padding = 0;
  cont->component_type = container_t;
  cont->childCount = 0;
  cont->real_height = -1;
  cont->real_width = -1;
  cont->isUpdated = 3;
  cont->backgroundColor = BG_COLOR;
  cont->border = 1;
  cont->xBias = -1;
  cont->yBias = -1;
  cont->heightBias = -1;
  cont->widthBias = -1;
  cont->maxHeight = -1;
  cont->minHeight = -1;
  cont->topToTopOf = NULL;
  cont->topToBottomOf = NULL;
  cont->bottomToBottomOf = NULL;
  cont->bottomToTopOf = NULL;
  cont->startToStartOf = NULL;
  cont->startToEndOf = NULL;
  cont->endToEndOf = NULL;
  cont->endToStartOf = NULL;
  cont->onKeyPress = handleDefaultInput;
  cont->actionHint = NULL;
  cont->modeHint = NULL;
  cont->isVisible = 1;
  cont->printBuffer = malloc(sizeof(char *));
  *(cont->printBuffer) = malloc(sizeof(char) * 1024);
  cont->printBufferSize = 1024;
  cont->writtenBufferSize = 0;
  cont->parent = parent;
  cont->extraData = NULL;
  cont->borderColor = BORDER_COLOR;
  cont->children = NULL;

  return cont;
}

Component *newContainerCmp(Component * parent) {
  debug("Creating Container");
  Component *cont = newContainer(parent);
  cont->container_properties.transparent = 0;
  return cont;
}
Component *newViewport(Component * parent) {
  debug("Creating viewport");
  Component *cont = newContainer(parent);
  cont->component_type = viewport_t;
  cont->viewport_properties.vp_settings = malloc(sizeof(ViewportSettings));
  cont->viewport_properties.vp_settings->near_clip = 1.0f;
  cont->viewport_properties.vp_settings->far_clip = 10000.0f;
  cont->viewport_properties.vp_settings->pixel_data_buffer = NULL;
  cont->viewport_properties.vp_settings->gpu_frame_buffer = NULL;
  cont->viewport_properties.vp_settings->render_settings = NULL;
  cont->viewport_properties.vp_settings->window = NULL;
  cont->viewport_properties.vp_settings->scene_objects = NULL;

  debug("Create Viewport");
  vp_create_viewport(cont->viewport_properties.vp_settings);

  // cont->viewport_properties.vp_settings->window = NULL;
  // debug("Initializing viewport");
  // vp_init_viewport(cont->viewport_properties.vp_settings);

  return cont;
}

Component *newTabView(Component * parent) {
  debug("\n\n***Creating tabView***");
  Component *cont = newContainer(parent);
  cont->component_type = tabview_t;

  // cont->tabview_properties.iconStart = malloc(sizeof(char)*2);
  cont->tabview_properties.iconStart = " < ";
  // cont->tabview_properties.iconEnd = malloc(sizeof(char)*2);
  cont->tabview_properties.iconEnd = " > ";

  cont->tabview_properties.tabPosition = 0;
  cont->tabview_properties.tabHeight = 1;
  cont->tabview_properties.bgColor = BG_3_COLOR;
  cont->tabview_properties.bgFocusColor = BG_3_COLOR;
  cont->tabview_properties.bgSelectedColor =BG_COLOR_HIGHLIGHT2;
  cont->tabview_properties.txtColor = FONT_2_COLOR;
  cont->tabview_properties.txtFocusColor = FONT_2_COLOR;
  cont->tabview_properties.txtSelectedColor = FONT_COLOR_HIGHLIGHT;

  cont->tabview_properties.tabCount = 0;
  cont->tabview_properties.selectedTab = 0;

  cont->isUpdated = 3;
  cont->tabview_properties.focusTab = -1;
  cont->tabview_properties.snapTab = 0;
  return cont;
}

/*Creates a new text component*/
Component *newTextComponent(char *text, Component * parent) {
  Component *cmp = newContainer(parent);
  cmp->component_type = text_t;
  // cmp->text_properties.content = malloc(sizeof(char) * strlen(text));
  // strcpy(cmp->text_properties.content, text);
  cmp->height = -1;
  cmp->width = -1;
  cmp->autoWidth = 1;
  cmp->autoHeight = 1;
  cmp->text_properties.content = NULL;
  insertString(text, &(cmp->text_properties.content));
  cmp->text_properties.bgColor = BG_COLOR;
  cmp->text_properties.textColor = FONT_COLOR;
  cmp->text_properties.oneLine = 0;
  return cmp;
}

/*Creates a new TreeViewComponent*/
Component *newTreeViewComponent(Component * parent) {
  Component *cmp = newContainer(parent);
  cmp->component_type = treeview_t;
  cmp->treeview_properties.nColors = 8;
  cmp->treeview_properties.colors = malloc(sizeof(Color) * 8);
  cmp->treeview_properties.colors[0] = BG_COLOR_HIGHLIGHT;
  cmp->treeview_properties.colors[1] = FONT_COLOR_HIGHLIGHT;
  cmp->treeview_properties.colors[2] = BG_2_COLOR;
  cmp->treeview_properties.colors[3] = FONT_2_COLOR;
  cmp->treeview_properties.colors[4] = BG_COLOR;
  cmp->treeview_properties.colors[5] = FONT_2_COLOR;
  cmp->treeview_properties.colors[6] = BG_2_COLOR;
  cmp->treeview_properties.colors[7] = FONT_2_COLOR;
  cmp->treeview_properties.highlightMode = 0;

  cmp->treeview_properties.child = NULL;
  cmp->treeview_properties.snapElement = 1;
  cmp->treeview_properties.selectedElement = NULL;
  cmp->border = 0;
  cmp->isUpdated = 3;

  return cmp;
}

/*Creates a treeViewElement*/
TreeViewElement *newTreeViewElement(TreeViewElement *parent, int isChild) {
  TreeViewElement *elem = malloc(sizeof(TreeViewElement));
  if (isChild == 0 && parent != NULL)
    parent->nextElement = elem;
  else if (isChild == 1 && parent != NULL)
    parent->childElement = elem;
  elem->nextElement = NULL;
  elem->childElement = NULL;
  elem->parentElement = NULL;
  elem->prevElement = NULL;
  if (isChild == 1)
    elem->parentElement = parent;
  else if (isChild == 0 && parent != NULL){
    elem->parentElement = parent->parentElement;
    elem->prevElement = parent;
  }
  else if (isChild == 0 && parent == NULL){
    elem->prevElement = parent;
    elem->parentElement = parent;
  }
  elem->collapsed = 0;
  elem->textComponent = newTextComponent("", NULL);
  elem->texts = newStringTable("-");
  elem->status = 0;
  elem->data = NULL;
	//elem->isUpdated = 1;
  addStringToTable("+", &(elem->texts));

  return elem;
}

/*Creates a new Settings component*/
Component * newSettingsComponent(Component * parent) {
  Component *cmp = newContainer(parent);
  cmp->component_type = settings_t;
  cmp->settings_properties.nColors = 8;
  cmp->settings_properties.colors = malloc(sizeof(Color) * 8);
  cmp->settings_properties.colors[0] = BG_COLOR_HIGHLIGHT;
  cmp->settings_properties.colors[1] = FONT_COLOR_HIGHLIGHT;
  cmp->settings_properties.colors[2] = BG_2_COLOR;
  cmp->settings_properties.colors[3] = FONT_2_COLOR;
  cmp->settings_properties.colors[4] = BG_COLOR;
  cmp->settings_properties.colors[5] = FONT_2_COLOR;
  cmp->settings_properties.colors[6] = BG_2_COLOR;
  cmp->settings_properties.colors[7] = FONT_2_COLOR;
  cmp->settings_properties.focusElement = NULL;
  cmp->settings_properties.offset = 0;
  cmp->settings_properties.focusElementIndex = 0;
  cmp->settings_properties.fieldUpdated = NULL;
  cmp->settings_properties.editing = 0;

  cmp->settings_properties.child = NULL;
  cmp->border = 0;
  cmp->isUpdated = 3;


  return cmp;
}
SettingsElement * newSettingsElement(char * title, SettingsElement * prevElement, SettingsElement * nextElement){
  SettingsElement * element = malloc(sizeof(SettingsElement));
  element->nextElement = NULL;
  element->previousElement = NULL;
  if (prevElement != NULL){
    element->previousElement = prevElement;
    element->previousElement->nextElement = element;
  }
  if (nextElement != NULL){
    element->nextElement = nextElement;
    element->nextElement->previousElement = element;
  }
  element->title = title;
  element->textComponent = NULL;
  return element;
}

SettingsElement * newSettingsTitleElement(char * content, SettingsElement * prevElement, SettingsElement * nextElement){
  SettingsElement * element = newSettingsElement(content, prevElement, nextElement);
  element->fieldType = title_s;
  return element;
}

SettingsElement * newSettingsNumberInput(char * title, int isFloat, SettingsElement * prevElement, SettingsElement * nextElement){
  SettingsElement * element = newSettingsElement(title, prevElement, nextElement);
  element->fieldType = number_s;
  element->number_data.float_type = isFloat;
  element->number_data.multiplyer = 1;
  element->number_data.width = 12;
  element->number_data.float_precision = 5;
  if (isFloat) element->number_data.float_value = 0.0f;
  else element->number_data.int_value = 0;

  return element;
}

SettingsElement * newSettingsLineText(char * title, int textSize, SettingsElement * prevElement, SettingsElement * nextElement){
  SettingsElement * element = newSettingsElement(title, prevElement, nextElement);
  element->fieldType = line_text_s;
  element->line_text_data.maxTextSize = textSize > 0 ? textSize : 100;
  element->line_text_data.textContent = calloc(sizeof(char)*(element->line_text_data.maxTextSize+1), sizeof(char));
  element->line_text_data.textContent[element->line_text_data.maxTextSize] = '\0';
  element->line_text_data.cursorPosition = 0;
  element->line_text_data.offset = 0;
  element->line_text_data.width = 12;

  return element;
}

SettingsElement * newSettingsCheck(char * title, int triState, SettingsElement * prevElement, SettingsElement * nextElement){
  SettingsElement * element = newSettingsElement(title, prevElement, nextElement);
  element->fieldType = check_s;
  element->check_data.status = 0;
  element->check_data.triState = triState;

  return element;
}

SettingsElement * newSettingsList(char * title, char * hintMessage, SettingsElement * prevElement, SettingsElement * nextElement){
  SettingsElement * element = newSettingsElement(title, prevElement, nextElement);
  element->fieldType = list_s;
  element->list_data.entries = newStringTable(NULL);
  element->list_data.hintMessage = NULL;
  if(hintMessage != NULL){
    insertString(hintMessage, &(element->list_data.hintMessage));
  }
  // If no hint, on render, the selected element will be 0, else, a hint will show
  element->list_data.selectedIndex = -1;

  return element;
}

Component * newDropDownMenu(Component * parent) {
  Component *cmp = newContainer(parent);
  cmp->component_type = dd_menu_t;
  cmp->dd_menu_properties.nColors = 8;
  cmp->dd_menu_properties.colors = malloc(sizeof(Color) * 8);
  cmp->dd_menu_properties.colors[0] = BG_COLOR_HIGHLIGHT;
  cmp->dd_menu_properties.colors[1] = FONT_COLOR_HIGHLIGHT;
  cmp->dd_menu_properties.colors[2] = BG_3_COLOR;
  cmp->dd_menu_properties.colors[3] = FONT_2_COLOR;
  cmp->dd_menu_properties.colors[4] = BG_2_COLOR;
  cmp->dd_menu_properties.colors[5] = FONT_2_COLOR;
  cmp->dd_menu_properties.colors[6] = BG_COLOR;
  cmp->dd_menu_properties.colors[7] = FONT_2_COLOR;
  cmp->dd_menu_properties.entry = 0;
  cmp->dd_menu_properties.floatingWindow = NULL;
  cmp->dd_menu_properties.offset= 0;
  cmp->dd_menu_properties.selectedIndex[0] = 0;
  cmp->dd_menu_properties.selectedIndex[1] = -1;
  cmp->dd_menu_properties.focused = 0;
  cmp->dd_menu_properties.oldSelectedIndex[0] = -1;
  cmp->dd_menu_properties.oldSelectedIndex[1] = -1;
  for(int i = 1; i<10; i++){
    cmp->dd_menu_properties.selectedIndex[i] = -1;
  }


  cmp->border = 0;
  cmp->isUpdated = 3;


  return cmp;
}

DropDownEntry * newDropDownEntry(Component * parentComponent, DropDownEntry * parentEntry, char * title){
  debug("New dropDown entry");
  DropDownMenu * menu_settings = &parentComponent->dd_menu_properties;

  //Create the drop down menu entry
  DropDownEntry * entry = malloc(sizeof(DropDownEntry));
  entry->next = NULL;
  entry->child = NULL;
  entry->action = NULL;
  entry->title = NULL;
  insertString(title, &entry->title);

  //Find the last entry of the parent
  DropDownEntry * auxEntry = NULL;
  if (parentEntry == NULL){
    if (menu_settings->entry == NULL){
      menu_settings->entry = entry;
      return entry;
    }
    auxEntry = menu_settings->entry;
  }else{
    auxEntry = parentEntry->child;
  }
  while(auxEntry != NULL && auxEntry->next != NULL){
    auxEntry = auxEntry->next;
  }
  //Insert the entry
  if (auxEntry != NULL){
    auxEntry->next = entry;
  }else{
    parentEntry->child = entry;
  }
  return entry;
}

/*Creates new color based on an Hex string*/
Color *newColor(uint8_t r, uint8_t g, uint8_t b) {
  Color *retPtr = malloc(sizeof(Color));
  retPtr->r = r;
  retPtr->g = g;
  retPtr->b = b;
  return retPtr;
}

/*Function that creates a new table of strings*/
StringTable newStringTable(char *string) {
  StringTable retTable;
  if (string == NULL){
    retTable.table = NULL;
    retTable.length = 0;
  }else{
    retTable.table = malloc(sizeof(char *));
    retTable.table[0] = malloc(sizeof(char) * strlen(string) + 1);
    retTable.length = 1;
    strcpy(retTable.table[0], string);
    debug("Nueva tabla con elemento: %s", retTable.table[0]);
  }
  return retTable;
}

/*Function that creates a new table of strings*/
ComponentTable newComponentTable(Component *cmp) {
  ComponentTable retTable;
  retTable.table = malloc(sizeof(Component *));
  retTable.table[0] = cmp;
  retTable.length = 1;
  return retTable;
}

/*******************************************************************/
/********************* Utility functions **************************/
/*******************************************************************/

/*Function that adds a new string to a table of strings*/
void addStringToTable(char *string, StringTable *table) {
  char **auxTable = malloc(sizeof(char *) * (table->length + 1));
  if (table->table != NULL){
    memcpy(auxTable, table->table, table->length * sizeof(char *));
    free(table->table);
  }

  table->table = auxTable;
  table->table[table->length] = malloc(sizeof(char) * strlen(string) + 1);
  strcpy(table->table[table->length], string);
  debug("Elemento añadido a tabla en %d: %s", table->length,
        table->table[table->length]);
  table->length++;
}

void clearStringTable(StringTable * table){
  for (int i = 0; i < table->length; i++){
    if (table->table[i] != NULL){
      free(table->table[i]);
    }
  }
  free(table->table);
}


/**
 * editStringTableEntry - Edits an entry on a String Table
 *
 * @string String to be inserted
 * @entryIndex Index in the table to be changed
 * @table String Table to be updated
 */
void editStringTableEntry(char * string, int entryIndex, StringTable *table){
  //Free the current string
  free(table->table[entryIndex]);

  //Insert the new one
  table->table[entryIndex] = malloc(sizeof(char) * strlen(string) +1);
  strcpy(table->table[entryIndex], string);
}


/*Function that reserver memmory for a string and inserts it, freeing the pointer if filled*/
void insertString(char * string, char ** pointer){
  if (pointer != NULL){
    free(*pointer);
  }

  *pointer = malloc(sizeof(char) * (strlen(string)+1));
  memcpy(*pointer, string, strlen(string));
  (*pointer)[strlen(string)] = '\0';

}

/*Function that return next treeViewElement in order, not caring about height*/
TreeViewElement *getNextTreeViewElement(TreeViewElement *element,
                                        int collapsed) {
  debug("Getting next TreeViewElement of %d: %s", element, element->texts.length > 2 ? element->texts.table[2] : "");
  if (!collapsed && element->childElement != NULL)
    return element->childElement;
  else if (element->nextElement != NULL){
    debug("Next element: %d", element->nextElement);
    return element->nextElement;
  }
  else if (element->parentElement != NULL &&
           element->parentElement->nextElement != NULL)
    return element->parentElement->nextElement;
  else
    return NULL;
}

/*Function that return previous treeViewElement in order, not caring about
 * height*/
/*careAbougCollapsed: 0 assume not collapsed, 1 care about it, 2 assume
 * collapsed*/
TreeViewElement *getPrevTreeViewElement(TreeViewElement *element,
                                        int careAboutCollapsed) {
  debug("Getting prev TreeViewElement of %d", element);
  if (element->prevElement != NULL) {
    if (careAboutCollapsed == 2 ||
        (careAboutCollapsed == 1 && element->prevElement->collapsed))
      return element->prevElement;
    TreeViewElement *current = element->prevElement->childElement;
    TreeViewElement *prev = element->prevElement;
    while (current != NULL) {
      prev = current;
      current = careAboutCollapsed
                    ? getNextTreeViewElement(prev, current->collapsed)
                    : getNextTreeViewElement(prev, 0);
      if (current == element)
        break;
    }
    debug("Prev element: %d", element->nextElement);
    return prev;
  } else if (element->parentElement != NULL){
    debug("Parent element: %d", element->nextElement);
    return element->parentElement;
  }
  else
    return NULL;
}

/*Updates a string permanently*/
void updateString(char **origin, char *text) {
  if (*origin != NULL)
    free(*origin);
  *origin = malloc(strlen(text));
  strcpy(*origin, text);
}

void replaceBufferContent(char ** origin, size_t buff_len, char * text){
  memset(*origin, ' ', buff_len);
  snprintf(*origin, buff_len, "%s", text);
}

/*Function that adds a new component to a table of components*/
void addComponentToTable(Component *component, ComponentTable *table) {
  debug("Adding element to component table of size %d. cmp: %d", table->length,
        component);
  Component **auxTable = malloc(sizeof(Component *) * (table->length + 1));
  memcpy(auxTable, table->table, table->length * sizeof(Component *));
  if (table->length > 0)
    free(table->table);
  table->table = auxTable;
  table->table[table->length] = component;
  table->length++;
}

/*Function that empties a component table*/
void emptyComponentTable(ComponentTable *table) {
  debug("Emptying component table of length %d", table->length);
  if (table->length > 0) {
    debug("Freeing memory");
    free(table->table);
    debug("After freeing memory");
  }
  table->length = 0;
}

void appendToPrintBuffer(Component * component, char * string, ...){
  va_list strArgs;
  va_list strArgsCpy;
  va_start(strArgs, string);
  va_copy(strArgsCpy, strArgs);
  long appendSize = vsnprintf(NULL, 0, string, strArgsCpy);

  long neededSize = component->writtenBufferSize + appendSize+1;
  int bufferResize = 0;
  //debug("Needed size: %d", neededSize);
  while(neededSize > component->printBufferSize){
    debug("Current size: %d, Needed: %d", component->printBufferSize, neededSize);
    //debug("Increasing buffer");
    component->printBufferSize *= 2;
    bufferResize = 1;
  }

  if (bufferResize == 1){
    //char *auxBuffer = malloc(sizeof(char) * (component->printBufferSize));
    //memcpy(auxBuffer, *component->printBuffer, component->writtenBufferSize+1);
    *component->printBuffer = realloc(*component->printBuffer, component->printBufferSize);
    //free(*component->printBuffer);
    //*component->printBuffer = auxBuffer;
  }

  vsnprintf((*component->printBuffer) + component->writtenBufferSize, component->printBufferSize - component->writtenBufferSize, string, strArgs);
  //(*component->printBuffer)[neededSize] = '\n';
  component->writtenBufferSize += appendSize;
  debug("New print buffer: %s", *component->printBuffer);
  va_end(strArgs);
  //memcpy((*printBuffer) + writtenSize, string, strlen(string)+1);
}

void clearPrintBuffer(Component * component){
  *(component->printBuffer)[0] = '\0';
  component->writtenBufferSize = 0;
}

void printBuffer(Component * component){
  size_t total_length = strlen(*component->printBuffer);
  size_t offset = 0;
  while (total_length > offset){
    size_t written = fwrite(*component->printBuffer, sizeof(char), strlen(*component->printBuffer), stdout);
    if (written == 0){
      if (ferror(stdout)){
        clearerr(stdout);
        sleep_us(100);
        continue;
      }
      break;
    }
    offset += written;
  }
  //printf("%s", *component->printBuffer);
  fflush(stdout);
}

Component * getRootComponent(Component * component){
  Component * rootComponent = component;
  while (rootComponent->parent != NULL && rootComponent != rootComponent->parent){
    rootComponent = rootComponent->parent;
  }
  return rootComponent;
}

void focusBuffer(Component * rootComponent){
  //Searchs for the buffer in the stack
  debug("Focusing buffer %d", rootComponent);
  int rootPosition = -1;
  for (int i = 0; i<bufferStackLength; i++){
    if (bufferStack[i] == rootComponent){
      rootPosition = i;
      break;
    }
  }
  if (rootPosition != -1){
    //Moves the stack at front if exists
    if (rootPosition == (bufferStackLength-1)) return;

    memmove(bufferStack + rootPosition,
            bufferStack + rootPosition +1,
            bufferStackLength - rootPosition-1);

  }else{
    //Adds the stack at front if not exists
    bufferStackLength += 1;
    bufferStack = realloc(bufferStack, sizeof(Component *) * bufferStackLength);
  }

  bufferStack[bufferStackLength-1] = rootComponent;
  debug("Final buffer stack");
  for (int i = 0; i< bufferStackLength; i++){
    debug("  %d", bufferStack[i]);
  }

  focusComponent = rootComponent;

  //Do something here for forcing a draw
  if (rootComponent != bufferStack[bufferStackLength-1]){
    debug("Focus buffer forced a redraw");
    redrawBuffers = 1;
  }

}

void focusCmp(Component * cmp){
  debug("Focusing component %d", cmp);
  //Get if it descends from one of the main components
  Component * mainComponent = NULL;
  Component * mainLastComponent = NULL;
  Component * auxComponent = cmp;

  while(auxComponent != NULL && auxComponent != auxComponent->parent){
    if(auxComponent == topMenu ||
        auxComponent == objectManagerComponent ||
        auxComponent == viewport)
    {
        mainComponent = auxComponent;
        break;
    }
    auxComponent = auxComponent->parent;
  };

  auxComponent = focusComponent;
  while(auxComponent != NULL && auxComponent != auxComponent->parent){
    if(auxComponent == topMenu ||
        auxComponent == objectManagerComponent ||
        auxComponent == viewport)
    {
        mainLastComponent = auxComponent;
        break;
    }
    auxComponent = auxComponent->parent;
  }


  if (mainLastComponent != NULL){
    //It's a main component
    //Set the border color to normal
    if(mainLastComponent == topMenu){
      debug("Last cmp was TopMenu");
      topMenu->parent->borderColor = BORDER_COLOR;
      topMenu->dd_menu_properties.focused = 0;
      updateComponent(topMenu->parent, 0);
    }else if(mainLastComponent == viewport){
      debug("Last cmp was Viewport");
      viewport->parent->borderColor = BORDER_COLOR;
      updateComponent(viewport->parent, 0);
    }else{
      debug("Last cmp was ObjectManager");
      objectManagerComponent->borderColor = BORDER_COLOR;
      Component * objTreeView = objectManagerComponent->children[0]->children[0]->children[0];
      objectManagerData->lastSelectedElement = objTreeView->treeview_properties.selectedElement;
      objTreeView->treeview_properties.selectedElement = NULL;
      selectedObject = NULL;
      updateComponent(objectManagerComponent, 0);
      updateComponent(viewport, 0);
    }
  }

  if (mainComponent != NULL){
    //It's a main component
    //Set the border color to focus and the focus component
    if(mainComponent == topMenu){
      debug("New cmp is TopMenu");
      topMenu->parent->borderColor = BORDER_SELECTED;
      topMenu->dd_menu_properties.focused = 1;
      updateComponent(topMenu->parent, 0);
    }else if(mainComponent == viewport){
      debug("New cmp is Viewport");
      viewport->parent->borderColor = BORDER_SELECTED;
      updateComponent(viewport->parent, 0);
    }else{
      debug("New cmp is ObjectManager");
      objectManagerComponent->borderColor = BORDER_SELECTED;
      debug("Last selected Item: %d", objectManagerData->lastSelectedElement);
        if (objectManagerData->lastSelectedElement != NULL){
        selectedObject = objectManagerData->lastSelectedElement->data;
        selectedTreeElem = objectManagerData->lastSelectedElement;
        objectTreeView->treeview_properties.selectedElement = selectedTreeElem;
      }
      calculateHintsObjectManager();
      updateComponent(viewport, 0);
      updateComponent(objectManagerComponent, 0);
    }
    focusComponent = mainComponent;
  }else{
    focusComponent = cmp;
  }

  //if(mainComponent != NULL) focusBuffer(getRootComponent(cmp));

}

int findBufferStackIndex(Component * rootComponent){
  int rootPosition = -1;
  for (int i = 0; i<bufferStackLength; i++){
    if (bufferStack[i] == rootComponent){
      rootPosition = i;
      break;
    }
  }
  return rootPosition;
}

void deleteBufferStackComponent(Component * rootComponent){
  //Searchs for the buffer in the stack
  int rootPosition = -1;
  for (int i = 0; i<bufferStackLength; i++){
    if (bufferStack[i] == rootComponent){
      rootPosition = i;
      break;
    }
  }
  if (rootPosition == -1) return;

  //Moves the stack at front if exists
  if (rootPosition != (bufferStackLength-1)){
    memmove(bufferStack + rootPosition,
            bufferStack + rootPosition +1,
            bufferStackLength - rootPosition-1);
  }

  bufferStackLength--;
  bufferStack = realloc(bufferStack, bufferStackLength*sizeof(Component *));


  //if (rootPosition == 0){
  //  focusComponent = bufferStack[0];
  //}

  if (rootComponent != &parentComponent){
    deleteComponent(rootComponent); 
  }
  redrawBuffers = 1;

}

void deleteComponent(Component * component){
  //Clear the print buffer
  //clearPrintBuffer(component);
  free(*(component->printBuffer));
  free(component->printBuffer);
  if (component->extraData != NULL){
    free(component->extraData);
  }

  //Free hints
  if (component->actionHint != NULL){
      free(component->actionHint);
  }
  if (component->modeHint != NULL){
      free(component->modeHint);
  }

  //Per object type free
  //container_t, viewport_t, tabview_t, text_t, treeview_t, settings_t
  debug("Deleting component");
  switch(component->component_type){
    case container_t:
      break;
    case viewport_t:
      debug("Deleting data from viewport");
      ViewportSettings * viewport_settings = component->viewport_properties.vp_settings;
      if (viewport_settings->pixel_data_buffer != NULL &&
        *(viewport_settings->pixel_data_buffer) != NULL){
        free(*(viewport_settings->pixel_data_buffer));
      }
      if (viewport_settings->gpu_frame_buffer != NULL &&
          *(viewport_settings->gpu_frame_buffer) != NULL){
        free(*(viewport_settings->gpu_frame_buffer));
      }
      free(viewport_settings->pixel_data_buffer);
      free(viewport_settings->gpu_frame_buffer);

      // Also clear objets
      ObjectListNode * current = viewport_settings->scene_objects;
      ObjectListNode * next = NULL;
      while(current != NULL){
        next = current->next;
        if(current->object.tipo == Malla){
          free(current->object.p_malla);
        }
        if (current->object.material != NULL){
          free(current->object.material);
        }
        free(current);
        current = next;
      }

      //Clear viewport window
      //free(viewport_settings->window);
      free(component->viewport_properties.vp_settings);
      
      break;
    case tabview_t:
      clearStringTable(&(component->tabview_properties.tabTitles));
      break;

    case text_t:
      if (component->text_properties.content != NULL){
        debug("Clearing text component: %s", component->text_properties.content);
        free(component->text_properties.content);
      }
      break;

    case treeview_t:
      clearTreeViewElements(component);
      free(component->treeview_properties.colors);
      break;

    case settings_t:
      debug("Deleting settings component");
      SettingsElement * settingElement = component->settings_properties.child;
      while (settingElement != NULL){
        if (settingElement->previousElement!=NULL){
          free(settingElement->previousElement);
          settingElement->previousElement = NULL;
        }
        //Free text component
        if (settingElement->textComponent != NULL){
          deleteComponent(settingElement->textComponent);
        }
        switch(settingElement->fieldType){
          case line_text_s:
            debug("Freeing text content %s", settingElement->line_text_data.textContent);
            free(settingElement->line_text_data.textContent);
            settingElement->line_text_data.textContent = NULL;
            debug("%d", settingElement->line_text_data.textContent);
            break;
          case list_s:
            if(settingElement->list_data.hintMessage != NULL){
              free(settingElement->list_data.hintMessage);
            }
            clearStringTable(&settingElement->list_data.entries);
            break;
          default:
            break;
        }

        if (settingElement->nextElement != NULL){
          settingElement = settingElement->nextElement;
          free(settingElement->previousElement);
          settingElement->previousElement = NULL;
        }else{
          free(settingElement);
          break;
        }
      }
      free(component->settings_properties.colors);
  }

  //Remove the children
  for (int i = 0; i<component->childCount; i++){
    deleteComponent(component->children[i]);
  }

  if (component->children != NULL){
    free(component->children);
  }

  //Remove the actual component
  free(component);
}

void clearTreeViewElements(Component * treeView){
  debug("Clearing tree view elements");
  //Iterate over every tree view element
  TreeViewElement * auxElem;
  TreeViewElement * treeElem = treeView->treeview_properties.child;
  while (treeElem != NULL){
    //Free string table
    clearStringTable(&treeElem->texts);
    //Free the text component
    deleteComponent(treeElem->textComponent);

    if (treeElem->data != NULL){
      free(treeElem->data);
      treeElem->data = NULL;
    }


    auxElem = treeElem;
    treeElem = treeElem->nextElement;
    free(auxElem);
  }

  treeView->treeview_properties.child = NULL;
}

/**
 * @brief Scans all files in a directory
 *
 * @param path Path to folder
 * @param filter Regexp string filtering the files to show
 * @param includeFolders Scan for folders too
 * @param count pointer to returned count of elements
 * @return Returns a list of string with each element. Folders start with _F_
 * 
 */
// ISO C compliant replacement for POSIX strdup
static char *duplicate_string(const char *src) {
    if (!src) return NULL;
    size_t len = strlen(src) + 1;
    char *dest = malloc(len);
    if (dest) {
        memcpy(dest, src, len);
    }
    return dest;
}

// Helper to free all memory allocated for scan results
void free_scan_results(FileEntry *results, size_t count) {
    if (!results) return;
    for (size_t i = 0; i < count; i++) {
        free(results[i].path);
        free(results[i].local_path);
    }
    free(results);
}

/**
 * Scans a directory and returns a dynamically allocated array of matching paths.
 * Returns NULL on error or if no matches are found.
 * Caller is responsible for calling free_scan_results() on the returned pointer.
 */
FileEntry * scan_directory(const char *folder_path, const char *regex_filter, bool include_dirs, size_t *out_count) {
  DIR *dir = NULL;
  struct dirent *entry = NULL;
  regex_t regex;
  bool useRegex = false;
  char real_path[1024];

  sprintf(real_path, "%s", folder_path);
  size_t folder_path_len = strlen(folder_path);
  if (folder_path[0] == '~'){
    const char *home = getenv("HOME");
    if (!home){
      home = getenv("USERPROFILE");
    }
    if (home){
      sprintf(real_path, "%s%s", home, folder_path+1);
    }
  }
  if (folder_path[folder_path_len-1] == '.' &&
      folder_path[folder_path_len-2] == '.') {
    //Navigate to previous directory
    //Remove last /whatever/..
    folder_path_len = strlen(real_path);
    int slash_counter = 0;
    size_t correct_size = -1;
    for (int i = folder_path_len; i>=0; i--){
      if (slash_counter >= 2){
        correct_size = i;
        break;
      }
      if(real_path[i] == '/'){
        slash_counter++;
      }
    }

    if (correct_size == -1){
      real_path[0] = '/';
      real_path[1] = '\0';
    }else{
      real_path[correct_size+1] = '\0';
    }
  
  }

  debug("Scanning directory: %s", real_path);

  if(regex_filter != NULL && regex_filter[0] != '\0'){
    useRegex = true;
  }
  debug("Using regex: %d", useRegex);
  
  if (!out_count) return NULL;
  *out_count = 0;

  if (useRegex && regcomp(&regex, regex_filter, REG_EXTENDED | REG_NOSUB) != 0) {
      debug("Could not compile regex: %s\n", regex_filter);
      return NULL;
  }

  dir = opendir(real_path);
  if (!dir) {
      debug("Unable to open directory");
      if (useRegex) regfree(&regex);
      return NULL;
  }

  size_t capacity = 10;
  FileEntry *results = malloc(capacity * sizeof(FileEntry));
  if (!results) {
      closedir(dir);
      if (useRegex) regfree(&regex);
      return NULL;
  }

  while ((entry = readdir(dir)) != NULL) {
      if (strcmp(entry->d_name, ".") == 0) {
        continue;
      }

      char full_path[1024];
      char local_path[1024];
      snprintf(local_path, sizeof(full_path), "%s", entry->d_name);
      if (strcmp(real_path, "/") == 0){
        snprintf(full_path, sizeof(full_path), "/%s", entry->d_name);
      }else{
        snprintf(full_path, sizeof(full_path), "%s/%s", real_path, entry->d_name);
      }
      debug("Item found %s", full_path);

      struct stat path_stat;
      if (stat(full_path, &path_stat) != 0) {
        continue;
      }

      bool is_dir = S_ISDIR(path_stat.st_mode);
      if (is_dir && !include_dirs) {
        continue;
      }

      bool isMatch = true;
      if (useRegex){
        isMatch = regexec(&regex, entry->d_name, 0, NULL, 0) == 0;
      }
      debug("Before is match");
      if (isMatch){
        debug("Item matched %s", full_path);
        // Reallocate memory if dynamic array is full
        if (*out_count >= capacity) {
            size_t new_capacity = capacity * 2;
            FileEntry *temp = realloc(results, new_capacity * sizeof(FileEntry));
            if (!temp) {
                // Cleanup existing memory on allocation failure
                free_scan_results(results, *out_count);
                *out_count = 0;
                closedir(dir);
                if (useRegex) regfree(&regex);
                return NULL;
            }
            results = temp;
            capacity = new_capacity;
        }

        // Duplicate the string safely
        char *local_path_copy = duplicate_string(local_path);
        char *path_copy = duplicate_string(full_path);
        if (!path_copy || !local_path_copy) {
            // Cleanup existing memory if string duplication fails
            free_scan_results(results, *out_count);
            *out_count = 0;
            closedir(dir);
            if (useRegex) regfree(&regex);
            return NULL;
        }

        results[*out_count].path = path_copy;
        results[*out_count].local_path = local_path_copy;
        results[*out_count].is_folder = is_dir;
        (*out_count)++;
      }
  }

  closedir(dir);
  if (useRegex) regfree(&regex);

  // Shrink array to exact fit if elements were found
  if (*out_count > 0 && *out_count < capacity) {
      FileEntry *shrunk = realloc(results, (*out_count) * sizeof(FileEntry));
      if (shrunk) {
          results = shrunk;
      }
  } else if (*out_count == 0) {
      free(results);
      results = NULL;
  }

  return results;
}

int isFolder(char * path){
    struct stat path_stat;
    if (stat(path, &path_stat) != 0) {
      return false;
    }

    bool is_dir = S_ISDIR(path_stat.st_mode);
    return is_dir;
}

int getStringColumnWidth(char * string){
  wchar_t * wstr = malloc(sizeof(wchar_t)*strlen(string));
  mbstowcs(wstr, string, strlen(string));

  // Get true visual column width
  int columns = wcswidth(wstr, strlen(string));
  free(wstr);

  debug("Width %d for string \"%s\"", columns, string); 
  return columns;
}

size_t getStringColumnIndex(char * str, int target_col){
    if (str == NULL || target_col <= 0) {
        return 0;
    }

    // Enable locale for proper UTF-8 multi-byte decoding
    setlocale(LC_ALL, "");

    mbstate_t state;
    memset(&state, 0, sizeof(state));

    const char *ptr = str;
    size_t bytes_left = strlen(str);
    int current_col = 0;
    wchar_t wc;

    while (bytes_left > 0) {
        size_t bytes_consumed = mbrtowc(&wc, ptr, bytes_left, &state);

        // Break on invalid UTF-8 sequences or null terminator
        if (bytes_consumed == (size_t)-1 || bytes_consumed == (size_t)-2 || bytes_consumed == 0) {
            break;
        }

        // Get visual column width (0 for control chars, 1 for normal, 2 for wide/emoji)
        int char_width = wcwidth(wc);
        if (char_width < 0) {
            char_width = 0;
        }

        // Check if advancing this character reaches or passes our target column
        if (current_col + char_width > target_col) {
            return (size_t)(ptr - str);
        }

        current_col += char_width;
        ptr += bytes_consumed;
        bytes_left -= bytes_consumed;
    }

    // Target column is beyond the end of the string; return the index of the null-terminator
    return (size_t)(ptr - str);
}

void sleep_us(long microseconds) {
    struct timespec ts;
    ts.tv_sec = microseconds / 1000000;
    ts.tv_nsec = (microseconds % 1000000) * 1000;
    nanosleep(&ts, NULL);
}
