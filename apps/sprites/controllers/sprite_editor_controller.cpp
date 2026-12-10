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
        m_view.cancelRectangle();
    }

    const char * SpriteEditorController::title()
    {
        return m_sprite.fullName();
    }

    bool SpriteEditorController::handleEvent(Ion::Events::Event evt)
    {
        using Focus = CanvaView::Focus;
        if (evt == Ion::Events::Back) {
            // cancel the first point befre leaving the editor
            if (m_view.cancelRectangle()) {
                return true;
            }
            save();
            return false;
        }
        if (evt == Ion::Events::Sto) {
            save();
            return true;
        }
        if (evt == Ion::Events::OK || evt == Ion::Events::EXE) {
            switch (m_view.focus()) {
                case Focus::Canvas:
                    if (m_view.tool() == CanvaView::Tool::Rect) {
                        // ok: fills; exe: outline only
                        selectRectangleCorner(evt == Ion::Events::OK);
                    } else {
                        paintPixel(m_actualColor);
                    }
                    break;
                case Focus::Palette:
                    m_actualColor = m_view.color();
                    m_view.setFocus(Focus::Canvas);
                    break;
                case Focus::Tools:
                    m_view.selectTool();
                    break;
            }
            return true;
        }
        if (evt == Ion::Events::Backspace) {
            if (m_view.focus() == Focus::Canvas && !m_view.cancelRectangle()) {
                paintPixel(CanvaView::k_alphaColor);
            }
            return m_view.focus() == Focus::Canvas;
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
            switch (m_view.focus()) {
                case Focus::Canvas:
                    m_view.setFocus(Focus::Palette);
                    break;
                case Focus::Palette:
                    m_view.setFocus(Focus::Tools);
                    break;
                case Focus::Tools:
                    m_view.setFocus(Focus::Canvas);
                    break;
            }
            return true;
        }
        return false;
    }

    void SpriteEditorController::moveCursor(int x, int y)
    {
        using Focus = CanvaView::Focus;
        switch (m_view.focus()) {
            case Focus::Palette:
                m_view.movePaletteByOffset(x, y);
                return;
            case Focus::Tools:
                if (x != 0) {
                    m_view.moveToolCursor(x);
                }
                return;
            case Focus::Canvas:
                m_view.moveCursorByOffset(x, y);
                break;
        }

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
        if (m_view.tool() != CanvaView::Tool::Pix) {
            return;
        }
        m_buff[m_view.cursorY() * CanvaView::k_numberOfPixels + m_view.cursorX()] = color;
        m_view.reloadOnCursor();
    }

    void SpriteEditorController::selectRectangleCorner(bool filled)
    {
        const KDRect rectangle = m_view.rectangleAtCursor();
        if (rectangle.isEmpty()) {
            // start the rectangle selection if it wasn't started yet
            m_view.startRectangle();
            return;
        }

        const int stride = CanvaView::k_numberOfPixels;
        for (int y = rectangle.top(); y <= rectangle.bottom(); ++y) {
            uint8_t * row = m_buff + y * stride;
            if (filled || y == rectangle.top() || y == rectangle.bottom()) {
                memset(row + rectangle.left(), m_actualColor, rectangle.width());
            } else {
                row[rectangle.left()] = m_actualColor;
                row[rectangle.right()] = m_actualColor;
            }
        }
        // dropthe selection 
        m_view.cancelRectangle();
        m_view.reloadCells(rectangle);
    }

    void SpriteEditorController::save(void)
    {
        assert(!m_sprite.isNull());
        Sprite::Data d = m_sprite.value();
        memcpy((char *)d.buffer, m_buff, d.size);
    }

}
