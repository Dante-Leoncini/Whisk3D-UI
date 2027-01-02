#pragma once
#include <vector>
#include <stddef.h>
class Text2D;
struct UI2DPos;
// Insertion positions in display order. offset is a UTF-8 byte boundary.
struct TextCaret {
    size_t offset;
    unsigned row;
    float x, y, height;
    TextCaret(size_t b, unsigned r, float xx, float yy, float h)
        : offset(b),row(r),x(xx),y(yy),height(h) {}
};
const std::vector<TextCaret>& WorldTextCarets(Text2D& text);
void ReleaseWorldTextCarets(Text2D& text);
void CanvasTextCarets(Text2D& text, const UI2DPos& position, float zoom,
                      std::vector<TextCaret>& result);
