#pragma once
#include <py/obj.h>

mp_obj_t modmage___init__();
mp_obj_t modmage_draw_sprite(size_t nargs, const mp_obj_t * args);
mp_obj_t modmage_draw_sprites(mp_obj_t sprites);
mp_obj_t modmage_list_sprites(void);
