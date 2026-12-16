#ifndef SPRITES_CANVA_VIEW_H
    #define SPRITES_CANVA_VIEW_H
    #include "escher/view.h"

namespace Sprites
{

    class CanvaView : public View
    {
        public:
            enum class Focus : uint8_t { Canvas, Palette, Tools }; // liste every focus
            enum class Tool  : uint8_t { Pix, Rect, Circle };      // list every tool

            static constexpr uint8_t k_numberOfPixels = 16;
            // static constexpr int k_cellSize  = 12; // (222px // 16)

            // NOTE: 8x8 = 64
            static constexpr uint8_t k_paletteNumberOfCells = 8;
            static constexpr int     k_paletteOffsetX       = 200;
            static constexpr uint8_t k_paletteCellSize      = 14;

            static constexpr uint8_t k_previewNumberOfCells = k_numberOfPixels;
            static constexpr uint8_t k_previewCellSize      = 1;
            static constexpr int     k_previewOffsetX       = k_paletteOffsetX;
            static constexpr int     k_previewOffsetY       = k_paletteNumberOfCells * k_paletteCellSize + 15;

            static constexpr uint8_t k_paletteOrder[64] = {
                16, 32, 48, 36, 37, 52, 53, 58,
                20, 40, 41, 56, 57, 60, 61, 62,
                4,  8, 24, 25, 12, 28, 44, 45,
                5,  9, 10, 13, 14, 29, 30, 46,
                6,  7, 11, 26, 27, 15, 31, 47,
                1,  2,  3, 18, 19, 22, 23, 43,
                17, 34, 35, 51, 38, 39, 55, 59,
                33, 49, 50, 54,  0, 21, 42, 63,
            };

            static constexpr uint8_t k_alphaColor = 0xFC;

            static KDColor toKDColor(uint8_t p)
            {
                return KDColor::RGB888((p >> 6) * 85, ((p >> 4) & 3) * 85, ((p >> 2) & 3) * 85);
            }

            CanvaView(const uint8_t * pxs);

            void drawRect(KDContext * ctx, KDRect rect) const override;

            Focus focus() const { return m_focus; } // get the current focus
            void setFocus(Focus focus); // set the current focus
            Tool tool() const { return m_tool; } // get the current tool
            void moveToolCursor(int offsetX);
            void selectTool();

            void moveCursorByOffset(int offsetX, int offsetY);

            KDRect cellAt(int x, int y, int offsetX = 0, int offsetY = 0) const;

            int cursorX(void) const { return m_x; }
            int cursorY(void) const { return m_y; }

            void startSelection();
            bool cancelSelection();
            KDRect selectionAtCursor() const;
            KDPoint selectionStart() const { return m_selectionStart; }
            int circleRadius() const;

            void reloadOnCursor() { reloadCells(KDRect(m_x, m_y, 1, 1)); }
            void reloadCells(KDRect cells);

            void movePaletteByOffset(int offX, int offY);

            KDRect paletteAt(int x, int y) const;

            int paletteX(void) const { return m_px; }
            int paletteY(void) const { return m_py; }
            // void reloadOnPalette(void);

            uint8_t color() const { return (k_paletteOrder[m_py * k_paletteNumberOfCells + m_px] << 2) | 3; };

        private:
            KDRect toolCell(Tool tool) const;
            KDRect canvasRect(KDRect cells) const;

            // NOTE: Given by controlleeer
            const uint8_t * m_buff;
            int m_x{0}, m_y{0};
            // NOTE: vvv Palette cursor !!
            int m_px{0}, m_py{0};

            Focus m_focus{Focus::Canvas};
            Tool m_tool{Tool::Pix};
            Tool m_toolCursor{Tool::Pix};
            KDPoint m_selectionStart{0, 0};
            bool m_selectionInProgress{false};
            int  m_pixelCellSize = 12;
    };

}

#endif /* SPRITES_CANVA_VIEW_H */
