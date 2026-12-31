/*
 * STITCH IT ALIVE!
 * Stroke font glyphs and text drawing helpers.
 */

#include "kantha_common.h"

// Smooth stroke font. Each glyph lives on a 4 x 6 grid; a stroke is a list of
// "xy" points and '|' starts a new stroke. It stays sharp at every window size.
const char* glyphStrokes(char ch) {
    switch (std::toupper(static_cast<unsigned char>(ch))) {
        case 'A': return "00 04 26 44 40|02 42";
        case 'B': return "00 06 36 45 44 33 03|33 42 41 30 00";
        case 'C': return "45 36 16 05 01 10 30 41";
        case 'D': return "00 06 26 44 42 20 00";
        case 'E': return "46 06 00 40|03 33";
        case 'F': return "46 06 00|03 33";
        case 'G': return "45 36 16 05 01 10 30 41 43 23";
        case 'H': return "00 06|40 46|03 43";
        case 'I': return "16 36|26 20|10 30";
        case 'J': return "46 41 30 10 01";
        case 'K': return "00 06|46 02|13 40";
        case 'L': return "06 00 40";
        case 'M': return "00 06 23 46 40";
        case 'N': return "00 06 40 46";
        case 'O': return "16 36 45 41 30 10 01 05 16";
        case 'P': return "00 06 36 45 44 33 03";
        case 'Q': return "16 36 45 41 30 10 01 05 16|22 40";
        case 'R': return "00 06 36 45 44 33 03|23 40";
        case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01";
        case 'T': return "06 46|26 20";
        case 'U': return "06 01 10 30 41 46";
        case 'V': return "06 20 46";
        case 'W': return "06 10 23 30 46";
        case 'X': return "00 46|06 40";
        case 'Y': return "06 23 46|23 20";
        case 'Z': return "06 46 00 40";
        case '0': return "16 36 45 41 30 10 01 05 16|11 35";
        case '1': return "14 26 20|10 30";
        case '2': return "05 16 36 45 44 00 40";
        case '3': return "05 16 36 45 44 33 13|33 42 41 30 10 01";
        case '4': return "30 36 02 42";
        case '5': return "46 06 04 34 43 41 30 10 01";
        case '6': return "36 16 05 01 10 30 41 42 33 03";
        case '7': return "06 46 10";
        case '8': return "13 04 05 16 36 45 44 33 13 02 01 10 30 41 42 33";
        case '9': return "43 13 04 05 16 36 45 41 30 10";
        case '.': return "20 20";
        case ',': return "21 10";
        case ':': return "22 22|24 24";
        case '-': return "13 33";
        case '+': return "13 33|22 24";
        case '/': return "00 46";
        case '%': return "00 46|15 15|31 31";
        case '(': return "36 24 22 30";
        case ')': return "16 24 22 10";
        case '=': return "12 32|14 34";
        case '<': return "35 13 31";
        case '>': return "15 33 11";
        case '!': return "26 22|20 20";
        case '?': return "05 16 36 45 44 23 22|20 20";
        case '_': return "00 40";
        case '\'': return "26 24";
        case '*': return "13 33|22 24|12 34|14 32";
        case '[': return "36 16 10 30";
        case ']': return "16 36 30 10";
        case '|': return "26 20";
        case '&': return "40 04 05 16 26 35 34 01 10 20 42";
        default: return "";
    }
}

float textWidth(const string& s, float scale) {
    if (s.empty()) return 0.0f;
    return (float)s.size() * 5.0f * scale - scale;
}

// Draw text into the current batch. (x, yTop) is the top-left corner in world units.
void drawText(const string& s, float x, float yTop, float scale, const glm::vec4& color) {
    const float width = scale * 0.72f, half = width * 0.5f;
    const float unitX = (scale * 3.8f - width) / 4.0f, unitY = (scale * 5.0f - width) / 6.0f;
    for (size_t i = 0; i < s.size(); ++i) {
        float gx = x + (float)i * 5.0f * scale + half;
        float gy = yTop - 5.0f * scale + half;
        glm::vec2 prev(0.0f);
        bool down = false;
        for (const char* p = glyphStrokes(s[i]); *p;) {
            if (*p == '|') { down = false; ++p; continue; }
            if (*p == ' ') { ++p; continue; }
            glm::vec2 pt(gx + (p[0] - '0') * unitX, gy + (p[1] - '0') * unitY);
            p += 2;
            bDisc(pt, half, color, 8); // Round caps and joints.
            if (down) bLine(prev, pt, width, color);
            prev = pt;
            down = true;
        }
    }
}
// Reduce text scale when necessary to keep it within a panel
float fitScale(const string& s, float scale, float maxWidth) {
    float w = textWidth(s, scale);
    return (w > maxWidth) ? scale * maxWidth / w : scale;
}
void drawTextCentered(const string& s, float cx, float yTop, float scale, const glm::vec4& color) {
    drawText(s, cx - textWidth(s, scale) * 0.5f, yTop, scale, color);
}
void drawTextRight(const string& s, float rightX, float yTop, float scale, const glm::vec4& color) {
    drawText(s, rightX - textWidth(s, scale), yTop, scale, color);
}
