#include "modmage_app.h"
#include "py/obj.h"

static MP_DEFINE_CONST_FUN_OBJ_1(modmage_app_run_obj, modmage_app_run);
static MP_DEFINE_CONST_FUN_OBJ_2(modmage_app_set_tickrate_obj, modmage_app_set_tickrate);

static const mp_rom_map_elem_t modmage_app_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR_run), MP_ROM_PTR(&modmage_app_run_obj)},
    {MP_ROM_QSTR(MP_QSTR_set_tickrate), MP_ROM_PTR(&modmage_app_set_tickrate_obj)}
};

static MP_DEFINE_CONST_DICT(modmage_app_globals, modmage_app_globals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    modmage_app_type,
    MP_QSTR_App,
    MP_TYPE_FLAG_NONE,
    make_new,
    (const void *)modmage_app_make_new,
    attr,
    (const void *)modmage_app_attributes,
    locals_dict, &modmage_app_globals
);
