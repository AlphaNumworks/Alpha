#include "py/obj.h"
#include "modmage_event.h"

static const mp_rom_map_elem_t modmage_event_globals_table[] = {};

static MP_DEFINE_CONST_DICT(modmage_event_globals, modmage_event_globals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    modmage_event_type,
    MP_QSTR_Event,
    MP_TYPE_FLAG_NONE,
    make_new,
    (const void *)modmage_event_make_new,
    attr,
    (const void *)modmage_event_attributes,
    locals_dict, &modmage_event_globals
);
