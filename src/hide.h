// Stowed guns that nobody sees: the model hidden, and the game's "does he carry a gun" answer empty for the player.
#pragma once
#include <string>
namespace hide {
bool arm(std::string* why);   // redirect the one call; false (and nothing changed) unless its bytes are the known ones
void disarm();                // put the call back; safe to call twice, and from DllMain
void set(bool on);            // on: the notice layer answers "no gun"
bool armed();
unsigned answered();          // how many times someone was told "no gun"
}
