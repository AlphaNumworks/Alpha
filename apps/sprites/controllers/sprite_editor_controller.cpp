#include "sprite_editor_controller.hpp"
#include "apps/sprites/views/shape/Circle.hpp"
#include <algorithm>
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
        m_view.cancelSelection();
    }

    const char * SpriteEditorController::title()
    {
        return m_sprite.fullName();
    }

    bool SpriteEditorController::handleEvent(Ion::Events::Event evt)
    {
        using Focus = CanvaView::Focus;
        if (evt == Ion::Events::Back) {
            // cancel the first point before leaving the editor
            if (m_view.cancelSelection()) {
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
                    if (m_view.tool() == CanvaView::Tool::Pix) {
                        paintPixel(m_actualColor);
                    } else {
                        selectShapePoint(evt == Ion::Events::OK);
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
            if (m_view.focus() == Focus::Canvas && !m_view.cancelSelection()) {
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

    void SpriteEditorController::selectShapePoint(bool filled)
    {
        const KDRect selection = m_view.selectionAtCursor();
        if (selection.isEmpty()) {
            // start the selection if it wasn't started yet
            m_view.startSelection();
            return;
        }

        const int stride = CanvaView::k_numberOfPixels;
        if (m_view.tool() == CanvaView::Tool::Circle) {
            if (filled) {
                fillCircle(selection);
            } else {
                plotCircle(m_view.selectionStart(), m_view.circleRadius(), [&](KDPoint point) {
                    if (selection.contains(point)) {
                        m_buff[point.y() * stride + point.x()] = m_actualColor;
                    }
                });
            }
        } else {
            // ok: fills; exe: outline only
            for (int y = selection.top(); y <= selection.bottom(); ++y) {
                uint8_t * row = m_buff + y * stride;
                if (filled || y == selection.top() || y == selection.bottom()) {
                    memset(row + selection.left(), m_actualColor, selection.width());
                } else {
                    row[selection.left()] = m_actualColor;
                    row[selection.right()] = m_actualColor;
                }
            }
        }
        // drop the selection
        m_view.cancelSelection();
        m_view.reloadCells(selection);
    }

    void SpriteEditorController::fillCircle(KDRect selection)
    {
        constexpr int stride = CanvaView::k_numberOfPixels;
        const KDPoint center = m_view.selectionStart();
        int halfWidths[stride] = {};
        plotCircle(center, m_view.circleRadius(), [&](KDPoint point) {
            const int y = point.y();
            if (y >= selection.top() && y <= selection.bottom()) {
                halfWidths[y] = std::max(halfWidths[y], point.x() - center.x());
            }
        });

        for (int y = selection.top(); y <= selection.bottom(); ++y) {
            const int left = std::max<int>(selection.left(), center.x() - halfWidths[y]);
            const int right = std::min<int>(selection.right(), center.x() + halfWidths[y]);
            memset(m_buff + y * stride + left, m_actualColor, right - left + 1);
        }
    }

    void SpriteEditorController::save(void)
    {
        assert(!m_sprite.isNull());
        Sprite::Data d = m_sprite.value();
        memcpy((char *)d.buffer, m_buff, d.size);
    }

}
