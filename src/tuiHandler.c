#define _XOPEN_SOURCE 700 // Exposes POSIX.1-2008 functions including wcswidth
#define _POSIX_C_SOURCE 199309L
#include <time.h>
#include <asm-generic/errno-base.h>
#include <asm-generic/errno.h>
#include <asm-generic/ioctls.h>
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

#include "../include/renderer.h"
#include "../include/viewport.h"
#include "../include/tuiHandler.h"



/***************************************/
/*        Function declaration         */
/***************************************/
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
void markComponentResized(Component *component);
void markComponentUpdated(Component *component);
void handle_resize(int a);

void calculateComponentDimensions(Component *component, Component *parent);
void calculateComponentDimensionsWidth(Component *component, Component *parent);
void calculateComponentDimensionsHeight(Component *component,
                                        Component *parent);
void preCalculateComponent(Component *component, Component *parent);
void calculateTextComponent(Component *component);
void preCalculateTreeViewComponent(Component *component);

int handleDefaultInput(Component * cmp, char keypress);

void enable_raw_mode();
void set_nonblocking_mode();
void disable_raw_mode();

void emptyComponentTable(ComponentTable *table);
void appendToPrintBuffer(Component * component, char * string, ...);
void clearPrintBuffer(Component * printBuffer);
void printBuffer(Component * component);
ComponentTable newComponentTable(Component *cmp);
void addComponentToTable(Component *component, ComponentTable *table);
void replaceBufferContent(char ** origin, size_t buff_len, char * text);
void updateString(char **origin, char *text);

/*Variable deffinitions*/
Component parentComponent;
ComponentTable cmpsToUpdate; 
ComponentTable cmpsToUpdateWhileDrawing; 
int bufferStackLength = 0;
/*Color deffinitions*/
const Color DEFAULT_BORDER_COLOR = (Color){130, 130, 130};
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
int redrawBuffers = 1;
int lowerBufferToUpdate = 0;
Component ** bufferStack = NULL;
static volatile sig_atomic_t resize_pending = 0;
int drawingUI = 0;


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

void initTUI(){
  setlocale(LC_ALL, "");
  setbuf(stdout, NULL);

  printf("\033[2J");

  // updateComponent(&parentComponent, 1);
  addComponentToTable(&parentComponent, &cmpsToUpdate);
  bufferStackLength = 1;
  bufferStack = malloc(sizeof(Component *) * bufferStackLength);
  lowerBufferToUpdate = 0;
  bufferStack[0] = &parentComponent;
}

void endTUI(){
  for (int i = 0; i<bufferStackLength; i++){
    deleteBufferStackComponent(bufferStack[0]);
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
  if (drawingUI){
    addComponentToTable(component, &cmpsToUpdateWhileDrawing);
    cmpsToUpdateWhileDrawing.resized[cmpsToUpdateWhileDrawing.length-1] = resize;
  }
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
      debug("Component already set to update");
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

    if (component->viewport_properties.vp_settings->is_viewport == 1){
      component->viewport_properties.vp_settings->render_settings->screen_height =
          component->viewport_properties.vp_settings->screen_height;
      component->viewport_properties.vp_settings->render_settings->screen_width =
          component->viewport_properties.vp_settings->screen_width;

    }else{
      component->isUpdated = 0;
    }

    if (component->viewport_properties.vp_settings->render_settings->gpu_mode == 1){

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
    }else{
      if (component->viewport_properties.vp_settings->pixel_data_buffer == NULL){
        vp_init_viewport(component->viewport_properties.vp_settings);
      }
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
          if (component->viewport_properties.vp_settings->is_viewport == 0){
            if (component->viewport_properties.vp_settings->render_status != 2){
              debug("Render status: %d", component->viewport_properties.vp_settings->render_status);
              updateComponent(component, 0); 
            }
          }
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
      debug(".. titleLength: %d", titleLength);
      debug(".. auxOffset: %d", auxOffset);
      debug(".. maxTitleLength: %d", max_titleLength);
      char *title = malloc(sizeof(char) * (titleLength+1));
      // strncpy(title, component->tabview_properties.tabTitles.table[i],
      // titleLength);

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
    }else{
      aux_x = start_x + component->real_width - arrowLengthEnd;
      char blankArrow[arrowLengthEnd+1];
      memset(blankArrow, ' ', arrowLengthEnd);
      blankArrow[arrowLengthEnd] = '\0';
      printText(aux_x, aux_y, blankArrow,
                menuSettings->colors[2],
                menuSettings->colors[3],
                component);

    }
  }

  //Next levels are handeled on the input processing
  printBuffer(component);
}

