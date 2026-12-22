#ifndef PROJECT_SAVER

/* =========================================================================
 * 1. YOUR STRUCTS
 * ========================================================================= */

typedef struct {
    Camera viewportCamera;
    uint32_t object_count;
    Object * objects;
    char ** obj_names;
} Scene;

bool save_scene_tr(const char *tr_filename, const Scene *scene);
bool load_scene_tr(const char *tr_filename, Scene *out_scene);

#endif
