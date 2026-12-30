#include "CanvaView.hpp"
#include "shape/Circle.hpp"
#include "kandinsky/color.h"
#include "kandinsky/font.h"
#include "kandinsky/point.h"
#include "kandinsky/rect.h"
#include <escher/palette.h>

extern "C" {
    #include "py/misc.h"
}
#include <algorithm>

namespace Sprites
{
    constexpr CanvaView::Tool k_tools[] = {
        CanvaView::Tool::Pix, CanvaView::Tool::Rect, CanvaView::Tool::Circle
    };
    constexpr int k_toolCount      = sizeof(k_tools) / sizeof(k_tools[0]);
    constexpr int k_toolCellSize   = 30;
    constexpr int k_menuTop        = CanvaView::k_previewOffsetY
        + CanvaView::k_previewNumberOfCells * CanvaView::k_previewCellSize + 20;

    constexpr uint8_t CanvaView::k_paletteOrder[64];

    CanvaView::CanvaView(const uint8_t * pxs) : m_buff(pxs)
    {
        // Aha
    }

    static void clearBackground(KDContext *ctx, KDRect rect,
        const KDRect *excluded, int count)
    {
        // check every pixel in the rect and fill it with gray
        // if it's not in any of the excluded rectangles
        for (int y = rect.top(); y <= rect.bottom(); y++) {
            int x = rect.left();

            while (x <= rect.right()) {
                int next = rect.right() + 1;
                bool s = false;

                // check if the current pixel is in any of the excluded rectangles
                for (int i = 0; i < count; i++) {
                    const KDRect &r = excluded[i];

                    if (y < r.top() || y > r.bottom())
                        continue;

                    if (x >= r.left() && x <= r.right()) {
                        x = r.right() + 1;
                        s = true; // the current pixel is in an excluded rectangle
                        break;
                    }

                    if (r.left() > x)
                        next = std::min<int>(next, r.left());
                }

                if (s) // skip, elseways draw the rectangle
                    continue;

                ctx->fillRect(
                    KDRect(x, y, next - x, 1),
                    Palette::GrayBright
                );

                x = next;
            }
        }
    }

