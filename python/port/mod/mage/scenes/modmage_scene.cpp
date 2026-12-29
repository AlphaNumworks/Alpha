extern "C" {
    #include "py/runtime.h"
    #include "modmage_scene.h"
    #include <py/obj.h>
    #include "mod/mage/events/bus/modmage_eventbus.h"
}

typedef struct modmage_scene_obj_s {

    mp_obj_base_t base;
    bool          is_dirty;

} modmage_scene_obj_t;

mp_obj_t modmage_scene_make_new(
    const mp_obj_type_t *type,
    size_t n_args,
    size_t n_kw,
    const mp_obj_t *args
)
{
    mp_arg_check_num(n_args, n_kw, 0, 0, false);
    modmage_scene_obj_t* thus = mp_obj_malloc(modmage_scene_obj_t, type);
    thus->is_dirty = false;
    return MP_OBJ_FROM_PTR(thus);
}

mp_obj_t modmage_scene_mark_dirty(
    mp_obj_t thus_obj
)
{
    modmage_scene_obj_t* thus = (modmage_scene_obj_t*)MP_OBJ_TO_PTR(thus_obj);

    thus->is_dirty = true;
    return mp_const_none;
}

mp_obj_t modmage_scene_is_dirty(
    mp_obj_t thus_obj
)
{
    modmage_scene_obj_t *thus = (modmage_scene_obj_t *)MP_OBJ_TO_PTR(thus_obj);
    return mp_obj_new_bool(thus->is_dirty);
}

mp_obj_t modmage_scene_mark_clean(
    mp_obj_t thus_obj
)
{
    modmage_scene_obj_t* thus = (modmage_scene_obj_t*)MP_OBJ_TO_PTR(thus_obj);

    thus->is_dirty = false;
    return mp_const_none;
}

mp_obj_t modmage_scene_update(
    mp_obj_t thus_obj,
    mp_obj_t app_obj
)
{
    return mp_const_none;
}

mp_obj_t modmage_scene_render(
    mp_obj_t thus_obj
)
{
    modmage_scene_mark_clean(thus_obj);
    return mp_const_none;
}

mp_obj_t modmage_scene_on_start(
    mp_obj_t thus_obj,
    mp_obj_t app_obj
)
{
    modmage_scene_mark_dirty(thus_obj);
    return mp_const_none;
}

mp_obj_t modmage_scene_on_dispose(
    mp_obj_t thus_obj,
    mp_obj_t app_obj
)
{
    mp_obj_t events = mp_load_attr(app_obj, MP_QSTR_events);

    modmage_eventbus_clear(events);

    return mp_const_none;
}
