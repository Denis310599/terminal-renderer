#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "../include/miniz.h"
#include "../include/renderer.h"
#include "../include/project_saver.h"
/* =========================================================================
 * 2. SAVE & COMPRESS TO .tr (ZIP)
 * ========================================================================= */
bool save_scene_tr(const char *tr_filename, const Scene *scene) {
    debug("Saving scene into zip file: %s", tr_filename);
    setlocale(LC_NUMERIC, "C");
    mz_zip_archive zip;
    mz_zip_zero_struct(&zip);

    if (!mz_zip_writer_init_file(&zip, tr_filename, 0)) {
        return false;
    }

    // Create an in-memory text buffer for scene.txt
    char *txt_buf = NULL;
    size_t txt_size = 0;
    FILE *mem_stream = open_memstream(&txt_buf, &txt_size); // POSIX (or use a char array on Windows)

    // Camera
    fprintf(mem_stream, "previewCamera pos %.6f %.6f %.6f ",
            scene->viewportCamera.pos.x,
            scene->viewportCamera.pos.y,
            scene->viewportCamera.pos.z);
    fprintf(mem_stream, "dir %.6f %.6f %.6f ",
            scene->viewportCamera.dir.x,
            scene->viewportCamera.dir.y,
            scene->viewportCamera.dir.z);
    fprintf(mem_stream, "side %.6f %.6f %.6f ",
            scene->viewportCamera.side.x,
            scene->viewportCamera.side.y,
            scene->viewportCamera.side.z);
    fprintf(mem_stream, "up %.6f %.6f %.6f ",
            scene->viewportCamera.up.x,
            scene->viewportCamera.up.y,
            scene->viewportCamera.up.z);
    fprintf(mem_stream, "fov %d",scene->viewportCamera.fov);
    fprintf(mem_stream, "\n");

    // 2. Deduplicate meshes and pack them into the .tr archive
    int unique_count = 0;

    for (uint32_t i = 0; i < scene->object_count; i++) {
        const Object *obj = &scene->objects[i];
        const char * obj_name = scene->obj_names[i];
        if (obj->tipo != Malla) continue;

        // If new, pack the mesh file into the zip under "meshes/m<id>.mesh"
        int mesh_id = i;

        char zip_mesh_path[64];
        snprintf(zip_mesh_path, sizeof(zip_mesh_path), "meshes/m%d.mesh", mesh_id);

        // Pack [uint32_t polygon_count] + [Polygon polygons[polygon_count]] into one buffer
        size_t poly_bytes = obj->p_malla->n_polygon * sizeof(Polygon);
        size_t total_size = sizeof(Mesh) + poly_bytes;
        uint8_t *blob = malloc(total_size);

        memcpy(blob, &obj->p_malla->n_polygon, sizeof(uint32_t));
        if (poly_bytes > 0) {
            memcpy(blob + sizeof(uint32_t), obj->p_malla->polygons, poly_bytes);
        }

        bool added = mz_zip_writer_add_mem(&zip, zip_mesh_path, blob, total_size, MZ_DEFAULT_COMPRESSION);
        free(blob);

        if (!added) {
            // ... cleanup and return false ...
        }
        fprintf(mem_stream, "mesh %d \"%s\"\n", mesh_id, zip_mesh_path);

        // 3. Write Object transform + mesh reference
        fprintf(mem_stream, "obj type mesh %d name \"%s\" pos %.6f %.6f %.6f rot %.6f %.6f %.6f scale %.6f %.6f %.6f\n",
                mesh_id,
                obj_name,
                obj->pos.x, obj->pos.y, obj->pos.z,
                obj->rot.x, obj->rot.y, obj->rot.z,
                obj->scale.x, obj->scale.y, obj->scale.z);
        debug("Saved mesh %d if name %s", mesh_id, obj_name);
    }

    fclose(mem_stream);

    // 4. Add scene.txt to the zip and finalize
    bool ok = mz_zip_writer_add_mem(&zip, "scene.txt", txt_buf, txt_size, MZ_DEFAULT_COMPRESSION);
    if (ok) ok = mz_zip_writer_finalize_archive(&zip);

    mz_zip_writer_end(&zip);
    free(txt_buf);
    return ok;
}

/* =========================================================================
 * 3. READ & DECOMPRESS FROM .tr (ZIP)
 * ========================================================================= */

// Stub for your actual mesh parser (reads raw bytes extracted from the zip)
Mesh *parse_mesh_from_bytes(const void *data, size_t size) {
    debug("Parsing new mesh");
    if (size < sizeof(Mesh)) return NULL;

    // 1. Copy the header first to read polygon_count safely
    uint32_t count = 0;
    memcpy(&count, data, sizeof(uint32_t));
    debug("Polygon count %d", count);

    // 2. Verify the archive entry size matches sizeof(Mesh) + count * sizeof(Polygon)
    size_t polygon_size = count * sizeof(Polygon);
    size_t expected_size = sizeof(Mesh) + polygon_size;
    if (size != expected_size) {
        return NULL; // Corrupted or mismatched Polygon struct size
    }


    // 3. Allocate the single contiguous Mesh + polygons block and copy everything at once
    Mesh *m = malloc(expected_size);
    if (!m) return NULL;
    m->n_polygon = count;
    m->VAO = 0;
    if (count > 0){
        memcpy(m->polygons, data+sizeof(int), polygon_size);
    }

    debug("First polygon: %fx %fy %fz", 
            m->polygons[0].p1.x,
            m->polygons[0].p1.y,
            m->polygons[0].p1.z
            );
    return m;
}

