// What metaped.cpp (Kerosene, MIT) needs from its own header, provided by One Wheel.
#pragma once
#include <windows.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "main.h"
#include "nativecaller.h"
#define KEROSENE_GAME_BUILD 1794606036u
namespace util {
std::string fmt(const char* f, ...);
void log(const char* f, ...);
uint32_t joaat(const char* s);
double now();
}
namespace game {
bool exists(const Entity& e);
bool nativeOk(uint64_t id);
}
namespace metaped {
struct StripResult {
    bool ok = false;                  // the removal ran (or there was nothing to remove)
    bool base = false;                // the ped has both body layers (basetops, basebottoms): clothing can come off
    bool baseKept = true;             // and they're still there afterwards
    bool bodyAssumed = false;         // no body layers listed, but the caller knows the body is there (a story character)
    std::vector<uint32_t> seen;       // every category the ped had before (for the log)
    std::vector<uint32_t> requested;  // the categories sent for removal
    std::vector<uint32_t> removed;    // gone at the last look (about 4 s later)
    std::vector<uint32_t> returned;   // back again at the last look
    std::vector<uint32_t> leftOn;     // clothing left on a ped with no body under it
    std::string why;                  // when !ok
};
struct Component { uint32_t cat = 0; uint64_t def = 0; };  // a category, and which piece fills it (its definition)
bool supported(std::string* why = nullptr);
bool read(const Ped& p, std::vector<uint32_t>* categories, std::string* why = nullptr);  // the ped's component categories now
bool look(const Ped& p, std::vector<Component>* components, std::string* why = nullptr);  // and which piece is in each
bool differs(const std::vector<Component>& a, const std::vector<Component>& b);          // a piece came, went or changed
std::vector<uint32_t> cats(const std::vector<Component>& components);
int clothing(const std::vector<uint32_t>& categories);  // clothing and accessory categories in it (what Take Off Everything takes)
bool canDress(std::string* why = nullptr);
// The game dresses p in these items, in place, as one look (none: in its own record of its look); asynchronous.
bool dress(const Ped& p, const std::vector<uint32_t>& items, std::string* why = nullptr);
bool remove(const Ped& p, const std::vector<uint32_t>& categories, std::string* why = nullptr);
StripResult plan(const std::vector<uint32_t>& categories, bool bodyKnown = false);  // what would come off (requested, base, leftOn): no game calls
StripResult strip(const Ped& p, bool bodyKnown = false);              // worker fiber (waits ~4 s): every clothing category off, then checked
// One piece onto any ped (0.10.0, GitHub issue #1): the game's 12-byte item key for that ped's body, loaded, then put on.
struct PieceKey { uint64_t lo = 0; uint32_t hi = 0; int gender = -1; };
bool canWear(std::string* why = nullptr);
// pack 0: the item's default pack (0x44E21C90); another pack keeps a piece from the game's own packs.
bool pieceKey(const Ped& p, uint32_t item, PieceKey* out, std::string* why = nullptr, uint32_t pack = 0);  // false: no such piece for this body
// Every piece on the ped: its item and category, and its key when the game's record of it holds a valid one (keyAt >= 0).
struct Worn { uint32_t item = 0, cat = 0; uint64_t def = 0; PieceKey key; int keyAt = -1; };
bool worn(const Ped& p, std::vector<Worn>* out, std::string* why = nullptr);
// The raw bytes behind every piece (lab `mped raw`, 0.12.1): the component's entry (0x28 bytes), the record the entry points to
// (0x60 bytes) and the piece's definition (0x60 bytes). For pieces whose record holds no key `worn` can read.
struct RawPiece { uint32_t item = 0, cat = 0; uint64_t def = 0, rec = 0; uint8_t entry[0x28] = {}; uint8_t record[0x60] = {}; uint8_t definition[0x60] = {}; bool haveRecord = false, haveDef = false; };
bool rawPieces(const Ped& p, std::vector<RawPiece>* out, std::string* why = nullptr);
bool removeItem(const Ped& p, uint32_t item, std::string* why = nullptr);  // one piece off by its item (RemoveMetaPedItem), any ped
int bodyGender(const Ped& p);              // the gender value the game builds this body's item keys with (-1 unknown)
uint64_t pedObject(const Ped& p);          // the ped's object (CPed*) from its reference; 0 when unknown (Body Shape)
bool buildPart(uint32_t category);         // of the body parts, the ones only a fresh build changes: head, body layers, full body (0.11.1)
bool bodyPart(uint32_t category);          // body layers, head, eyes, teeth, lashes, nails, a story model's skin tone and make-up: never listed or taken off
bool hair(uint32_t category);              // hair and beards (a ped's own hair may have no key: only replaced, never just taken off)
bool listable(uint32_t category);          // clothing, accessories, hair and beards: a piece in it can be listed and taken off without baring the body
bool covers(uint32_t category);            // clothing that covers the body (only taken off a ped with a body under it)
int itemFits(uint32_t item, int gender);   // 1: the item has a version for that body (the game's key builder), 0 no, -1 unknown
int pieceLoaded(const PieceKey& k);                                  // 1 loaded, 0 not yet, -1 unavailable
bool requestPiece(const PieceKey& k, std::string* why = nullptr);    // ask the game to load it (nothing waits in the game)
bool wearPiece(const Ped& p, const PieceKey& k);                     // a loaded piece on, through the game's script command
void removePiece(const Ped& p, uint32_t item);                       // an item off, through the game's script command
bool hasBody(const std::vector<uint32_t>& categories);               // both body layers (basetops + basebottoms, or a story model's bodyuppers + bodylowers)
std::string name(uint32_t category);          // "tshirts", or the hash
std::string list(const std::vector<uint32_t>& categories);
}  // namespace metaped