    void CanvaView::drawRect(KDContext * ctx, KDRect rect) const
    {
        KDCoordinate h = m_pixelCellSize / 2;

        //  to get the size of the font
        const auto *font = KDFont::ItalicSmallFont;

        // tab of everything that should not be cleared
        const KDRect excluded[] = {
            canvasRect(KDRect(0, 0, 16, 16)), // canva itslef
            KDRect(k_paletteOffsetX, 0, 112, 112), // palette
            KDRect(k_previewOffsetX - 1, k_previewOffsetY - 1, 18, 18), // preview 
            KDRect(KDPoint(k_previewOffsetX, k_previewOffsetY - 15), font->stringSize("prwv")), // preview text
            KDRect(KDPoint(k_previewOffsetX + 80, k_previewOffsetY), font->stringSize("x: 00")), // coords x 
            KDRect(KDPoint(k_previewOffsetX + 80, k_previewOffsetY + 15), font->stringSize("y: 00")), // coords y
            toolCell(Tool::Pix),// Tools (return KDRect)
            toolCell(Tool::Rect),
            toolCell(Tool::Circle)
        };

        // NOTE: Clear background of everything that is not the canvas, palette, preview, coordinates or tools
        clearBackground(ctx, rect, excluded, sizeof(excluded) / sizeof(excluded[0]));

        // NOTE: Draw editor
        for (int y = 0; y < k_numberOfPixels; ++y) {
            for (int x = 0; x < k_numberOfPixels; ++x) {
                uint8_t cuint = m_buff[y * k_numberOfPixels + x];

                KDRect r = cellAt(x, y, 0, 0);

                if ((cuint & 3) == 0) {
                    ctx->fillRect(r, KDColorWhite);
                    ctx->fillRect(KDRect(r.x(), r.y(), h, h), Palette::GrayBright);
                    ctx->fillRect(KDRect(r.x() + h, r.y() + h, h, h), Palette::GrayBright);
                } else {
                    ctx->fillRect(r, toKDColor(cuint));
                }
            }
        }

        // palette
        for (size_t y = 0; y < k_paletteNumberOfCells; ++y) {
            for (size_t x = 0; x < k_paletteNumberOfCells; ++x) {
                ctx->fillRect(paletteAt(x, y), toKDColor((k_paletteOrder[y * k_paletteNumberOfCells + x] << 2) | 3));
            }
        }

        ctx->drawString("prwv", KDPoint(k_previewOffsetX, k_previewOffsetY - 15), KDFont::ItalicSmallFont, KDColorBlack, Palette::GrayBright);
        ctx->strokeRect(KDRect(k_previewOffsetX - 1, k_previewOffsetY - 1, k_previewNumberOfCells * k_previewCellSize + 2, k_previewNumberOfCells * k_previewCellSize + 2), KDColorBlack);
        // NOTE: Draw preview
        for (size_t y = 0; y < k_previewNumberOfCells; ++y) {
            for (size_t x = 0; x < k_previewNumberOfCells; ++x) {
                uint8_t cuint = m_buff[y * k_numberOfPixels + x];
                if ((cuint & 3) == 0) {
                    // NOTE: redraw trans pixels to rm previously drawn colors
                    ctx->setPixel(
                        KDPoint(x + k_previewOffsetX, y + k_previewOffsetY),
                        Palette::GrayBright
                    );
                    continue;
                }
                ctx->setPixel(KDPoint(x + k_previewOffsetX, y + k_previewOffsetY), toKDColor(cuint));
            }
        }

        // NOTE: Draw x, y
        VSTR_FIXED(str, 8);
        vstr_printf(&str, "x: %02d", this->m_x);
        ctx->drawString(vstr_null_terminated_str(&str), KDPoint(k_previewOffsetX + 80, k_previewOffsetY), KDFont::ItalicSmallFont, KDColorBlack, Palette::GrayBright);

        vstr_reset(&str);
        vstr_printf(&str, "y: %02d", this->m_y);
        ctx->drawString(vstr_null_terminated_str(&str), KDPoint(k_previewOffsetX + 80, k_previewOffsetY + 15), KDFont::ItalicSmallFont, KDColorBlack, Palette::GrayBright);

        // toolboxs
        for (Tool tool : k_tools) {
            const KDRect cell = toolCell(tool);
            const bool focused = m_focus == Focus::Tools && tool == m_toolCursor;
            const KDColor border = focused ? KDColorBlack : Palette::GrayDark;
            ctx->fillRect(cell, tool == m_tool ? Palette::Select : KDColorWhite);
            ctx->strokeRect(cell, border);
            if (focused) {
                ctx->strokeRect(KDRect(cell.x() + 1, cell.y() + 1, cell.width() - 2, cell.height() - 2), border);
            }

            const KDCoordinate x = cell.x() + cell.width() / 2;
            const KDCoordinate y = cell.y() + cell.height() / 2;
            switch (tool) {
                case Tool::Pix:
                    ctx->fillRect(KDRect(x - 3, y - 3, 6, 6), KDColorBlack); // pixel
                    break;
                case Tool::Rect:
                    ctx->strokeRect(KDRect(x - 7, y - 5, 14, 10), KDColorBlack); // rectangle
                    break;
                case Tool::Circle:
                    ctx->drawCircle(KDPoint(x, y), 6, KDColorBlack); // circle
                    break;
            }
        }

        // selection preview
        if (m_selectionInProgress) {
            const KDRect selection = selectionAtCursor();
            if (m_tool == Tool::Circle) {
                plotCircle(m_selectionStart, circleRadius(), [&](KDPoint point) {
                    if (selection.contains(point)) {
                        const KDRect cell = cellAt(point.x(), point.y());
                        ctx->strokeRect(cell, KDColorBlack);
                        ctx->strokeRect(KDRect(cell.x() + 1, cell.y() + 1, cell.width() - 2, cell.height() - 2), KDColorWhite);
                    }
                });
            } else {
                const KDRect preview = canvasRect(selection);
                ctx->strokeRect(preview, KDColorBlack);
                ctx->strokeRect(KDRect(preview.x() + 1, preview.y() + 1, preview.width() - 2, preview.height() - 2), KDColorWhite);
            }

            // NOTE: Keep the starting point visible while the cursor moves
            const KDRect anchor = cellAt(m_selectionStart.x(), m_selectionStart.y());
            const KDCoordinate x = anchor.x() + anchor.width() / 2;
            const KDCoordinate y = anchor.y() + anchor.height() / 2;
            ctx->fillRect(KDRect(x - 3, y - 3, 6, 6), KDColorBlack);
            ctx->fillRect(KDRect(x - 2, y - 2, 4, 4), KDColorWhite);
        }

        if (m_focus != Focus::Tools) {
            const KDRect cursor = m_focus == Focus::Canvas ? cellAt(m_x, m_y) : paletteAt(m_px, m_py);
            ctx->strokeRect(cursor, KDColorBlack);
            ctx->strokeRect(KDRect(cursor.x() + 1, cursor.y() + 1, cursor.width() - 2, cursor.height() - 2), KDColorWhite);
        }
    }

