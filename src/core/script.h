#ifndef SCRIPT_H
#define SCRIPT_H

#include <stdbool.h>

/* Scripted run for the hidden test runner (--script FILE --out DIR).
 * Steps, one per line: key NAME, hold NAME[+NAME...] SECONDS, wait SECONDS, shot NAME,
 * burst NAME COUNT DELAY, perf SECONDS, quit. Key names are raylib keys (QWERTY physical). */

/* Parses FILE. Returns false (and logs) on an unknown verb or key name. */
bool script_load(const char *path, const char *out_dir);

bool script_active(void);

/* Call once per frame, before game_update: advances the script and injects key events. */
void script_update(void);

/* Call in game_draw right before EndDrawing: saves the requested screenshot. */
void script_capture(void);

/* True once every step has run. */
bool script_finished(void);

#endif
