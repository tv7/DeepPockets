#include "refill.h"

#include <cstring>

namespace refill {
namespace {
// r8: Data. Paused (the same frame again): count it, add nothing. Fresh: add nothing. Else: the pictures go at the end
// of the list the game is about to show, all of them or none. Only registers a call may change, and rsi and rdi kept.
constexpr uint8_t kCode[] = {
    0x49, 0xB8, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,     // movabs r8, 0x1111111111111111
    0x49, 0xB9, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22,     // movabs r9, 0x2222222222222222
    0x41, 0x8B, 0x01,                                               // mov eax, [r9]
    0x41, 0x3B, 0x00,                                               // cmp eax, [r8]
    0x74, 0x7F,                                                     // je 0x9b
    0x41, 0x89, 0x00,                                               // mov [r8], eax
    0x41, 0xC7, 0x40, 0x04, 0x00, 0x00, 0x00, 0x00,                 // mov [r8 + 4], 0
    0x31, 0xC9,                                                     // xor ecx, ecx
    0x41, 0x87, 0x48, 0x08,                                         // xchg [r8 + 8], ecx
    0x85, 0xC9,                                                     // test ecx, ecx
    0x75, 0x7D,                                                     // jne 0xae
    0x41, 0x8B, 0x48, 0x0C,                                         // mov ecx, [r8 + 0xc]
    0x85, 0xC9,                                                     // test ecx, ecx
    0x74, 0x75,                                                     // je 0xae
    0x41, 0x83, 0x78, 0x10, 0x00,                                   // cmp [r8 + 0x10], 0
    0x74, 0x6E,                                                     // je 0xae
    0x41, 0xFF, 0x48, 0x10,                                         // dec [r8 + 0x10]
    0x49, 0xB9, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33,     // movabs r9, 0x3333333333333333
    0x49, 0x63, 0x01,                                               // movsxd rax, [r9]
    0x48, 0x69, 0xC0, 0x08, 0x7D, 0x00, 0x00,                       // imul rax, rax, 0x7d08
    0x49, 0xBA, 0x44, 0x44, 0x44, 0x44, 0x44, 0x44, 0x44, 0x44,     // movabs r10, 0x4444444444444444
    0x49, 0x01, 0xC2,                                               // add r10, rax
    0x41, 0x8B, 0x82, 0x00, 0x7D, 0x00, 0x00,                       // mov eax, [r10 + 0x7d00]
    0x8D, 0x14, 0x08,                                               // lea edx, [rax + rcx]
    0x81, 0xFA, 0x90, 0x01, 0x00, 0x00,                             // cmp edx, 0x190
    0x77, 0x37,                                                     // ja 0xae
    0x56,                                                           // push rsi
    0x57,                                                           // push rdi
    0x48, 0x8D, 0x3C, 0x80,                                         // lea rdi, [rax + rax*4]
    0x48, 0xC1, 0xE7, 0x04,                                         // shl rdi, 4
    0x4C, 0x01, 0xD7,                                               // add rdi, r10
    0x41, 0x89, 0x92, 0x00, 0x7D, 0x00, 0x00,                       // mov [r10 + 0x7d00], edx
    0x49, 0x8D, 0x70, 0x40,                                         // lea rsi, [r8 + 0x40]
    0x8D, 0x0C, 0x89,                                               // lea ecx, [rcx + rcx*4]
    0x01, 0xC9,                                                     // add ecx, ecx
    0xF3, 0x48, 0xA5,                                               // rep movsq [rdi], [rsi]
    0x5F,                                                           // pop rdi
    0x5E,                                                           // pop rsi
    0xEB, 0x13,                                                     // jmp 0xae
    0x41, 0xFF, 0x40, 0x04,                                         // inc [r8 + 4]
    0x41, 0x83, 0x78, 0x04, 0x02,                                   // cmp [r8 + 4], 2
    0x72, 0x08,                                                     // jb 0xae
    0x41, 0xC7, 0x40, 0x14, 0x01, 0x00, 0x00, 0x00,                 // mov [r8 + 0x14], 1
    0x48, 0xB8, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55,     // movabs rax, 0x5555555555555555
    0xFF, 0xE0,                                                     // jmp rax
};
static_assert(sizeof kCode == kSize);
}  // namespace

void write(uint8_t* out, const Places& p) {
    memcpy(out, kCode, kSize);
    memcpy(out + 2, &p.data, 8);
    memcpy(out + 12, &p.frame, 8);
    memcpy(out + 70, &p.which, 8);
    memcpy(out + 90, &p.lists, 8);
    memcpy(out + 176, &p.next, 8);
}
}  // namespace refill
