#ifndef ASSET_PATH_H
#define ASSET_PATH_H

/* assets/worlds/<world_dir>/<basename(default_path)> if it exists, else default_path.
   Returns a static buffer: load immediately or copy. */
const char *asset_for_world(const char *world_dir, const char *default_path);

#endif
