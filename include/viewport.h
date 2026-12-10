//Method definitions
//#include "./renderer.h"
#ifndef VIEWPORT
#define VIEWPORT
void vp_create_viewport(ViewportSettings * viewportSettings);
void vp_init_viewport(ViewportSettings * viewportSettings);
void vp_render_viewport(ViewportSettings * viewportSettings);
void vp_delete_frame();
Object * importStl(char * path, Vector3d scale, Vector3d pos, ViewportSettings * viewportSettings);
Vector3d getPixelDepthCoordinates(int x, int y, ViewportSettings * settings);
#endif
