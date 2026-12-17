// The game's own pictures, anywhere on the screen. On a page of 1280 x 720, whatever your screen is.
// Script fibers only, and only on the build it was made for (db::ready()).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace art {
inline constexpr uint64_t kWhite = 0x26A66A2809471854ull, kHiddenEye = 0xB5B5116D92992DE1ull;
void icon(uint64_t picture, float x, float y, float w, float h, float strength = 1);  // as large as fits, in the middle
bool has(uint64_t picture);  // loaded; if not, it is asked for
void tinted(uint64_t picture, float x, float y, float w, float h, uint32_t rgba);  // a white one, in this colour
void box(float x, float y, float w, float h, uint32_t rgba);
void frame(float x, float y, float w, float h, float thick, uint32_t rgba);
void text(const std::string& s, float x, float cy, float size, uint32_t rgba, int align = 0, bool shadow = true);  // cy: the middle of the capitals
float width(const std::string& s, float size);
std::string fitted(const std::string& s, float size, float most);  // cut short with "..." when it's wider
std::vector<std::string> lines(const std::string& s, float size, float most);  // broken between words
int file(const std::wstring& path);                                  // a picture on your disk; -1: not there
void photo(int file, float x, float y, float w, float h);           // square, in the middle
// Words and photos lie above every picture. So what is under something else must not be written at all: from here on
// nothing is written that touches one of these places, and everything is this strong.
void cover(float x, float y, float w, float h);
void uncover();
void fade(float strength);
void sheet(float x, float y, float w, float h, uint32_t rgba);  // a plain one that lies above words and photos too
void cursor(float x, float y);
std::string upper(const std::string& s);
void finish();  // once a frame, after drawing: asks the game for the pictures that weren't there yet
}  // namespace art
