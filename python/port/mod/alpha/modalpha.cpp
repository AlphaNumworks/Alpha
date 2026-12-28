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

// FIXME: Maybe there a cleanier way to handle this, without creating a new struct ?
struct SpriteDrawData {
    Sprites::Sprite::Data data;
    KDRect rect;
    unsigned int scale;
};

// resolve the sprite and its destination
static SpriteDrawData prepare_sprite(mp_obj_t nameo, mp_obj_t xo, mp_obj_t yo, unsigned int scaleo)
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

    return {s.value(), KDRect(x, y, 16 * scaleo, 16 * scaleo), scaleo};
}

// draw the sprite in the given rect && blend it with the others pixels
static void draw_sprite_basic(Sprites::Sprite::Data d, KDRect rect, int scale)
{
    size_t buffer_size = 16 * scale * 16 * scale;
    KDColor pixels[buffer_size];

    KDIonContext::sharedContext()->getPixels(rect, pixels);

    KDColor c1;
    KDColor c2;
    uint8_t a;

    // Au cas ou pour scale=1 on va dans l'ancienne boucle
    if (scale > 1) {
        for (size_t y = 0; y < 16; ++y) {
            for (size_t x = 0; x < 16; ++x) {
                // Semble un peu lent...
                a = (uint8_t)((((uint8_t*)d.buffer)[y * 16 + x]) & 0x03);
                if (a == 0) continue;
                c2 = Sprites::CanvaView::toKDColor(((uint8_t *)d.buffer)[y * 16 + x]);
                for (size_t j = 0; j < scale; ++j) {
                    for (size_t i = 0; i < scale; ++i) {
                        c1 = pixels[(y * scale + j) * (16 * scale) + x * scale + i];
                        pixels[(y * scale + j) * (16 * scale) + x * scale + i] = KDColor::blend(c2, c1, (uint8_t)(a * 85));
                    }
                }
            }
        }
    } else {
        for (size_t i = 0; i < buffer_size; ++i) {
            c1 = pixels[i];
            c2 = Sprites::CanvaView::toKDColor(((uint8_t *)d.buffer)[i]);
            a = (uint8_t)((((uint8_t*)d.buffer)[i]) & 0x03);
            pixels[i] = KDColor::blend(c2, c1, (uint8_t)(a * 85));
        }
    }

    KDIonContext::sharedContext()->fillRectWithPixels(rect, pixels, nullptr);
}

// python interface: draw one sprite
mp_obj_t modalpha_draw_sprite(size_t nargs, const mp_obj_t *args)
// mp_obj_t modalpha_draw_sprite(mp_obj_t nameo, mp_obj_t xo, mp_obj_t yo)
{
    mp_obj_t nameo = args[0];
    mp_obj_t xo = args[1];
    mp_obj_t yo = args[2];

    unsigned int scaleo = nargs > 3 ? (unsigned int)mp_obj_get_int(args[3]) : 1u;

    // Plus que 4 = big memory boum ??
    if (scaleo > 4) scaleo = 4;

    SpriteDrawData sprite = prepare_sprite(nameo, xo, yo, scaleo);
    MicroPython::ExecutionEnvironment::currentExecutionEnvironment()->displaySandbox();
    draw_sprite_basic(sprite.data, sprite.rect, scaleo);
    return mp_const_none;
}

// python interface: draw a list of sprites
mp_obj_t modalpha_draw_sprites(mp_obj_t sprites)
{
    mp_obj_iter_buf_t iterBuffer;
    mp_obj_t iterator = mp_getiter(sprites, &iterBuffer);
    mp_obj_t item;
    mp_obj_t *args;

    // NOTE: Assuming there is at least one element - too much "if" statements may consume extra CPU cycles
    MicroPython::ExecutionEnvironment::currentExecutionEnvironment()->displaySandbox();
    while ((item = mp_iternext(iterator)) != MP_OBJ_STOP_ITERATION) {
        mp_obj_get_array_fixed_n(item, 3, &args);
        SpriteDrawData sprite = prepare_sprite(args[0], args[1], args[2], 1);
        draw_sprite_basic(sprite.data, sprite.rect, 1);
    }
    return mp_const_none;
}

mp_obj_t modalpha_list_sprites(void)
{
    mp_obj_t l = mp_obj_new_list(0, nullptr);
    Sprites::Sprite s;

    for (int i = 0; i < Sprites::SpriteStore::NumberOfSprites(); ++i) {
        s = Sprites::SpriteStore::spriteAtIdx(i);
        mp_obj_t str = mp_obj_new_str(s.fullName(), strlen(s.fullName()) - (Sprites::SpriteStore::k_spriteExtensionLength + 1));
        mp_obj_list_append(l, str);
    }
    return l;
}
