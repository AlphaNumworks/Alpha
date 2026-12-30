#include "ion/timing.h"
#include "kandinsky/ion_context.h"
#include "port.h"
extern "C" {
    #include "mod/mage/events/bus/modmage_eventbus.h"
    #include "mod/mage/keyboard/modmage_keyboard.h"
    #include "helpers.h"
    #include "py/qstr.h"
    #include "py/misc.h"
    #include "py/gc.h"
    #include "modmage_app.h"
    #include "py/obj.h"
    #include "py/runtime.h"
    #include "mod/mage/scenemanager/modmage_scenemgr.h"
}

extern const mp_obj_type_t   modmage_scenemgr_type;
extern const mp_obj_type_t   modmage_keyboard_type;
extern const mp_obj_type_t   modmage_eventbus_type;

/**
 * @brief The App class basicaly
 */
typedef struct modmage_app_obj_s {

    mp_obj_base_t base;                  //!< The base, idk what is that for ...
    mp_obj_t      scenemgr;              //!< Scene manager bro
    mp_obj_t      keyboard;              //!< Keyboard
    mp_obj_t      events;                //!< Event bus
    mp_obj_t      context;               //!< Context (custom data)
    bool          is_running = false;    //!< Is the app running
    bool          debug      = false;    //!< Is the app in debug mode
    int           tickrate   = 30;       //!< The desired tickrate
    float         frame_time = 1.0 / 30; //!< The tickrate

} modmage_app_obj_t;

mp_obj_t modmage_app_make_new(
    const mp_obj_type_t *type,
    size_t n_args,
    size_t n_kw,
    const mp_obj_t *args
)
{
    mp_arg_check_num(n_args, n_kw, 0, 1, false);

    modmage_app_obj_t* thus = mp_obj_malloc(modmage_app_obj_t, type);
    thus->is_running = false;
    thus->tickrate   = 30;
    thus->frame_time = 1.0 / 30;
    thus->debug     = (n_args > 0 && args[0] == mp_const_true);
    thus->scenemgr   = modmage_scenemgr_make_new(&modmage_scenemgr_type, 0, 0, NULL);
    thus->keyboard   = modmage_keyboard_make_new(&modmage_keyboard_type, 0, 0, NULL);
    thus->events     = modmage_eventbus_make_new(&modmage_eventbus_type, 0, 0, NULL);
    thus->context    = mp_obj_new_dict(0);
    return MP_OBJ_FROM_PTR(thus);
}

void modmage_app_attributes(
    mp_obj_t thus_obj,
    qstr attribute,
    mp_obj_t *dest
) {
    modmage_app_obj_t *app = (modmage_app_obj_t *)MP_OBJ_TO_PTR(thus_obj);

    if (dest[0] != MP_OBJ_NULL) return;

    if (attribute == MP_QSTR_scenes) {
        dest[0] = app->scenemgr;
    } else if (attribute == MP_QSTR_keyboard) {
        dest[0] = app->keyboard;
    } else if (attribute == MP_QSTR_events) {
        dest[0] = app->events;
    } else if (attribute == MP_QSTR_context) {
        dest[0] = app->context;
    } else {
        dest[1] = MP_OBJ_SENTINEL;
    }
}

mp_obj_t modmage_app_set_tickrate(
    mp_obj_t thus_obj,
    mp_obj_t tickrate
)
{
    modmage_app_obj_t *thus = (modmage_app_obj_t*)thus_obj;

    double new_tickrate = mp_obj_get_int(tickrate);

    if (new_tickrate <= 0) {
        return mp_obj_new_int(thus->tickrate);
    }

    thus->tickrate   = new_tickrate;
    thus->frame_time = 1.0 / new_tickrate;
    return mp_obj_new_int(thus->tickrate);
}

mp_obj_t modmage_app_run(
    mp_obj_t thus_obj
)
{
    modmage_app_obj_t* thus = (modmage_app_obj_t*)MP_OBJ_TO_PTR(thus_obj);
    mp_obj_t scene;
    mp_obj_t dest[3];
    double ts      = Ion::Timing::millis() / 1000.0;
    double last_ts = ts;
    uint64_t t_update = 0, t_render = 0, worst = 0, worst_shown = 0;
    int frames = 0;

    thus->is_running = true;
    while (thus->is_running) {
        last_ts = ts;
        ts = Ion::Timing::millis() / 1000.0;

        modmage_keyboard_update(thus->keyboard);
        mp_handle_pending(MP_HANDLE_PENDING_CALLBACKS_AND_EXCEPTIONS);

        scene = modmage_scenemgr_current(thus->scenemgr);

        if (scene == mp_const_none) break;

        uint64_t t0 = Ion::Timing::millis();
        mp_load_method(scene, MP_QSTR_update, dest);
        dest[2] = thus_obj;
        mp_call_method_n_kw(1, 0, dest);
        uint64_t t1 = Ion::Timing::millis();

        mp_load_method(scene, MP_QSTR_render, dest);
        mp_call_method_n_kw(0, 0, dest);
        uint64_t t2 = Ion::Timing::millis();

        if (thus->debug) {
            // NOTE: Compute times for render(), update() (current scene) and show worst frame
            t_update = t1 - t0;
            t_render = t2 - t1;
            if (t2 - t0 > worst) {
                worst = t2 - t0;
            }
            ++frames;
            if (frames >= 60) {
                worst_shown = worst;
                worst = 0;
                frames = 0;
            }

            double dt = ts - last_ts;
            const KDFont *font = KDFont::SmallFont;
            VSTR_FIXED(fps_str, 24);
            vstr_printf(&fps_str, "FPS: %d / %d", dt > 0 ? (int)(1.0 / dt + 0.5) : 0, thus->tickrate);
            KDIonContext::sharedContext()->drawString(vstr_null_terminated_str(&fps_str), KDPoint(0, 0), font);

            gc_info_t gc;
            gc_info(&gc);
            VSTR_FIXED(gc_str, 32);
            vstr_printf(&gc_str, "GC: %dK / %dK (%d%%)", (int)(gc.used / 1024), (int)(gc.total / 1024), gc.total ? (int)(gc.used * 100 / gc.total) : 0);
            KDIonContext::sharedContext()->drawString(vstr_null_terminated_str(&gc_str), KDPoint(0, font->glyphSize().height()), font);

            VSTR_FIXED(current_scene_str, 32 + 8);
            vstr_printf(&current_scene_str, "Scene: %.*s", 32, mp_obj_get_type_str(scene));
            KDIonContext::sharedContext()->drawString(vstr_null_terminated_str(&current_scene_str), KDPoint(0, font->glyphSize().height() * 2), font);

            VSTR_FIXED(t_str, 32);
            vstr_printf(&t_str, "U:%dms R:%dms W:%dms", (int)t_update, (int)t_render, (int)worst_shown);
            KDIonContext::sharedContext()->drawString(vstr_null_terminated_str(&t_str), KDPoint(0, font->glyphSize().height() * 3), font);
        }

        double elapsed = (Ion::Timing::millis() / 1000.0) - ts;
        double waiting = thus->frame_time - elapsed;
        if (waiting > 0) {
            // NOTE:: Previous function scaned again
            Ion::Timing::msleep(1000 * waiting);
        }
    }
    return mp_const_none;
}