bool load_scene_tr(const char *tr_filename, Scene *out_scene) {
    debug("Loading scene: %s", tr_filename);
    setlocale(LC_NUMERIC, "C");
    memset(out_scene, 0, sizeof(Scene));

    mz_zip_archive zip;
    mz_zip_zero_struct(&zip);
    if (!mz_zip_reader_init_file(&zip, tr_filename, 0)) {
        return false;
    }

    // 1. Extract scene.txt directly into RAM
    size_t txt_size = 0;
    char *zip_txt = mz_zip_reader_extract_file_to_heap(&zip, "scene.txt", &txt_size, 0);
    if (!zip_txt) {
        mz_zip_reader_end(&zip);
        return false;
    }

    // Null-terminate so we can parse line by line
    char *txt = malloc(txt_size + 1);
    memcpy(txt, zip_txt, txt_size);
    txt[txt_size] = '\0';
    mz_free(zip_txt);

    Mesh *loaded_meshes[256] = {0};

    // 2. Parse lines
    char *line = strtok(txt, "\n");
    while (line) {
        if (strncmp(line, "previewCamera ", strlen("previewCamera")) == 0) {
            debug("Loading camera");
            debug("%s", line);
            sscanf(line, "previewCamera pos %lf %lf %lf dir %lf %lf %lf side %lf %lf %lf up %lf %lf %lf fov %d",
                    &out_scene->viewportCamera.pos.x,
                    &out_scene->viewportCamera.pos.y,
                    &out_scene->viewportCamera.pos.z,
                    &out_scene->viewportCamera.dir.x,
                    &out_scene->viewportCamera.dir.y,
                    &out_scene->viewportCamera.dir.z,
                    &out_scene->viewportCamera.side.x,
                    &out_scene->viewportCamera.side.y,
                    &out_scene->viewportCamera.side.z,
                    &out_scene->viewportCamera.up.x,
                    &out_scene->viewportCamera.up.y,
                    &out_scene->viewportCamera.up.z,
                    &out_scene->viewportCamera.fov
                  );
            debug("Cam pos: %f, %f, %f",
                out_scene->viewportCamera.pos.x,
                out_scene->viewportCamera.pos.y,
                out_scene->viewportCamera.pos.z
            );
        }
        else if (strncmp(line, "mesh ", 5) == 0) {
            debug("Loading mesh binary");
            int id = 0;
            char zip_mesh_path[64];
            if (sscanf(line, "mesh %d \"%63[^\"]\"", &id, zip_mesh_path) == 2 && id < 256) {
                // Extract the mesh file from the .tr archive into RAM
                size_t mesh_size = 0;
                void *mesh_bytes = mz_zip_reader_extract_file_to_heap(&zip, zip_mesh_path, &mesh_size, 0);
                if (mesh_bytes) {
                    loaded_meshes[id] = parse_mesh_from_bytes(mesh_bytes, mesh_size);
                    mz_free(mesh_bytes);
                }
            }
        }
        else if (strncmp(line, "obj type mesh", strlen("obj type mesh")) == 0) {
            debug("Loading object");
            debug("%s", line);
            int mesh_id = -1;
            char * name = malloc(sizeof(char)*64);
            Object obj = {0};
            if (sscanf(line, "obj type mesh %d name \"%63[^\"]\" pos %lf %lf %lf rot %lf %lf %lf scale %lf %lf %lf",
                       &mesh_id,
                       name,
                       &obj.pos.x, &obj.pos.y, &obj.pos.z,
                       &obj.rot.x, &obj.rot.y, &obj.rot.z,
                       &obj.scale.x, &obj.scale.y, &obj.scale.z) == 11) {
                if (mesh_id >= 0 && mesh_id < 256) {
                    obj.p_malla = loaded_meshes[mesh_id];
                    debug("P_Malla %d", obj.p_malla);
                }
                debug("Processing object data");
                obj.material = NULL;
                obj.tipo = Malla;
                obj.material = malloc(sizeof(Material));
                obj.material->color = (Vector3d) {0.8* rand()/(float) RAND_MAX,
                          0.8*rand()/(float) RAND_MAX,
                          0.8*rand()/(float) RAND_MAX};
                obj.material->lighting = 1;
                obj.visible = 1;
                out_scene->object_count++;
                out_scene->objects = realloc(out_scene->objects, (out_scene->object_count) * sizeof(Object));
                out_scene->obj_names = realloc(out_scene->obj_names, (out_scene->object_count) * sizeof(char *));
                out_scene->objects[out_scene->object_count-1] = obj;
                out_scene->obj_names[out_scene->object_count-1] = name;
            }
        }
        line = strtok(NULL, "\n");
    }

    free(txt);
    mz_zip_reader_end(&zip);
    return true;
}
