#include "py/obj.h"
#include "py/qstr.h"
#include "modmage.h"

extern const mp_obj_type_t   modmage_app_type;
extern const mp_obj_type_t   modmage_scene_type;
extern const mp_obj_type_t   modmage_scenemgr_type;
extern const mp_obj_type_t   modmage_keyboard_type;
extern const mp_obj_type_t   modmage_event_type;
extern const mp_obj_type_t   modmage_eventbus_type;

static MP_DEFINE_CONST_FUN_OBJ_0(modmage_key___init___obj, modmage___init__);
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(modmage_draw_sprite_obj, 3, 4, modmage_draw_sprite);
static MP_DEFINE_CONST_FUN_OBJ_1(modmage_draw_sprites_obj, modmage_draw_sprites);
static MP_DEFINE_CONST_FUN_OBJ_0(modmage_list_sprites_obj, modmage_list_sprites);

static const mp_rom_map_elem_t modmage_module_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_mage)},
    {MP_ROM_QSTR(MP_QSTR___init__), MP_ROM_PTR(&modmage_key___init___obj)},

    {MP_ROM_QSTR(MP_QSTR_App), MP_ROM_PTR(&modmage_app_type) },
    {MP_ROM_QSTR(MP_QSTR_Scene), MP_ROM_PTR(&modmage_scene_type)},
    {MP_ROM_QSTR(MP_QSTR_SceneManager), MP_ROM_PTR(&modmage_scenemgr_type)},
    {MP_ROM_QSTR(MP_QSTR_Keyboard), MP_ROM_PTR(&modmage_keyboard_type)},
    {MP_ROM_QSTR(MP_QSTR_Event), MP_ROM_PTR(&modmage_event_type)},
    {MP_ROM_QSTR(MP_QSTR_EventBus), MP_ROM_PTR(&modmage_eventbus_type)},
    {MP_ROM_QSTR(MP_QSTR_draw_sprite), MP_ROM_PTR(&modmage_draw_sprite_obj)},
    {MP_ROM_QSTR(MP_QSTR_draw_sprites), MP_ROM_PTR(&modmage_draw_sprites_obj)},
    {MP_ROM_QSTR(MP_QSTR_list_sprites), MP_ROM_PTR(&modmage_list_sprites_obj)}
};

static MP_DEFINE_CONST_DICT(modmage_module_globals, modmage_module_globals_table);

const mp_obj_module_t modmage_module = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t*)&modmage_module_globals
};
