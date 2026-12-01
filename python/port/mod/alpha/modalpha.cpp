#include "apps/sprites/store/sprite_store.hpp"
#include "apps/sprites/views/CanvaView.hpp"
#include "port.h"
#include "apps/sprites/sprite/sprite.h"

extern "C" {
    #include "modalpha.h"
    #include "py/runtime.h"
}

mp_obj_t modalpha___init__() {
    return mp_const_none;
}

mp_obj_t modalpha_draw_sprite(mp_obj_t nameo, mp_obj_t xo, mp_obj_t yo)
{
    size_t len;
    const char * name = mp_obj_str_get_data(nameo, &len);
    Sprites::Sprite s = Sprites::SpriteStore::SpriteNamed(name);

    if (s.isNull()) {
        MicroPython::ExecutionEnvironment::currentExecutionEnvironment()->hideAnyDisplayedViewController();
        mp_printf(&mp_plat_print, "Cannot find sprite : %s\n", name);
        mp_raise_OSError(2);
    }

    int x = mp_obj_get_int(xo);
    int y = mp_obj_get_int(yo);

    // NOTE: memcpy into a KDColor get a 2 sprites cause sizeof(uint16_t) == 2
    Sprites::Sprite::Data d = s.value();

    KDRect rect(x, y, 16, 16);
    MicroPython::ExecutionEnvironment::currentExecutionEnvironment()->displaySandbox();
    KDColor pixels[256];

    KDIonContext::sharedContext()->getPixels(rect, pixels);

    KDColor c1;
    KDColor c2;
    uint8_t a;
    for (size_t i = 0; i < 256; ++i) {
        c1 = pixels[i];
        c2 = Sprites::CanvaView::toKDColor(((uint8_t *)d.buffer)[i]);
        a = (uint8_t)((((uint8_t*)d.buffer)[i]) & 0x03);
        pixels[i] = KDColor::blend(c2, c1, (uint8_t)(a * 85));
    }

    KDIonContext::sharedContext()->fillRectWithPixels(rect, pixels, nullptr);

    return mp_const_none;
}

mp_obj_t modalpha_draw_sprites(mp_obj_t sprites)
{
    mp_obj_iter_buf_t iterBuffer;
    mp_obj_t iterator = mp_getiter(sprites, &iterBuffer);
    mp_obj_t item;
    while ((item = mp_iternext(iterator)) != MP_OBJ_STOP_ITERATION) {
        mp_obj_t * sprite;
        mp_obj_get_array_fixed_n(item, 3, &sprite);
        modalpha_draw_sprite(sprite[0], sprite[1], sprite[2]);
    }
    return mp_const_none;
}
