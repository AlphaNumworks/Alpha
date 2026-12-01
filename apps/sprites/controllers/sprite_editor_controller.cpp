#include "sprite_editor_controller.hpp"
#include <ion/keyboard.h>
#include <string.h>

namespace Sprites
{

    SpriteEditorController::SpriteEditorController(
        // None
    ) : ViewController(nullptr),
        m_view(m_buff)
    {
        // Init goes brr
    }

    void SpriteEditorController::setSprite(Sprite sprite)
    {
        assert(!sprite.isNull());
        m_sprite = sprite;
        Sprite::Data d = sprite.value();
        memcpy(m_buff, d.buffer, d.size);
    }

    const char * SpriteEditorController::title()
    {
        return m_sprite.fullName();
    }

    bool SpriteEditorController::handleEvent(Ion::Events::Event evt)
    {
        if (evt == Ion::Events::Back) {
            save();
            return false;
        }
        if (evt == Ion::Events::Sto) {
            save();
            return true;
        }
        if (evt == Ion::Events::OK || evt == Ion::Events::EXE) {
            if (!m_inPalette) {
                paintPixel(m_actualColor);
            } else {
                m_actualColor = m_view.color();
                m_inPalette = !m_inPalette;
            }
            return true;
        }
        if (evt == Ion::Events::Backspace) {
            if (!m_inPalette) {
                paintPixel(CanvaView::k_alphaColor);
                return true;
            }
            return false;
        }
        if (evt == Ion::Events::Down) {
            this->moveCursor(0, 1);
            return true;
        } else if (evt == Ion::Events::Up) {
            this->moveCursor(0, -1);
            return true;
        }
        if (evt == Ion::Events::Left) {
            this->moveCursor(-1, 0);
            return true;
        } else if (evt == Ion::Events::Right) {
            this->moveCursor(1, 0);
            return true;
        }
        if (evt == Ion::Events::Toolbox) {
            m_inPalette = !m_inPalette;
            return true;
        }
        return false;
    }

    void SpriteEditorController::moveCursor(int x, int y)
    {
        if (m_inPalette) {
            m_view.movePaletteByOffset(x, y);
            return;
        }

        m_view.moveCursorByOffset(x, y);
        // NOTE: Paint on cursor move
        const Ion::Keyboard::State keys = Ion::Keyboard::scan();
        if (keys.keyDown(Ion::Keyboard::Key::Backspace)) {
            paintPixel(CanvaView::k_alphaColor);
        } else if (keys.keyDown(Ion::Keyboard::Key::OK) || keys.keyDown(Ion::Keyboard::Key::EXE)) {
            paintPixel(m_actualColor);
        }
    }

    void SpriteEditorController::paintPixel(uint8_t color)
    {
        m_buff[m_view.cursorY() * CanvaView::k_pixelSize + m_view.cursorX()] = color;
        m_view.reloadOnCursor();
    }

    void SpriteEditorController::save(void)
    {
        assert(!m_sprite.isNull());
        Sprite::Data d = m_sprite.value();
        memcpy((char *)d.buffer, m_buff, d.size);
    }

}
