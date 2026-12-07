#include "core/asset_path.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

const char *asset_for_world(const char *world_dir, const char *default_path)
{
    static char path[256];
    const char *slash = strrchr(default_path, '/');
    const char *name = slash != NULL ? slash + 1 : default_path;

    if (world_dir == NULL || world_dir[0] == '\0') {
        return default_path;
    }
    snprintf(path, sizeof(path), "assets/worlds/%s/%s", world_dir, name);
    return FileExists(path) ? path : default_path;
}