    void CanvaView::setFocus(Focus focus)
    {
        if (focus != Focus::Canvas) {
            m_selectionInProgress = false;
        }
        m_focus = focus;
        if (focus == Focus::Tools) {
            m_toolCursor = m_tool;
        }
        markRectAsDirty(bounds());
    }

    void CanvaView::moveToolCursor(int offsetX)
    {
        markRectAsDirty(toolCell(m_toolCursor));
        const int nextIndex = (static_cast<int>(m_toolCursor) + offsetX + k_toolCount) % k_toolCount;
        m_toolCursor = k_tools[nextIndex];
        markRectAsDirty(toolCell(m_toolCursor));
    }

    void CanvaView::selectTool()
    {
        m_tool = m_toolCursor;
        setFocus(Focus::Canvas);
    }

    KDRect CanvaView::toolCell(Tool tool) const
    {
        constexpr int paletteWidth = k_paletteNumberOfCells * k_paletteCellSize;
        constexpr int cellGap = (paletteWidth - k_toolCount * k_toolCellSize) / (k_toolCount - 1);
        return KDRect(
            k_paletteOffsetX + static_cast<int>(tool) * (k_toolCellSize + cellGap),
            k_menuTop,
            k_toolCellSize,
            k_toolCellSize
        );
    }

    void CanvaView::moveCursorByOffset(int offsetX, int offsetY)
    {
        const KDRect oldCursor = m_selectionInProgress ? canvasRect(selectionAtCursor()) : cellAt(m_x, m_y);
        m_x += offsetX;
        m_y += offsetY;
        if (m_x < 0) m_x = k_numberOfPixels - 1;
        else if (m_x >= k_numberOfPixels) m_x = 0;
        if (m_y < 0) m_y = k_numberOfPixels - 1;
        else if (m_y >= k_numberOfPixels) m_y = 0;

        // redraw the old outline too when the selection shrinks
        const KDRect newCursor = m_selectionInProgress ? canvasRect(selectionAtCursor()) : cellAt(m_x, m_y);
        markRectAsDirty(oldCursor.unionedWith(newCursor));

        // NOTE: Mark x,y texts as dirty
        markRectAsDirty(KDRect(k_previewOffsetX + 80, k_previewOffsetY, 40, 30));
    }

    void CanvaView::startSelection()
    {
        m_selectionStart = KDPoint(m_x, m_y);
        m_selectionInProgress = true;
        markRectAsDirty(cellAt(m_x, m_y));

        // NOTE: Mark x:, y: texts as dirty -> 30 is random tho
        markRectAsDirty(KDRect(k_previewOffsetX + 80, k_previewOffsetY, 40, 30));
    }

    bool CanvaView::cancelSelection()
    {
        if (!m_selectionInProgress) {
            return false;
        }
        markRectAsDirty(canvasRect(selectionAtCursor()));
        m_selectionInProgress = false;
        return true;
    }