void drawUI() {
  if (resize_pending){
    resize_pending = 0;
    handle_resize(0);
  }
  int updatingHints = 0;
  drawingUI = 1;

  if (cmpsToUpdate.length > 0){
    debug("There are components to update");
    updatingHints = 1;

    for (int i = 0; i<bufferStackLength; i++){
      calculateComponentDimensions(bufferStack[i], bufferStack[i]);
    }
    for (int i = 0; i < cmpsToUpdate.length; i++){
      calculateComponentDimensions(cmpsToUpdate.table[i], cmpsToUpdate.table[i]->parent);
    }
  }
  
  //Actual draw of the buffers and components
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
  drawingUI = 0;
  //drawComponent(&parentComponent, &parentComponent, &actionHints, &modeHints);
  if (updatingHints == 1){
    // int i = 0/0;
    debug("Clearing cmpsToUpdate");
    emptyComponentTable(&cmpsToUpdate);
    for (int i = 0; i<cmpsToUpdateWhileDrawing.length; i++){
      updateComponent(cmpsToUpdateWhileDrawing.table[i], cmpsToUpdateWhileDrawing.resized[i]);
    }
    debug("Clearing cmpsToUpdateWhileDrawing");
    emptyComponentTable(&cmpsToUpdateWhileDrawing);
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
  cont->borderColor = DEFAULT_BORDER_COLOR;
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
  cont->viewport_properties.vp_settings->x_offset = 0;
  cont->viewport_properties.vp_settings->y_offset = 0;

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
  cont->tabview_properties.iconStart = " <1 ";
  // cont->tabview_properties.iconEnd = malloc(sizeof(char)*2);
  cont->tabview_properties.iconEnd = " 3> ";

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
  element->extraData = NULL;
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

/*Function that creates a new table of Components*/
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
  int *auxTableRes = malloc(sizeof(int) * (table->length + 1));
  memcpy(auxTableRes, table->table, table->length * sizeof(int));
  if (table->length > 0)
    free(table->table);
  table->table = auxTable;
  table->table[table->length] = component;
  table->resized = auxTableRes;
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
  debug("Current buffer stack");
  
  //Do something here for forcing a draw
  if (rootComponent != bufferStack[bufferStackLength-1]){
    debug("Focus buffer forced a redraw");
    redrawBuffers = 1;
  }

  for (int i = 0; i< bufferStackLength; i++){
    debug("  %d", bufferStack[i]);
  }
  int rootPosition = -1;
  for (int i = 0; i<bufferStackLength; i++){
    if (bufferStack[i] == rootComponent){
      rootPosition = i;
      break;
    }
  }
  debug("Root position %d", rootPosition);
  if (rootPosition != -1){
    //Moves the stack at front if exists
    if (rootPosition == (bufferStackLength-1)) return;
    debug("Moving from %d to %d. %d window", bufferStack[rootPosition +1], bufferStack[rootPosition], bufferStackLength - rootPosition -1);

    memmove(bufferStack + rootPosition,
            bufferStack + rootPosition +1,
            sizeof(Component *) * (bufferStackLength - rootPosition-1));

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
    default:
      break;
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
