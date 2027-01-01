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
#include "../include/tuiHandler.h"
#include "../include/project_saver.h"

/***************************************/
/*        Data structures              */
/***************************************/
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

typedef struct {
  char * local_path;
  char * path;
  bool is_folder;
} FileEntry;

typedef struct SelectPathWindowData{
  int currentState; // 0 idle, 1 url, 2 viewport
  char * lastBaseUri;
  char * lastFullUrl;
  char * lastFileName;
  void (*onClose)(struct SelectPathWindowData * data, int isClosed);
  SettingsElement * pathInput;
  Component * pathInputCmp;
  Component * componentToRefocus;
} SelectPathWindowData;

typedef struct {
  int currentState; // 0 idle, 1 url, 2 viewport
  char * lastUri;
} ImportStlWindowData;

typedef struct {
  int currentState; // 0 idle, 1 url
  int isSave;
  char * lastUri;
  char * fileName;
  char * savedPath;
} SaveOpenFileWindowData;

typedef struct{
  int res_x;
  int res_y;
  char * savePath;
} RenderSettingsWindowData;

enum RenderSettingId {rs_res_x, rs_res_y, rs_render_path};


/***************************************/
/*        Function declaration         */
/***************************************/
void initUI();
void initRenderSettings();
int calculateHintMessages(Component * component, StringTable * modeHint, StringTable * actionHint, int alreadyFound);
int handleInput();

void handleInputNoFocus(char keypress);
int defaultTreeViewInputHandler(Component *component, char keypress);
int handleTreeViewInput(Component *component, char keypress);
int handleSettingInput(Component *component, char keypress);
int handleSettingsNumberFieldKeypress(Component * component, char keypress);
int handleSettingsLineTextKeypress(Component * component, char keypress);
int handleSettingsListKeypress(Component * component, char keypress);
void handleObjectPropertiesUpdate(int position, SettingsElement * settingElement);
int handleDropDownInput(Component *component, char keypress);
int handleSelectPathInput(Component * rootComponent, char keypress);
void handleSettingPathOnClose(SelectPathWindowData * data, int closed);

void closeProgram();

void loadNewObject(char * uri, int format);
void rotateObject(Object * object, vec3 axis, float angle);
void createAxis(Viewport * viewport);
void updateAxis();
FileEntry * scan_directory(const char *folder_path, const char *regex_filter, bool include_dirs, size_t *out_count);
void free_scan_results(FileEntry *results, size_t count);
int isFolder(char * path);

void showImportSTLWindow();
void showSaveOpenProjectWindow(int open);
void scanAndFillDirectoryTreeView(char * path, Component * treeView);
void showRenderSettingsWindow();
SelectPathWindowData * showSelectPathWindow(char * title, char * defaultName, int isFolder, void (*onClose)(SelectPathWindowData * data, int closed));
void saveRenderSettingsFromWindow(Component * renderWindow);
void fillRenderSettingsWindow(Component * renderWindow);
void showRenderWindow();

int handleObjectManajerKeyPress(Component *component, char keypress);
void handleSelectedObjectAction(char keypress, float scaler);
int handleViewportInput(Component * component, char keypress);
void calculateHintsObjectManager();
void calculateHintSettingsWidget(Component * settingsComponent);
void calculateCommnandHintViewport();
void focusCmp(Component * cmp);
int handleImportSTLInput(Component * rootComponent, char keypress);
int handleRenderSettingsInput(Component * rootComponent, char keypress);
void updateUrlInputFromTreeview(Component * treeView, SettingsElement * urlInput);
int handleSaveFileInput(Component * rootComponent, char keypress);

void importSTLAction(DropDownEntry * ddEntry);
void saveFileAction(DropDownEntry * ddEntry);
void saveAsFileAction(DropDownEntry * ddEntry);
void openFileAction(DropDownEntry * ddEntry);
void renderSettingsAction(DropDownEntry * ddEntry);
void renderAction(DropDownEntry * ddEntry);

void load_scene(char * url);
void save_scene(char * url);
void addObjectToScene(char * objName, Object * object);

/***************************************/
/*        Variable declaration         */
/***************************************/
Component *focusComponent;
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
Component * importSTLWindow = NULL;
Component * renderWindow = NULL;
Component * saveOpenFileWindow = NULL;
Component * selectPathWindow = NULL;
Component * renderSettingsWindow = NULL;
RenderSettingsWindowData currentRenderSettings = {0};


/***************************************/
/*        Main loop                    */
/***************************************/
int main(int argc, char ** argv) {
  DEBUG = 0;
  int firstLoad = 1;
  initUI();
  initTUI();
  initRenderSettings();

  //Init render settings = 
  while (1) {
    if (handleInput())
      break;
    updateAxis();

    if (cmpsToUpdate.length > 0){
      //Only update hints when parent component buffer updated
      for (int i = 0; i < cmpsToUpdate.length; i++){
        if (getRootComponent(cmpsToUpdate.table[i]) == &parentComponent){
          calculateHintMessages(NULL, NULL, NULL, 0);
          break;
        }
      }
    }
    drawUI();
    sleep_us(5*1000);
    // getchar();
    // int aux = 0/0;
    // vp_render_viewport(&viewport);
    if( firstLoad == 1){
      firstLoad = 0;
      //Process the cli argumentschar *project_path = NULL;
      if (argc > 1) {
          char *full_path = realpath(argv[1], NULL);
          debug("Trying to open %s. Full path: %s", argv[1], full_path);
          if (full_path) {
              //Load the scene
              load_scene(full_path);
              free(full_path);
          }
      }

    }
  }
}