    KDRect CanvaView::selectionAtCursor() const
    {
        if (!m_selectionInProgress) {
            return KDRectZero;
        }
        const int x = m_selectionStart.x();
        const int y = m_selectionStart.y();
        if (m_tool == Tool::Circle) {
            const int radius = circleRadius();
            const int diameter = 2 * radius + 1;
            const KDRect circleBounds(x - radius, y - radius, diameter, diameter);
            return circleBounds.intersectedWith(KDRect(0, 0, k_numberOfPixels, k_numberOfPixels));
        }
        const int left = std::min(x, m_x);
        const int top = std::min(y, m_y);
        return KDRect(left, top, std::max(x, m_x) - left + 1, std::max(y, m_y) - top + 1);
    }

    int CanvaView::circleRadius() const
    {
        const int distanceSquared = m_selectionStart.squareDistanceTo(KDPoint(m_x, m_y));
        int radius = 0;
        // Round the distance to the nearest pixel without floating-point math.
        while (radius * (radius + 1) < distanceSquared) {
            ++radius;
        }
        return radius;
    }

    KDRect CanvaView::canvasRect(KDRect cells) const
    {
        return KDRect(cells.x() * m_pixelCellSize, cells.y() * m_pixelCellSize,
                      cells.width() * m_pixelCellSize, cells.height() * m_pixelCellSize);
    }

    void CanvaView::reloadCells(KDRect cells)
    {
        markRectAsDirty(canvasRect(cells));
        markRectAsDirty(KDRect(k_previewOffsetX + cells.x() * k_previewCellSize,
                               k_previewOffsetY + cells.y() * k_previewCellSize,
                               cells.width() * k_previewCellSize, cells.height() * k_previewCellSize));
    }

    // bool CanvaView::cancelRectangle()
    // {
    //     if (!m_rectangleInProgress) {
    //         return false;
    //     }
    //     markRectAsDirty(canvasRect(rectangleAtCursor()));
    //     m_rectangleInProgress = false;
    //     return true;
    // }

    // KDRect CanvaView::rectangleAtCursor() const
    // {
    //     if (!m_rectangleInProgress) {
    //         return KDRectZero;
    //     }
    //     const int x = m_rectangleStart.x();
    //     const int y = m_rectangleStart.y();
    //     const int left = std::min(x, m_x);
    //     const int top = std::min(y, m_y);
    //     return KDRect(left, top, std::max(x, m_x) - left + 1, std::max(y, m_y) - top + 1);
    // }

    // KDRect CanvaView::canvasRect(KDRect cells) const
    // {
    //     return KDRect(cells.x() * m_pixelCellSize, cells.y() * m_pixelCellSize,
    //                   cells.width() * m_pixelCellSize, cells.height() * m_pixelCellSize);
    // }

    // void CanvaView::reloadCells(KDRect cells)
    // {
    //     markRectAsDirty(canvasRect(cells));
    //     markRectAsDirty(KDRect(k_previewOffsetX + cells.x() * k_previewCellSize,
    //                            k_previewOffsetY + cells.y() * k_previewCellSize,
    //                            cells.width() * k_previewCellSize, cells.height() * k_previewCellSize));
    // }

    void CanvaView::movePaletteByOffset(int offsetX, int offsetY)
    {
        markRectAsDirty(paletteAt(m_px, m_py));
        m_px += offsetX;
        m_py += offsetY;
        if (m_px < 0) m_px = k_paletteNumberOfCells - 1;
        else if (m_px >= k_paletteNumberOfCells) m_px = 0;
        if (m_py < 0) m_py = k_paletteNumberOfCells - 1;
        else if (m_py >= k_paletteNumberOfCells) m_py = 0;
        markRectAsDirty(paletteAt(m_px, m_py));
    }

    KDRect CanvaView::cellAt(int x, int y, int offsetX, int offsetY) const
    {
        return KDRect(x * m_pixelCellSize + offsetX, y * m_pixelCellSize + offsetY, m_pixelCellSize, m_pixelCellSize);
    }

    KDRect CanvaView::paletteAt(int x, int y) const
    {
        return KDRect(k_paletteOffsetX + (x * k_paletteCellSize), y * k_paletteCellSize, k_paletteCellSize, k_paletteCellSize);
    }

}
