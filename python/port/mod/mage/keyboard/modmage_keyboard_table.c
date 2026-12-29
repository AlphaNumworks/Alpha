#include "py/obj.h"
#include "modmage_keyboard.h"

static MP_DEFINE_CONST_FUN_OBJ_2(modmage_keyboard_press_obj, modmage_keyboard_press);
static MP_DEFINE_CONST_FUN_OBJ_2(modmage_keyboard_release_obj, modmage_keyboard_release);
static MP_DEFINE_CONST_FUN_OBJ_1(modmage_keyboard_update_obj, modmage_keyboard_update);

static const mp_rom_map_elem_t modmage_keyboard_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR_press), MP_ROM_PTR(&modmage_keyboard_press_obj)},
    {MP_ROM_QSTR(MP_QSTR_release), MP_ROM_PTR(&modmage_keyboard_release_obj)},
    {MP_ROM_QSTR(MP_QSTR_update), MP_ROM_PTR(&modmage_keyboard_update_obj)},
};

static MP_DEFINE_CONST_DICT(modmage_keyboard_globals, modmage_keyboard_globals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    modmage_keyboard_type,
    MP_QSTR_Keyboard,
    MP_TYPE_FLAG_NONE,
    make_new,
    modmage_keyboard_make_new,
    locals_dict, &modmage_keyboard_globals
);
