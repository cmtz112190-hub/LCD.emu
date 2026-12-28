// Windows: LCD.emu is linked into Console, so dlopen / dlsym hand out the core's own functions instead of loading a .so.
#include "libretro.h"
#include <cstring>
struct Sym { const char *name; void *fn; };
#define S(n) {#n, (void *)&n}
static const Sym SYMS[] = {
    S(retro_set_environment), S(retro_set_video_refresh), S(retro_set_audio_sample), S(retro_set_audio_sample_batch), S(retro_set_input_poll), S(retro_set_input_state),
    S(retro_init), S(retro_deinit), S(retro_api_version), S(retro_get_system_info), S(retro_get_system_av_info), S(retro_set_controller_port_device), S(retro_reset), S(retro_run),
    S(retro_serialize_size), S(retro_serialize), S(retro_unserialize), S(retro_cheat_reset), S(retro_cheat_set), S(retro_load_game), S(retro_load_game_special), S(retro_unload_game),
    S(retro_get_region), S(retro_get_memory_data), S(retro_get_memory_size)};
static char err[128];
void *dlopen(const char *file, int) { if (file && strstr(file, "libcmtzlcd")) return (void *)SYMS; strcpy(err, "only LCD.emu is built into Console for Windows"); return nullptr; }
void *dlsym(void *h, const char *name) { if (h != (void *)SYMS) return nullptr; for (auto &s : SYMS) if (!strcmp(s.name, name)) return s.fn; return nullptr; }
int dlclose(void *) { return 0; }
char *dlerror(void) { return err; }