/***************************************/
/*          Handler deffinitions       */
/***************************************/
/*Handler deffinition*/
int handleObjectPropertiesKeyPress(Component * component, char keypress){
  if (component->isVisible == 0){
    return 0;
  }

  int returnValue = handleSettingInput(component, keypress);
  switch(keypress){
    case '\n':
    case 27:
      component->isVisible = 0;
      component->parent->children[0]->isVisible = 1;
      updateComponent(component->parent, 0);
      break;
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
      calculateHintsObjectManager();
      break;
    case 'n':
      //New object
      //loadNewObject("../assets/teapot.stl", 0);
      showImportSTLWindow();
      updateThisCMP = 0;
      calculateHintsObjectManager();
      break;
    case 't':
      objectManagerData->movementMode = 1;
      updateComponent(viewport, 0);
      calculateHintsObjectManager();
      break;
    case 'q':
      objectManagerData->movementMode = 3;
      updateComponent(viewport, 0);
      calculateHintsObjectManager();
      break;
    case 'f':
      //if (objectManagerData->movementMode == 3)
      //  objectManagerData->uniformScaling = !objectManagerData->uniformScaling;
      break;
    case '+':
      objectManagerData->scaler *= 10;
      updateComponent(component, 0);
      calculateHintsObjectManager();
      break;
    case '-':
      objectManagerData->scaler *= 0.1;
      updateComponent(component, 0);
      calculateHintsObjectManager();
      break;
    case 'g':
      objectManagerData->global = !objectManagerData->global;
      calculateHintsObjectManager();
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

int handleSelectPathInput(Component * rootComponent, char keypress){
  debug("Handling keypress on ImportSTL. Input: %c", keypress);
  int keyHandled = 1;
  Component * actualFloatingWindow = rootComponent->children[0];
  Component * urlBox = actualFloatingWindow->children[0];
  Component * urlInput = urlBox->children[1];
  SettingsElement * urlElement = urlInput->settings_properties.child;
  Component * treeView = actualFloatingWindow->children[1]->children[0];
  Component * commandHint = actualFloatingWindow->children[2]->children[0];

  SelectPathWindowData * extraData = rootComponent->extraData;
  
  // Try to handle with children
  int old_state = extraData->currentState;

  //Otherwise handle it here
  char * pathToScan;
  char fullURL[urlInput->settings_properties.child->line_text_data.maxTextSize];
  char fileName[urlElement->line_text_data.maxTextSize];
  if(((SelectPathWindowData *) selectPathWindow->extraData)->lastFileName == NULL){
    strcpy(fileName, "");
  }else{
    strcpy(fileName, ((SelectPathWindowData *) selectPathWindow->extraData)->lastFileName);
  }

  switch(extraData->currentState){
    case 0:
      // Treeview Movement
      switch(keypress){
        case 'i':
          extraData->currentState = 1;
          insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastFullUrl);
          urlInput->settings_properties.editing = 1;
          break;
        case '\n':
          pathToScan = urlInput->settings_properties.focusElement->line_text_data.textContent;
          debug("Path to scan %s", pathToScan);
          selectPathWindow->isVisible = 0;
          //Call the close handler
          insertString(pathToScan, &extraData->lastFullUrl);
          extraData->onClose(extraData, 0);
          //Execute the callback
          return 1;
          break;
        case 27:
          //Exit component
          //focusBuffer(&parentComponent);
          //focusCmp(topMenu);
          selectPathWindow->isVisible = 0;
          //Call the close handler
          extraData->onClose(extraData, 1);
          focusBuffer(&parentComponent);
          return 1;
          break;
        case 'j':
        case 'k':
          keyHandled = defaultTreeViewInputHandler(treeView, keypress);
          break;
        case 'h':
          scanAndFillDirectoryTreeView(treeView->treeview_properties.child->data, treeView);
          updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);
          insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastBaseUri);
          strcpy(fullURL, urlInput->settings_properties.focusElement->line_text_data.textContent);
          strcat(fullURL, fileName);

          if(urlElement->line_text_data.textContent != NULL){
            free(urlElement->line_text_data.textContent);
          }
          urlElement->line_text_data.textContent = calloc(sizeof(char)*(urlElement->line_text_data.maxTextSize+1), sizeof(char));
          urlElement->line_text_data.textContent[urlElement->line_text_data.maxTextSize] = '\0';
          strncpy(urlElement->line_text_data.textContent,
              fullURL,
              strlen(fullURL));
          urlElement->line_text_data.textContent[strlen(urlElement->line_text_data.textContent)] = '\0';
          urlElement->line_text_data.cursorPosition = strlen(fullURL);
          insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastFullUrl);

          updateComponent(urlInput, 0);
          break;
        case 'l':
          pathToScan = ((char *) (treeView->treeview_properties.selectedElement->data));
          debug("Path to scan %s", pathToScan);
          if (isFolder(pathToScan)){
            scanAndFillDirectoryTreeView(pathToScan, treeView);
            updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);
            insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastBaseUri);
            strcpy(fullURL, urlInput->settings_properties.focusElement->line_text_data.textContent);
            strcat(fullURL, "/");
            strcat(fullURL, fileName);
            if(urlElement->line_text_data.textContent != NULL){
              free(urlElement->line_text_data.textContent);
            }
            urlElement->line_text_data.textContent = calloc(sizeof(char)*(urlElement->line_text_data.maxTextSize+1), sizeof(char));
            urlElement->line_text_data.textContent[urlElement->line_text_data.maxTextSize] = '\0';
            strncpy(urlElement->line_text_data.textContent,
                fullURL,
                strlen(fullURL));
            urlElement->line_text_data.textContent[strlen(urlElement->line_text_data.textContent)] = '\0';
            urlElement->line_text_data.cursorPosition = strlen(fullURL);
            insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastFullUrl);
            debug("Full URL: %s", fullURL);
          }
          updateComponent(urlInput, 0);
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
            }else{
              //Get the name and update it
              int auxBuffLen = strlen(urlToScan);
              char auxBuffer[auxBuffLen];
              for(int i = auxBuffLen-1; i>=0; i--){
                if (urlToScan[i] == '/'){
                  auxBuffer[auxBuffLen-i] = '\0';
                  break;
                }
                auxBuffer[auxBuffLen-i] = urlToScan[i];
              }
              int nameLen = strlen(auxBuffer);
              for (int i = nameLen-1; i>=0; i--){
                fileName[nameLen-i] = auxBuffer[i];
              }
              fileName[nameLen] = '\0';
              insertString(fileName, &((SaveOpenFileWindowData *) selectPathWindow->extraData)->fileName);
              //strcpy(((SaveOpenFileWindowData *) selectPathWindow->extraData)->fileName, fileName);
            }
          }
        }else{
          insertString(extraData->lastFullUrl, &urlInput->settings_properties.child->line_text_data.textContent);
          int urlLength = strlen(urlInput->settings_properties.child->line_text_data.textContent);
          urlInput->settings_properties.child->line_text_data.cursorPosition = urlLength;
        }
      }else{
        keyHandled = urlInput->onKeyPress(urlInput, keypress);
      }
      break;
  }
  int isSave = ((SaveOpenFileWindowData *) selectPathWindow->extraData)->isSave;

  switch(extraData->currentState){
    case 0:
      urlBox->borderColor = BORDER_COLOR;
      treeView->parent->borderColor = BORDER_SELECTED;
      insertString("hjkl) Navigate tree  \u21B5) Select  i) Edit URL   ESC) Cancel", &(commandHint->text_properties.content));
      break;
    case 1:
      urlBox->borderColor = BORDER_SELECTED;
      treeView->parent->borderColor = BORDER_COLOR;
      insertString("ESC) Exit insertion  \u21B5) Confirm insertion", &(commandHint->text_properties.content));
      break;
  }

  Component * stateCmpMap[] = {treeView->parent, urlBox};
  updateComponent(stateCmpMap[old_state], 0);
  updateComponent(stateCmpMap[extraData->currentState], 0);
  if(old_state != extraData->currentState)
    updateComponent(commandHint->parent, 0);

  return keyHandled;
}

