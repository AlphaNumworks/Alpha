#include "modmage_eventbus.h"
#include "py/obj.h"
#include "py/qstr.h"

static MP_DEFINE_CONST_FUN_OBJ_KW(modmage_eventbus_dispatch_obj, 2, modmage_eventbus_dispatch);
static MP_DEFINE_CONST_FUN_OBJ_KW(modmage_eventbus_subscribe_obj, 2, modmage_eventbus_subscribe);
static MP_DEFINE_CONST_FUN_OBJ_1(modmage_eventbus_clear_obj, modmage_eventbus_clear);

MP_DEFINE_CONST_FUN_OBJ_1(modmage_sub_priority_obj, modmage_sub_priority);

static const mp_rom_map_elem_t modmage_eventbus_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR_dispatch), MP_ROM_PTR(&modmage_eventbus_dispatch_obj)},
    {MP_ROM_QSTR(MP_QSTR_subscribe), MP_ROM_PTR(&modmage_eventbus_subscribe_obj)},
    {MP_ROM_QSTR(MP_QSTR_clear), MP_ROM_PTR(&modmage_eventbus_clear_obj)}
};

static MP_DEFINE_CONST_DICT(modmage_eventbus_globals, modmage_eventbus_globals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    modmage_eventbus_type,
    MP_QSTR_EventBus,
    MP_TYPE_FLAG_NONE,
    make_new,
    (const void *)modmage_eventbus_make_new,
    locals_dict, &modmage_eventbus_globals
);
