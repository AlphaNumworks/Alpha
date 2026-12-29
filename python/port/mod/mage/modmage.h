#pragma once
#include <py/obj.h>

mp_obj_t modmage___init__();
mp_obj_t modmage_draw_sprite(mp_obj_t nameo, mp_obj_t xo, mp_obj_t yo);
mp_obj_t modmage_draw_sprites(mp_obj_t sprites);
mp_obj_t modmage_list_sprites(void);