int handleSaveFileInput(Component * rootComponent, char keypress){
  debug("Handling keypress on load saved scene. Input: %c", keypress);
  int keyHandled = 1;
  Component * actualFloatingWindow = rootComponent->children[0];
  Component * urlBox = actualFloatingWindow->children[0];
  Component * urlInput = urlBox->children[1];
  SettingsElement * urlElement = urlInput->settings_properties.child;
  Component * treeView = actualFloatingWindow->children[1]->children[0];
  Component * commandHint = actualFloatingWindow->children[2]->children[0];

  SaveOpenFileWindowData * extraData = rootComponent->extraData;
  
  // Try to handle with children
  int old_state = extraData->currentState;

  //Otherwise handle it here
  char * pathToScan;
  char fullURL[urlInput->settings_properties.child->line_text_data.maxTextSize];
  char fileName[urlElement->line_text_data.maxTextSize];
  if(((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->fileName == NULL){
    strcpy(fileName, "project.tr");
  }else{
    strcpy(fileName, ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->fileName);
  }

  switch(extraData->currentState){
    case 0:
      // Treeview Movement
      switch(keypress){
        case 'i':
          extraData->currentState = 1;
          insertString(urlInput->settings_properties.child->line_text_data.textContent, &extraData->lastUri);
          urlInput->settings_properties.editing = 1;
          //strcpy("Hello there :D", urlInput->settings_properties.focusElement->line_text_data.textContent);
          break;
        case '\n':
          pathToScan = urlInput->settings_properties.focusElement->line_text_data.textContent;
          debug("Path to scan %s", pathToScan);
          int isSave = ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->isSave;
          if (isSave){
            save_scene(pathToScan);
            char * savePath = ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->savedPath;
            if(savePath != NULL){
              free(savePath);
            }
            savePath = malloc((strlen(pathToScan)+1)*sizeof(char));
            strcpy(savePath, pathToScan);
            ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->savedPath = savePath;

          }else{
            pathToScan = ((char *) (treeView->treeview_properties.selectedElement->data));
            if(!isFolder(pathToScan)){
              load_scene(pathToScan);
              char * savePath = ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->savedPath;
              if(savePath != NULL){
                free(savePath);
              }
              savePath = malloc((strlen(pathToScan)+1)*sizeof(char));
              strcpy(savePath, pathToScan);
              ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->savedPath = savePath;

            }
          }
          focusCmp(objectManagerComponent);
          //deleteBufferStackComponent(saveOpenFileWindow);
          //saveOpenFileWindow = NULL;
          saveOpenFileWindow->isVisible = 0;
          focusBuffer(&parentComponent);
          //focusComponent = objectManagerComponent;
          return 1;
          break;
        case 27:
          //Exit component
          //focusBuffer(&parentComponent);
          focusCmp(topMenu);
          //deleteBufferStackComponent(saveOpenFileWindow);
          //focusComponent = objectManagerComponent;
          //saveOpenFileWindow = NULL;
          saveOpenFileWindow->isVisible = 0;
          focusBuffer(&parentComponent);
          return 1;
          break;
        case 'j':
        case 'k':
          keyHandled = defaultTreeViewInputHandler(treeView, keypress);
          break;
        case 'h':
          scanAndFillDirectoryTreeView(treeView->treeview_properties.child->data, treeView);
          updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);
          strcpy(fullURL, urlInput->settings_properties.focusElement->line_text_data.textContent);
          strcat(fullURL, fileName);

          if(urlElement->line_text_data.textContent != NULL){
            free(urlElement->line_text_data.textContent);
          }
          urlElement->line_text_data.textContent = calloc(sizeof(char)*(urlElement->line_text_data.maxTextSize+1), sizeof(char));
          urlElement->line_text_data.textContent[urlElement->line_text_data.maxTextSize] = '\0';
          strncpy(urlElement->line_text_data.textContent,
              fullURL,
              strlen(fullURL));
          urlElement->line_text_data.textContent[strlen(urlElement->line_text_data.textContent)] = '\0';
          urlElement->line_text_data.cursorPosition = strlen(fullURL);

          updateComponent(urlInput, 0);
          break;
        case 'l':
          pathToScan = ((char *) (treeView->treeview_properties.selectedElement->data));
          debug("Path to scan %s", pathToScan);
          if (isFolder(pathToScan)){
            scanAndFillDirectoryTreeView(pathToScan, treeView);
            updateUrlInputFromTreeview(treeView, urlInput->settings_properties.focusElement);
            strcpy(fullURL, urlInput->settings_properties.focusElement->line_text_data.textContent);
            strcat(fullURL, "/");
            strcat(fullURL, fileName);
            if(urlElement->line_text_data.textContent != NULL){
              free(urlElement->line_text_data.textContent);
            }
            urlElement->line_text_data.textContent = calloc(sizeof(char)*(urlElement->line_text_data.maxTextSize+1), sizeof(char));
            urlElement->line_text_data.textContent[urlElement->line_text_data.maxTextSize] = '\0';
            strncpy(urlElement->line_text_data.textContent,
                fullURL,
                strlen(fullURL));
            urlElement->line_text_data.textContent[strlen(urlElement->line_text_data.textContent)] = '\0';
            urlElement->line_text_data.cursorPosition = strlen(fullURL);
            debug("Full URL: %s", fullURL);
          }
          updateComponent(urlInput, 0);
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
            }else{
              //Get the name and update it
              int auxBuffLen = strlen(urlToScan);
              char auxBuffer[auxBuffLen];
              for(int i = auxBuffLen-1; i>=0; i--){
                if (urlToScan[i] == '/'){
                  auxBuffer[auxBuffLen-i] = '\0';
                  break;
                }
                auxBuffer[auxBuffLen-i] = urlToScan[i];
              }
              int nameLen = strlen(auxBuffer);
              for (int i = nameLen-1; i>=0; i--){
                fileName[nameLen-i] = auxBuffer[i];
              }
              fileName[nameLen] = '\0';
              insertString(fileName, &((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->fileName);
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
  }
  int isSave = ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->isSave;

  switch(extraData->currentState){
    case 0:
      urlBox->borderColor = BORDER_COLOR;
      treeView->parent->borderColor = BORDER_SELECTED;
      insertString("hjkl) Navigate tree  \u21B5) Select  i) Edit URL   ESC) Cancel", &(commandHint->text_properties.content));
      break;
    case 1:
      urlBox->borderColor = BORDER_SELECTED;
      treeView->parent->borderColor = BORDER_COLOR;
      insertString("ESC) Exit insertion  \u21B5) Confirm insertion", &(commandHint->text_properties.content));
      break;
  }

  Component * stateCmpMap[] = {treeView->parent, urlBox};
  updateComponent(stateCmpMap[old_state], 0);
  updateComponent(stateCmpMap[extraData->currentState], 0);
  if(old_state != extraData->currentState)
    updateComponent(commandHint->parent, 0);

  return keyHandled;
}

int handleRenderWindowInput(Component * rootComponent, char keypress){
  debug("Handling keypress on Render Window. Input: %c", keypress);
  int keyHandled = 1;
  int offsetMultiplier = 10;
  float zoomMultiplier = 2;
  Component * actualFloatingWindow = rootComponent->children[0];
  Component * commandHint = actualFloatingWindow->children[2]->children[0];
  Component * viewportWindow = actualFloatingWindow->children[1]->children[0];

  int y_offset = viewportWindow->viewport_properties.vp_settings->y_offset;
  int x_offset = viewportWindow->viewport_properties.vp_settings->x_offset;
  float zoom = viewportWindow->viewport_properties.vp_settings->zoom;
  int width = viewportWindow->viewport_properties.vp_settings->screen_width/2;
  int height = viewportWindow->viewport_properties.vp_settings->screen_height/2;
  switch(keypress){
    case '\n': 
      break;
    case 27:
      //Close the window
      focusCmp(topMenu);
      renderWindow->isVisible = 0;
      focusBuffer(&parentComponent);
      break;
    case 'h':
      viewportWindow->viewport_properties.vp_settings->x_offset-=offsetMultiplier;
      updateComponent(viewportWindow, 0);
      break;
    case 'l':
      viewportWindow->viewport_properties.vp_settings->x_offset+=offsetMultiplier;
      updateComponent(viewportWindow, 0);
      break;
    case 'j':
      viewportWindow->viewport_properties.vp_settings->y_offset+=offsetMultiplier;
      updateComponent(viewportWindow, 0);
      break;
    case 'k':
      viewportWindow->viewport_properties.vp_settings->y_offset-=offsetMultiplier;
      updateComponent(viewportWindow, 0);
      break;
    case 'i':
      viewportWindow->viewport_properties.vp_settings->zoom*=zoomMultiplier;
      x_offset = (x_offset + width)*zoomMultiplier - width;
      y_offset = (y_offset + height)*zoomMultiplier - height;
      viewportWindow->viewport_properties.vp_settings->x_offset = x_offset;
      viewportWindow->viewport_properties.vp_settings->y_offset = y_offset;
      updateComponent(viewportWindow, 0);
      break;
    case 'o':
      viewportWindow->viewport_properties.vp_settings->zoom/=zoomMultiplier;
      x_offset = (x_offset + width)/zoomMultiplier - width;
      y_offset = (y_offset + height)/zoomMultiplier - height;
      viewportWindow->viewport_properties.vp_settings->x_offset = x_offset;
      viewportWindow->viewport_properties.vp_settings->y_offset = y_offset;
      updateComponent(viewportWindow, 0);
      break;
      

    default:
      break;
  }
  return keyHandled;
}


int handleRenderSettingsInput(Component * rootComponent, char keypress){
  debug("Handling keypress on RenderSettings. Input: %c", keypress);
  int keyHandled = 1;
  Component * actualFloatingWindow = rootComponent->children[0];
  Component * tabView = actualFloatingWindow->children[0];
  Component * settingsCmp = tabView->children[tabView->tabview_properties.selectedTab];
  Component * commandHint = actualFloatingWindow->children[1]->children[0];
  SettingsElement * focusSettingElement = settingsCmp->settings_properties.focusElement;
  int wasEditing = settingsCmp->settings_properties.editing;

  switch(keypress){
    case '\n': 
      if (focusSettingElement->extraData != NULL && *(enum RenderSettingId *) focusSettingElement->extraData == rs_render_path){
        //Element is a path
        SelectPathWindowData * pathData = showSelectPathWindow(focusSettingElement->title, "render.png", 0, handleSettingPathOnClose);
        pathData->pathInput = focusSettingElement;
        pathData->pathInputCmp = settingsCmp;
        pathData->componentToRefocus = rootComponent;
        break;
      }
    default:
      //Delegate to setting component
      keyHandled = handleSettingInput(settingsCmp, keypress);
      if (!keyHandled){
        //If no settings involved, handle tab change or esc
        switch(keypress){
          case 27:
            //Save all settings
            saveRenderSettingsFromWindow(rootComponent);

            //Close the window
            focusCmp(topMenu);
            renderSettingsWindow->isVisible = 0;
            focusBuffer(&parentComponent);
            break;

          case 3:
            tabView->tabview_properties.selectedTab++;
            if (tabView->tabview_properties.selectedTab > (tabView->tabview_properties.tabCount-1)){
              tabView->tabview_properties.selectedTab--;
              break;
            }
            updateComponent(tabView, 0);
            break;
          case 1:
            tabView->tabview_properties.selectedTab--;
            if (tabView->tabview_properties.selectedTab < 0){
              tabView->tabview_properties.selectedTab++;
              break;
            }
            updateComponent(tabView, 0);
            break;
        }
      }else{
        //Update hint when just editing or just exited editing
        if (keypress == '\n' && wasEditing == 0){
          // Just entered editing
          char * prevActionHint = NULL;
          if (settingsCmp->actionHint != NULL)
            prevActionHint = strdup(settingsCmp->actionHint);

          calculateHintSettingsWidget(settingsCmp);
          insertString(settingsCmp->actionHint, &(commandHint->text_properties.content));
          settingsCmp->actionHint = prevActionHint;
        }else if(keypress == 27 && wasEditing == 1){
          // Just exited editing
          insertString("jk) Navigate settings  \u21B5) Edit   ESC) Cancel", &(commandHint->text_properties.content));
        }
      }
      break;
  }
  return keyHandled;
}

void handleSettingPathOnClose(SelectPathWindowData * data, int closed){
  SettingsElement * pathInputElement = data->pathInput;
  Component * pathInputComponent = data->pathInputCmp;

  focusCmp(data->componentToRefocus);
  focusBuffer(getRootComponent(data->componentToRefocus));

  if(closed == 0){
    pathInputElement->line_text_data.textContent = data->lastFullUrl;
    updateComponent(pathInputComponent, 0);
  }
}

void saveRenderSettingsFromWindow(Component * renderWindow){
  Component * actualFloatingWindow = renderWindow->children[0];
  Component * tabView = actualFloatingWindow->children[0];
  Component * settingsCmp = tabView->children[tabView->tabview_properties.selectedTab];

  //Navigate every tab
  for (int tabIndex = 0;
      tabIndex<tabView->tabview_properties.tabCount;
      tabIndex++){
    SettingsElement * currentElement = tabView->children[tabIndex]->settings_properties.child;
    
    //Navigate every item
    while(currentElement != NULL){
      if (currentElement->extraData == NULL ||
          currentElement->fieldType == title_s){
        currentElement = currentElement->nextElement;
        continue;
      }

      switch(*(enum RenderSettingId*)(currentElement->extraData)){
        //Tab 1: General settings
        case rs_res_x: 
          currentRenderSettings.res_x = currentElement->number_data.int_value;
          break;
        case rs_res_y: 
          currentRenderSettings.res_y = currentElement->number_data.int_value;
          break;
        case rs_render_path: 
          insertString(currentElement->line_text_data.textContent, &currentRenderSettings.savePath);
          break;
      }
      
      currentElement = currentElement->nextElement;
    }
  }
}

void fillRenderSettingsWindow(Component * renderWindow){
  Component * actualFloatingWindow = renderWindow->children[0];
  Component * tabView = actualFloatingWindow->children[0];
  Component * settingsCmp = tabView->children[tabView->tabview_properties.selectedTab];

  //Navigate every tab
  for (int tabIndex = 0;
      tabIndex<tabView->tabview_properties.tabCount;
      tabIndex++){
    SettingsElement * currentElement = tabView->children[tabIndex]->settings_properties.child;
    
    //Navigate every item
    while(currentElement != NULL){
      if (currentElement->extraData == NULL ||
          currentElement->fieldType == title_s){
        currentElement = currentElement->nextElement;
        continue;
      }

      switch(*(enum RenderSettingId*)(currentElement->extraData)){
        //Tab 1: General settings
        case rs_res_x: 
          currentElement->number_data.int_value = currentRenderSettings.res_x;
          break;
        case rs_res_y: 
          currentElement->number_data.int_value = currentRenderSettings.res_y;
          break;
        case rs_render_path: 
          if(currentRenderSettings.savePath == NULL) break;
          insertString(currentRenderSettings.savePath, &currentElement->line_text_data.textContent);
          break;
      }
      currentElement = currentElement->nextElement;

    }
  }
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
      debug("Multiplier: %f", multiplyer);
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
        settings->focusElement->number_data.int_value = leftPart*multiplyer*10 +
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

void saveFileAction(DropDownEntry * ddEntry){
  char * savePath;
  if (saveOpenFileWindow != NULL && saveOpenFileWindow->extraData != NULL){ 
    savePath = ((SaveOpenFileWindowData *) saveOpenFileWindow->extraData)->savedPath;
  }else{
    savePath = NULL;
  }

  if (savePath == NULL){
    showSaveOpenProjectWindow(0);
  }else{
    save_scene(savePath);
  }
}

void saveAsFileAction(DropDownEntry * ddEntry){
  showSaveOpenProjectWindow(0);
}

void openFileAction(DropDownEntry * ddEntry){
  showSaveOpenProjectWindow(1);
}

void renderSettingsAction(DropDownEntry * ddEntry){
  showRenderSettingsWindow();
}

void renderAction(DropDownEntry * ddEntry){
  showRenderWindow();
}

//**************************************************************
//            Renderer logic functions
//**************************************************************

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

  addObjectToScene(objectName, createdObject);
  //Udate the tree view to add this new item
  updateComponent(objectTreeView, 0);
}

void addObjectToScene(char * objName, Object * object){
  //Add element to top of the object manager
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

  addStringToTable(objName, &(treeViewElem->texts));
  treeViewElem->data = object;
  objectTreeView->treeview_properties.selectedElement = treeViewElem;
  selectedTreeElem = treeViewElem;
  selectedObject = object;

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

void showRenderWindow(){
  Component * floatingWindow = renderWindow;
  if (floatingWindow == NULL){
    floatingWindow = createFloatingWindow();
    Component * actualFloatingWindow = floatingWindow->children[0];
    //Create the actual floating window content

    //Top menuDropDownMenu(child);
    Component * topBarMenu = newDropDownMenu(actualFloatingWindow);
    topBarMenu->topToTopOf = actualFloatingWindow;
    topBarMenu->startToStartOf = actualFloatingWindow;
    topBarMenu->endToEndOf = actualFloatingWindow;
    DropDownEntry * fileTab = newDropDownEntry(topBarMenu, NULL, " Image ");
    newDropDownEntry(topBarMenu, fileTab, "Safe as");//->action = saveAsFileAction;

    topBarMenu->autoWidth = 2;
    topBarMenu->autoHeight = 0;
    topBarMenu->height = 1;


    //Viewport
    Component * viewportCont = newContainerCmp(actualFloatingWindow);
    viewportCont->endToEndOf = actualFloatingWindow;
    viewportCont->startToStartOf = actualFloatingWindow;
    viewportCont->topToBottomOf = topBarMenu;
    //viewportCont->bottomToBottomOf = actualFloatingWindow;
    viewportCont->autoHeight = 2;
    viewportCont->autoWidth = 2;
    viewportCont->padding = 1;

    Component * viewportPreview = newViewport(viewportCont);
    viewportPreview->topToTopOf = viewportCont;
    viewportPreview->bottomToBottomOf = viewportCont;
    viewportPreview->startToStartOf = viewportCont;
    viewportPreview->endToEndOf = viewportCont;
    viewportPreview->autoHeight = 2;
    viewportPreview->autoWidth = 2;
    viewportCont->childCount = 1;
    viewportCont->children = malloc(sizeof(Component *) * viewportCont->childCount);
    viewportCont->children[0] = viewportPreview;
    viewportPreview->viewport_properties.vp_settings->render_settings->active_camera =
      viewport->viewport_properties.vp_settings->render_settings->active_camera;

    // Comand hints
    Component * commandHintBox = newContainerCmp(actualFloatingWindow);
    commandHintBox->bottomToBottomOf = actualFloatingWindow;
    commandHintBox->startToStartOf = actualFloatingWindow;
    commandHintBox->endToEndOf = actualFloatingWindow;
    commandHintBox->height = 1;
    commandHintBox->autoHeight = 0;
    commandHintBox->autoWidth = 2;
    commandHintBox->border = 0;
    viewportCont->bottomToTopOf = commandHintBox;

    Component * commandHint = newTextComponent("hjkl) Move   io) Zoom   ESC) Cancel", commandHintBox);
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

    actualFloatingWindow->childCount = 3;
    actualFloatingWindow->children = malloc(sizeof(Component * ) * actualFloatingWindow->childCount);
    actualFloatingWindow->children[0] = topBarMenu;
    actualFloatingWindow->children[1] = viewportCont;
    actualFloatingWindow->children[2] = commandHintBox;

    viewportPreview->viewport_properties.vp_settings->zoom = 1;
    viewportPreview->viewport_properties.vp_settings->x_offset = 0;
    viewportPreview->viewport_properties.vp_settings->y_offset = 0;
    floatingWindow->onKeyPress = handleRenderWindowInput;
    renderWindow = floatingWindow;
    updateComponent(floatingWindow, 1);
  }
  focusBuffer(floatingWindow);
  focusComponent = floatingWindow;
  
  //Start the rendering stuff
  Component * actualFloatingWindow = floatingWindow->children[0];
  Component * viewportPreview = actualFloatingWindow->children[1]->children[0];
  //viewportPreview->isUpdated = 0;
  Viewport viewportProperties = viewportPreview->viewport_properties;
  ViewportSettings * viewportSettings = viewportProperties.vp_settings;
  RenderSettings renderSettings = *viewportSettings->render_settings;
  viewportSettings->is_viewport = 0;
  viewportSettings->render_settings->gpu_mode = 0;
  viewportSettings->render_settings->screen_width = currentRenderSettings.res_x*0.5;
  viewportSettings->render_settings->screen_height = currentRenderSettings.res_y*0.5;
  viewportSettings->render_status = 0;
  viewportSettings->render_settings->objectPixelBuffer = NULL;
  viewportSettings->render_settings->commonObjects = NULL;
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

    Component * commandHint = newTextComponent("hjkl) Navigate tree  l) Preview model  i) URL edit   ESC) Cancel", commandHintBox);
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
  focusComponent = floatingWindow;
}

SelectPathWindowData * showSelectPathWindow(char * title, char * defaultName, int isFolder, void (*onClose)(SelectPathWindowData * data, int closed)){
  Component * floatingWindow = selectPathWindow;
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
    urlComponent->settings_properties.focusElement = urlInput;
    urlComponent->settings_properties.focusElementIndex = 0;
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

    Component * urlTitle;
    if(title == NULL){
      urlTitle = newTextComponent(" URL ", urlBox);
    }else{
      char finalTitle[1024];
      sprintf(finalTitle, " %s ", title);
      urlTitle = newTextComponent(title, urlBox);
    }
    urlTitle->topToTopOf = urlBox;
    urlTitle->startToStartOf = urlBox;
    urlTitle->endToEndOf = urlBox;
    urlTitle->xBias = 0;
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

    Component * commandHint = newTextComponent("hjkl) Navigate tree  \u21B5) Select  i) Edit URL   ESC) Cancel", commandHintBox);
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

    actualFloatingWindow->childCount = 3;
    actualFloatingWindow->children = malloc(sizeof(Component * ) * actualFloatingWindow->childCount);
    actualFloatingWindow->children[0] = urlBox;
    actualFloatingWindow->children[1] = treeViewBox;
    actualFloatingWindow->children[2] = commandHintBox;

    floatingWindow->onKeyPress = handleSelectPathInput;
    selectPathWindow = floatingWindow;
    updateComponent(floatingWindow, 1);
    floatingWindow->extraData = malloc(sizeof(SelectPathWindowData));
    ((SelectPathWindowData *) floatingWindow->extraData)->lastBaseUri = NULL;
    ((SelectPathWindowData *) floatingWindow->extraData)->lastFileName = defaultName;
    ((SelectPathWindowData *) floatingWindow->extraData)->lastFullUrl = NULL;
    ((SelectPathWindowData *) floatingWindow->extraData)->currentState = 0;
  }

  //Fill tree view
  char * currentDir = ((SelectPathWindowData *) floatingWindow->extraData)->lastBaseUri;
  Component * actualFloatingWindow = floatingWindow->children[0];
  Component * treeView = actualFloatingWindow->children[1]->children[0];
  Component * urlCmp = actualFloatingWindow->children[0]->children[1];
  SettingsElement * urlElement = urlCmp->settings_properties.focusElement;
  if (currentDir == NULL) {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
      printf("Current working directory: %s\n", cwd);
      scanAndFillDirectoryTreeView(cwd, treeView);
    }else{
      printf("Current working directory: ~\n");
      scanAndFillDirectoryTreeView("~", treeView);
    }
  } else {
    printf("Current working directory: %s\n", currentDir);
    scanAndFillDirectoryTreeView(currentDir, treeView);
  }
  updateUrlInputFromTreeview(treeView, urlElement);

  if (isFolder == 0 && defaultName != NULL){
    char fullURL[urlElement->line_text_data.maxTextSize];
    strcpy(fullURL, urlElement->line_text_data.textContent);
    strcat(fullURL, "/");
    strcat(fullURL, defaultName);
    debug("Full URL: %s", fullURL);
    if(urlElement->line_text_data.textContent != NULL){
      free(urlElement->line_text_data.textContent);
    }
    urlElement->line_text_data.textContent = calloc(sizeof(char)*(urlElement->line_text_data.maxTextSize+1), sizeof(char));
    urlElement->line_text_data.textContent[urlElement->line_text_data.maxTextSize] = '\0';
    strncpy(urlElement->line_text_data.textContent,
        fullURL,
        strlen(fullURL));
    urlElement->line_text_data.textContent[strlen(urlElement->line_text_data.textContent)] = '\0';
    urlElement->line_text_data.cursorPosition = strlen(fullURL);
  }

  
  ((SelectPathWindowData *) floatingWindow->extraData)->onClose = onClose;
  ((SelectPathWindowData *) floatingWindow->extraData)->componentToRefocus = NULL;
  ((SelectPathWindowData *) floatingWindow->extraData)->pathInputCmp = NULL;
  ((SelectPathWindowData *) floatingWindow->extraData)->pathInput = NULL;

  focusBuffer(floatingWindow);
  floatingWindow->isVisible = 1;
  focusComponent = floatingWindow;

  return floatingWindow->extraData;
}

void showSaveOpenProjectWindow(int open){
  Component * floatingWindow = saveOpenFileWindow;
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

    Component * urlTitle;
    if(open){
      urlTitle = newTextComponent(" Open URL ", urlBox);
    }else{
      urlTitle = newTextComponent(" Save URL ", urlBox);
    }
    urlTitle->topToTopOf = urlBox;
    urlTitle->startToStartOf = urlBox;
    urlTitle->endToEndOf = urlBox;
    urlTitle->xBias = 0;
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

    Component * commandHint = newTextComponent("hjkl) Navigate tree  \u21B5) Select  i) Edit URL   ESC) Cancel", commandHintBox);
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

    actualFloatingWindow->childCount = 3;
    actualFloatingWindow->children = malloc(sizeof(Component * ) * actualFloatingWindow->childCount);
    actualFloatingWindow->children[0] = urlBox;
    actualFloatingWindow->children[1] = treeViewBox;
    actualFloatingWindow->children[2] = commandHintBox;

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
    
    SettingsElement * urlElement = urlInput;
    char fullURL[urlInput->line_text_data.maxTextSize];
    strcpy(fullURL, urlInput->line_text_data.textContent);
    strcat(fullURL, "project.tr");
    debug("Full URL: %s", fullURL);
    if(urlElement->line_text_data.textContent != NULL){
      free(urlElement->line_text_data.textContent);
    }
    urlElement->line_text_data.textContent = calloc(sizeof(char)*(urlElement->line_text_data.maxTextSize+1), sizeof(char));
    urlElement->line_text_data.textContent[urlElement->line_text_data.maxTextSize] = '\0';
    strncpy(urlElement->line_text_data.textContent,
        fullURL,
        strlen(fullURL));
    urlElement->line_text_data.textContent[strlen(urlElement->line_text_data.textContent)] = '\0';
    urlElement->line_text_data.cursorPosition = strlen(fullURL);
    

    floatingWindow->onKeyPress = handleSaveFileInput;
    saveOpenFileWindow = floatingWindow;
    updateComponent(floatingWindow, 1);
    floatingWindow->extraData = malloc(sizeof(SaveOpenFileWindowData));
    ((SaveOpenFileWindowData *) floatingWindow->extraData)->lastUri = NULL;
    ((SaveOpenFileWindowData *) floatingWindow->extraData)->savedPath = NULL;
    ((SaveOpenFileWindowData *) floatingWindow->extraData)->currentState = 0;
    ((SaveOpenFileWindowData *) floatingWindow->extraData)->isSave = !open;
    ((SaveOpenFileWindowData *) floatingWindow->extraData)->fileName = malloc(strlen("project.tr")*sizeof(char) +1);
    strcpy(((SaveOpenFileWindowData *) floatingWindow->extraData)->fileName, "project.tr");
  }



  focusBuffer(floatingWindow);
  floatingWindow->isVisible = 1;
  focusComponent = floatingWindow;
}

void showRenderSettingsWindow(){
  Component * floatingWindow = renderSettingsWindow;
  if (floatingWindow == NULL){
    floatingWindow = createFloatingWindow();
    Component * actualFloatingWindow = floatingWindow->children[0];

    //Create the tabview
    Component * tabview = newTabView(actualFloatingWindow);
    tabview->topToTopOf = actualFloatingWindow;
    tabview->startToStartOf = actualFloatingWindow;
    tabview->endToEndOf = actualFloatingWindow;
    tabview->tabview_properties.focusTab = 0;
    tabview->tabview_properties.selectedTab = 0;
    tabview->tabview_properties.tabTitles = newStringTable(" Output ");
    tabview->tabview_properties.tabCount = 1;
    tabview->autoHeight = 2;
    tabview->autoWidth = 2;
    
    tabview->children = malloc(sizeof(Component *) * tabview->tabview_properties.tabCount);
    tabview->childCount = tabview->tabview_properties.tabCount;

    //Output Settings
    Component * outputPorperties = newSettingsComponent(tabview);
    tabview->children[0] = outputPorperties;
    outputPorperties->topToTopOf = tabview;
    outputPorperties->bottomToBottomOf = tabview;
    outputPorperties->startToStartOf = tabview;
    outputPorperties->endToEndOf = tabview;

    outputPorperties->autoHeight = 2;
    outputPorperties->autoWidth = 2;
    outputPorperties->border = 0;

    outputPorperties->settings_properties.child = newSettingsTitleElement("-- Output --", NULL, NULL);
    //outputPorperties->settings_properties.fieldUpdated = handleObjectPropertiesUpdate;
    SettingsElement * settingElement = newSettingsTitleElement("Resolution", outputPorperties->settings_properties.child, NULL);
    settingElement = newSettingsNumberInput("  x", 0, settingElement, NULL);
    settingElement->extraData = malloc(sizeof(enum RenderSettingId));
    *(enum RenderSettingId *)settingElement->extraData = rs_res_x;

    settingElement = newSettingsNumberInput("  y", 0, settingElement, NULL);
    settingElement->extraData = malloc(sizeof(enum RenderSettingId));
    *(enum RenderSettingId *)settingElement->extraData = rs_res_y;

    settingElement = newSettingsLineText("Save path", 1024, settingElement, NULL);
    settingElement->line_text_data.width = 1024;
    settingElement->extraData = malloc(sizeof(enum RenderSettingId));
    *(enum RenderSettingId *)settingElement->extraData = rs_render_path;

    // Comand hints
    Component * commandHintBox = newContainerCmp(actualFloatingWindow);
    commandHintBox->bottomToBottomOf = actualFloatingWindow;
    commandHintBox->startToStartOf = actualFloatingWindow;
    commandHintBox->endToEndOf = actualFloatingWindow;
    commandHintBox->height = 1;
    commandHintBox->autoHeight = 0;
    commandHintBox->autoWidth = 2;
    commandHintBox->border = 0;
    tabview->bottomToTopOf = commandHintBox;

    Component * commandHint = newTextComponent("jk) Navigate settings  \u21B5) Edit   ESC) Cancel", commandHintBox);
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

    actualFloatingWindow->childCount = 2;
    actualFloatingWindow->children = malloc(sizeof(Component * ) * actualFloatingWindow->childCount);
    actualFloatingWindow->children[0] = tabview;
    actualFloatingWindow->children[1] = commandHintBox;
    renderSettingsWindow = floatingWindow;
    floatingWindow->onKeyPress = handleRenderSettingsInput;
    updateComponent(floatingWindow, 1);
  }

  fillRenderSettingsWindow(floatingWindow);

  focusBuffer(floatingWindow);
  floatingWindow->isVisible = 1;
  focusComponent = floatingWindow;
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
  floatWindow->container_properties.transparent = 0;
  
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

void initRenderSettings(){
  currentRenderSettings.res_x = 1280;
  currentRenderSettings.res_y = 720;
  currentRenderSettings.savePath = NULL;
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
  newDropDownEntry(topBarMenu, fileTab, "Save")->action = saveFileAction;
  newDropDownEntry(topBarMenu, fileTab, "Safe as")->action = saveAsFileAction;
  newDropDownEntry(topBarMenu, fileTab, "Open")->action = openFileAction;

  DropDownEntry * objTab = newDropDownEntry(topBarMenu, NULL, " Objects ");
  DropDownEntry * newObjTab = newDropDownEntry(topBarMenu, objTab, "New");
  //newDropDownEntry(topBarMenu, newObjTab, "Cube");
  //newDropDownEntry(topBarMenu, newObjTab, "Plane");
  //newDropDownEntry(topBarMenu, newObjTab, "Sphere");
  //newDropDownEntry(topBarMenu, newObjTab, "Light");
  DropDownEntry * importSTLEntry = newDropDownEntry(topBarMenu, objTab, "Import STL");
  importSTLEntry->action = importSTLAction;
  
  DropDownEntry * renderTab = newDropDownEntry(topBarMenu, NULL, " Render ");
  newDropDownEntry(topBarMenu, renderTab, "Settings")->action = renderSettingsAction;
  newDropDownEntry(topBarMenu, renderTab, "Render")->action = renderAction;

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

  createAxis(NULL);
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

  endTUI();
  restoreTerminal(); 
}
//
// Helper to free all memory allocated for scan results
void free_scan_results(FileEntry *results, size_t count) {
    if (!results) return;
    for (size_t i = 0; i < count; i++) {
        free(results[i].path);
        free(results[i].local_path);
    }
    free(results);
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
      calculateCommandHintViewport();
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


void save_scene(char * url){
    //Prepare the objects to save
    Scene scene = {0};
    
    //Camera
    scene.viewportCamera = viewport->viewport_properties.vp_settings->render_settings->active_camera;

    //Objects
    TreeViewElement * current = objectTreeView->treeview_properties.child;
    while(current != NULL){
        scene.object_count++;
        scene.objects = realloc(scene.objects, (scene.object_count) * sizeof(Object));
        scene.objects[scene.object_count-1] = *((Object *) current->data);
        scene.obj_names = realloc(scene.obj_names, (scene.object_count ) * sizeof(char *));
        scene.obj_names[scene.object_count-1] = current->texts.table[2];
        current = getNextTreeViewElement(current, 0);
    }

    int ok = save_scene_tr(url, &scene);
    if (ok){
        debug("Scene saved successfully");
    }else{
        debug("Error saving the scene");
    }
}

void load_scene(char * url){
    //Prepare the objects to save
    Scene scene = {0};
    int ok = load_scene_tr(url, &scene);
    if (ok){
        debug("Scene loaded successfully");
    }else{
        debug("Error loading the scene");
    }
    
    //Camera
    viewport->viewport_properties.vp_settings->render_settings->active_camera = scene.viewportCamera;

    //Objects
    TreeViewElement * current = objectTreeView->treeview_properties.child;
    Object * currentObj = NULL;
    while(current != NULL){
        deleteObject((Object *) current->data);
        currentObj = current->data;
        if(currentObj->tipo == Malla){
          free(currentObj->p_malla);
        }
        if(currentObj->material != NULL){
          free(currentObj->material);
        }
        free(currentObj);
        current->data = NULL;
        current = getNextTreeViewElement(current, 0);
    }
    clearTreeViewElements(objectTreeView);

    current = NULL;
    for (int i = 0; i<scene.object_count; i++){
      debug("Adding new object: %d", scene.obj_names[i]);
      Object * obj = addObject(scene.objects[i]);
      addObjectToScene(scene.obj_names[i], obj);
    }
    objectManagerData->lastSelectedElement = objectTreeView->treeview_properties.child;

    focusCmp(objectTreeView);
    calculateHintsObjectManager();
    updateComponent(objectTreeView, 0);
    updateComponent(viewport, 0);
}
