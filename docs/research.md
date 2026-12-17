# GTA VI inventory: what we know before we build

> Written before Deep Pockets was built. "Our mod" is its forerunner, One Wheel. What was "not proven yet" here (using, giving, dropping) works now.

Research of 2026-12-17, for a full inventory mod (tabs, slots, sort, search, loadouts).

**How sure each point is**
- **[R]** Rockstar's own page. **[G]** read from the game's files, through Kerosene's public source.
- **[P]** real players in a thread or bug tracker. **[W]** one article writer. **[M]** what a mod's page says.
- **[g]** fan guides. Many copy each other, so treat them as likely, not proven.
- **[idea]** my own conclusion, not a source.

---

## 1. The short version

1. **The carry limit splits people.** Some hate it, some say it's the best change. Don't delete it: make it painless. [W][P]
2. **The trips and the button presses are what wears people down:** the car must be near, be yours and have a trunk. [W][P]
3. **The game has nowhere to see everything you own.** It's split over the wheel, trunk, Ammu-Nation locker, wardrobe and phone. [g]
4. **Losing things is the most reported trouble:** outfits, bags, guns. Our first rule has to be: nothing ever disappears. [P][R]
5. **The gap is open.** I found no GTA VI mod that shows everything in one screen with tabs, sort and search. Several do one piece of it. [M]
6. **The game's inventory can be read** as one tree: guns, tools, ammo, pockets, clothes, vehicle stashes. [G]
   Moving guns and clothes already works in our mod. Using, dropping and trunk transfer are **not proven yet**.

---

## 2. What the game has

### What you carry
| Place | Room | Source |
|---|---|---|
| Sidearms | 2 | [g], and our own mod measured the same limit |
| Long guns | 2 | same |
| Melee, explosives | 1 each | [g] |
| Equipment (armour, parachute, binoculars, flashlight, rod) | 1 | [g] |
| Stash bags (loot) | 2; the second takes a hand | [g] |
| Zombix / Adrenaline | 5 / 3 | [g] |
| Pocket cash | $20,000 | [g][G] |

No upgrade gives more room. [g] Guides disagree on whether one or two long guns show on your back.
A gun you picked up but don't own is gone when you drop it, die or get arrested. Owned guns can be fetched again. [g]

### Everything the game knows about [G]
| Kind | How many | Meaning for the mod |
|---|---|---|
| Weapons | 130, of which 17 hidden or story versions | a Weapons tab with filters per class |
| Clothing | 6,311 pieces, 42 categories | far too many for a wheel: this is what needs search |
| Hunting and wildlife | 633 | would drown everything else |
| STAKS cards | 513 | a collection, not things you use |
| Notes, photos, letters | 104 | reading matter |
| Food and drink | 62 | guides say most is eaten on the spot |
| Treasures 57, valuables 27, contraband and cash 26 | 110 | loot |
| Tools and lures 23, supplies 20, health and boosts 17 | 60 | the things you want fast |
| Books and films 23, magazines 15, memberships 20 | 58 | collection, passes |
| Story items | 27 | show, never let go of |
| Hidden and unused | 60 | leave out |

These are all items that exist, not what one player has. Counting a real save is an early job.

**Lesson [idea]:** cards, hunting and papers are 1,250 of 1,627 items (77%). In one long list they bury the 60 useful ones.
They need their own Collection tab.

---

## 3. What players say about GTA VI

### Best source: a ResetEra thread, 14 pages, people a dozen or more hours in [P]
Counts are approximate. About half of each page was read as a summary, and one forum isn't all players.

| Theme | Posters complaining | Defending |
|---|---|---|
| Controls in general | ~95 | ~12 |
| Entering an amount of money | ~65 | ~2 |
| Menus and interface | ~50 | ~4 |
| Clothes and wardrobe | ~14 | 2 |
| Items and food | ~14 | 2 |
| Picking things up | ~14 | 1 |
| Trunk | 7 | 0 |
| Carry limit | ~6 | 0 |
| Weapon locker and loadout | ~4 | 0 |
| Weapon wheel | 2 | 0 |

In that thread the inventory is a **medium** annoyance, not the loudest one. Some of the voices:
- "Just taking weapons out and using the wheel doesn't feel smooth or fast." (p2)
- "Please stop with giving me random weapons I already left at the locker in missions." (p11, from summary)
- Hats and long guns "disappearing into thin air". (p3, from summary)
- A player couldn't find a piece of clothing they "really REALLY liked again". (p12, from summary)
- Having to go back to the safehouse to play with outfits. (p14)
- Opening and closing the trunk, and moving things by hand. (p7, p10)
- Triangle doing three things in one spot, so you do the wrong one. (p11)

### The carry limit: both sides
- **Against:** Gfinity calls it "one of the worst changes": you need a car that's yours and has room, and lockers "won't always be
  nearby". MovieWeb says it hurts the core of GTA. [W]
- **For:** "Having every weapon ever in 5 felt watered down" (a player quoted by The Tab). The writer likes that it makes you
  plan a crime. [W]
- **Rockstar's side:** they reportedly tried many replacements for the wheel, "trays and webs", then came back to it. [W]

### Lost things
- Saved outfits vanish but still fill trunk places: 51 votes on GTA6BUGS. The trunk can say 5/5 and be empty. [P]
- Chapter 5 wardrobe doesn't work, so the mission is stuck: 45 votes. [P]
- Clothes gone after Chapter 1: 13 votes. The site says this is the story (the house burns), not a bug. [P]
- Stuck in the wardrobe, gun shop or loadout menu: 9 votes. Holding B instead of tapping gets you out. [P]
- Stash bags gone after a cutscene or getting in a car. [P]
- Rockstar, Nov 30: fixed "owned clothing items disappearing from the wardrobe", and custom weapons not coming into missions. [R]
  Players still reported lost outfits after it. [P]

Rockstar has no help article on lockers, trunks or saved outfits that I could find.

### The look
Before release, the wheel was the part of the interface people disliked: big boxes, loud coloured icons, "unfinished". Others
liked it clean. [W] The trunk and the wheel also use different buttons for the same thing. [W]

---

## 4. What older Rockstar games teach

**GTA Online** [P]
- Hated: clicking through every gun of a kind, "27 weapons" in a gunfight, and the wheel starting at the first one each time.
- Hated: guns you can't hide or put away, which "clog up" the wheel.
- The gun locker (2016) fixed much of it, but the hidden guns came back in some missions and settings were forgotten.
- Loved: in 2022 snacks and armour moved onto the wheel, so no more digging through menus in a fight.

**Red Dead Redemption 2** [P]
- The most repeated complaint: the game puts your rifles back on the horse by itself, and missions swap your guns.
  "Please, Rockstar, let me keep my loadout."
- "Going 5 layers deep into a menu" for simple things. "Give me an inventory, RPG style and that's it!"
- Players use mods just to keep their guns on them.

**Lesson [idea]:** remember the player's choice, and put it back when the game changes it.

---

## 5. What GTA V inventory mods teach

| Mod | Idea | Reception | What went wrong |
|---|---|---|---|
| Realistic Tactical Loadout | 2+2 guns, slots on keys 1 to 6, pick up, swap, drop | 4.88/5, 7,710 downloads | stutter, switched off near missions, clashes with other mods |
| Backpack Inventory | a bag you wear, with menus | 4.71/5, 20,990 | lost weapons, people couldn't find the bag |
| Action Gear | a wheel for food, meds, armour | 4.18/5, 27,079 | key clashes, stretched on wide screens, too many extras |
| Limited weapons | one gun per type | 4.21/5, 2,947 | the replaced gun is **deleted**; "a waste of money" |
| Peaky's Grid | FiveM-style grid, drag and drop | 4/5 from 2 votes, 707 | hard to install, few updates |
| EFT/FiveM-inspired | Tarkov grid, turn items | no votes shown | you must remove your guns with a trainer first |

- The popular ones add convenience. The two grid mods are small and early, so they prove neither way.
- **FiveM servers** (ox_inventory): places with pictures, quick keys, trunk and glovebox beside your own bag. Many PC players
  already know this two-sided layout.

### GTA VI mods that already touch this [M]
| Mod | Does | Doesn't |
|---|---|---|
| Kerosene | gives any gun or item, 200 saved loadouts, wardrobe, search | it's a cheat menu: adds things, doesn't manage yours; no trunk |
| VIper: Passenger Seat & Bike Stash | long guns and 3 outfits from the passenger seat; "inventory anywhere" | pistols, items, search |
| VIper: Weapon Loadout Switcher | swaps between owned guns of one type | everything else |
| VIper: Outfit Tools | lock and layer clothes | guns, items |

This list isn't complete: these sites hold hundreds of mods and I read only part.
VIper's four are GPL and ours is MIT, so we can't copy their code. Kerosene is MIT: allowed, with credit.

---

## 6. What other games teach

- **SkyUI (Skyrim)** and **StarUI (Starfield)** are the closest examples of what we want: mods that replaced a weak inventory.
  What they added: a search box, sorting by any column, category tabs, compact rows, remembering where you were.
- **Few tabs.** One design guide says 4 to 6; with 15 "players can't find anything".
- **Tarkov-style puzzle grids** are loved in looting games, and tedious to many others. They're hard work on a controller.
- **Weight** means constant fiddling near the limit.
- **Compare for the player:** "Never make the player do math."
- **Few presses:** use, wear or drop without a submenu. Actions on many things at once.
- **Lists that jump back to the top** after each action annoy everyone.
- **Controller:** everything reachable with the D-pad, a clear highlight, the right button pictures. A mouse-like cursor is slow.

---

## 7. What I'd build [idea]

### Ten rules from the research
1. **Nothing disappears.** Swapping a gun sends the old one to storage. Never delete.
2. **One screen for all you own**, with a small mark showing where it is: on you, storage, worn.
3. **Keep the body limit, drop the trip.** 2+2 guns on you as the game wants, the rest one press away, anywhere.
4. **One press does the obvious thing:** draw, wear, use. More choices sit behind a second button.
5. **Six tabs at most.**
6. **Even tiles with pictures.** No puzzle shapes, no weight.
7. **It remembers** tab, place, sorting and filter.
8. **Keyboard and controller are equal.** Search by typing on PC; quick filters on a pad, because typing there is slow.
9. **Icons over text**, in the game's own look and language.
10. **Your choice wins.** After a mission changes your guns, one press brings your loadout back.

### The screen
```
  LB <  WEAPONS   CLOTHES   ITEMS   LOADOUTS   STORAGE   COLLECTION  > RB

  [search]   [filter: all / pistols / rifles / ...]      [sort: newest v]

  ON YOU                  EVERYTHING YOU OWN               THIS ONE
  +------+ +------+       +----+ +----+ +----+ +----+      picture
  | long | | long |       |    | | *  | |    | | on |      name
  +------+ +------+       +----+ +----+ +----+ +----+      better / worse than
  +------+ +------+       +----+ +----+ +----+ +----+      the one you hold
  | hand | | hand |       |    | |    | |new | |    |      attachments, ammo
  +------+ +------+       +----+ +----+ +----+ +----+
  melee  bomb  gear

  A use / wear    X to storage    Y favourite    hold A more    B back
```

| Tab | Holds | Filters | Sorts |
|---|---|---|---|
| Weapons | guns, melee, throwables | class, on you, favourites | newest, name, power, last used |
| Clothes | 6,311 possible pieces, yours only | body part, colour, favourites | newest, name, last worn |
| Items | health, tools, loot, passes | use, loot, tools | newest, name, amount |
| Loadouts | guns + clothes sets | Jason, Lucia | own order |
| Storage | trunk, locker | which car | newest, kind |
| Collection | cards, hunting, papers | what's missing | set, name |

The small row on **N** (the Dock) can stay for quick switching. The big screen is for looking through and arranging.

### Proven, and not
| | State |
|---|---|
| Read guns and clothes you own | works in our mod |
| Guns on and off you, anywhere | works in our mod |
| Clothes on and off, anywhere | works in our mod |
| Read pockets, tools, ammo, passes, trunk branches | Kerosene documents it; we haven't tried |
| Pictures per gun and item | guns yes; items unknown |
| A picture for each piece of clothing | **the game has none.** We show it on the character, plus colour and name |
| Eat, drink or use an item from a menu | unknown |
| Drop an item, give it to your partner | unknown |
| Move things in and out of a trunk from afar | unknown |
| A big screen without flicker | the game limits pictures per frame; must be measured |
| Typing in a search box | possible on keyboard; not built |

### Order of building
1. **Look only.** Read one real save and list every item with its place and picture. It changes nothing, so it's safe, and it
   answers most of the unknowns.
2. **Screen with Weapons and Clothes.** Those already work: tabs, tiles, sort, filter, search, favourites.
3. **Loadouts** moved into it.
4. **Items:** show first, use later, if a safe way is found.
5. **Storage and Collection.**

---

## 8. What I couldn't reach
- **Reddit** (login needed) and **GTAForums** (bot check). The two biggest communities are missing, so player opinion here leans on
  ResetEra, GTA6BUGS, Steam and articles.
- Nexus pages for SkyUI refused to load; its features come from search results, with no download numbers.
- Steam's two GTA VI item guides refused to load.
- No page gave the trunk's size per car.

## 9. Sources
**GTA VI:** [Rockstar update notes](https://support.rockstargames.com/articles/2Xfk96a8GyQSMKFrogTzNL/gtavi-title-update-930-087-001-notes-ps5-xbox-series-x-or-s) ·
[ResetEra thread](https://www.resetera.com/threads/now-that-some-of-us-have-played-gta-vi-for-a-dozen-hours-what-are-your-major-and-minor-complaints-about-it.1693253/) ·
[GTA6BUGS](https://gta6bugs.com/) · [Gfinity](https://www.gfinityesports.com/article/gta-6-limiting-the-weapons-you-can-carry-is-a-horrible-mistake) ·
[MovieWeb](https://movieweb.com/gta-6-biggest-problems/) · [The Tab](https://thetab.com/2026/11/26/the-many-many-gta-vi-complaints-sorted-into-thats-fair-and-are-you-bloody-stupid) ·
[Dexerto](https://www.dexerto.com/gta/gta-6-devs-tried-a-million-weapon-wheel-alternatives-as-struggles-with-rdr2-realism-led-some-to-quit-3420111/) ·
[GameRiv](https://gameriv.com/gta-6-saved-outfits-disappeared-trunk-bug-fix/) · [DTG](https://www.dtgre.com/2026/11/gta-6-missing-weapons-stash-bags-trunk-impound.html) ·
[VGTimes](https://vgtimes.com/gaming-news/165779-grand-theft-auto-6-ui-sparks-debate-over-simple-undercooked-design.html)

**Items and slots:** [Kerosene source](https://github.com/ACDevkit/Kerosene) (commit 04aca3f: data/items.txt, data/weapons.txt, src/inventory.cpp) ·
[Vice City Tracker](https://www.vicecitytracker.com/equipment) · [Tech4Gamers](https://gta.tech4gamers.com/gta-6/guides/weapon-slots/) ·
[games.gg](https://games.gg/grand-theft-auto-vi/guides/gta-6-weapon-wheel-and-inventory-system-guide/) ·
[Antewise](https://game.antewise.com/guides/gta6-inventory-storage/) · [The Click](https://www.theclick.gg/gta-6-how-to-increase-inventory/) ·
[Beebom](https://beebom.com/can-you-increase-inventory-in-gta-6/)

**GTA V, Online, RDR2:** [GTA BOOM 1](https://www.gtaboom.com/gta-onlines-weapon-problem-needs-fixing) ·
[GTA BOOM 2](https://www.gtaboom.com/GTA_Online_Desperately_Needs_Better_Weapon_Management) ·
[Gun lockers](https://leo3418.github.io/collections/gta-online-guides/gun-lockers) ·
[Steam: guns you can't hide](https://steamcommunity.com/app/271590/discussions/0/3056237966688762037/) ·
[Snacks on the wheel](https://mein-mmo.de/en/gta-online-how-quickly-you-can-now-equip-armor-and-eat-snacks,857982) ·
[Steam: RDR2 inventory](https://steamcommunity.com/app/1174180/discussions/0/1861616055079861022) ·
[Steam: RDR2 stashing](https://steamcommunity.com/app/1174180/discussions/0/2837788120367485414) ·
[RDR2.org: forced loadouts](https://www.rdr2.org/forums/topic/1518-forced-loadout-swap-for-missions)

**Mods:** [Realistic Tactical Loadout](https://www.gta5-mods.com/scripts/realistic-tactical-loadout-vi-inspired-weapon-carry-pickup-hud-system-1f354896-333a-48b7-aadc-fdf3deb197e3) ·
[Backpack Inventory](https://www.gta5-mods.com/scripts/backpack-inventory) · [Action Gear](https://www.gta5-mods.com/scripts/action-gear) ·
[Limited weapons](https://www.gta5-mods.com/scripts/limited-weapons-pickups-alternative) ·
[Peaky's Grid](https://www.lcpdfr.com/downloads/gta5mods/scripts/55181-peakys-grid-inventory/) ·
[EFT-inspired](https://gta5mod.net/gta-5-mods/scripts/eft-fivem-inspired-survival-inventory-system-v0-1/) ·
[ox_inventory](https://github.com/overextended/ox_inventory) · [VIper stash](https://github.com/viper-mods/mod-passenger-seat-stash) ·
[VIper mods](https://viper-mods.com/mods) · [StarUI at Kotaku](https://kotaku.com/starfield-pc-mod-inventory-starui-items-weapons-1850807995) ·
[SkyUI on Steam](https://steamcommunity.com/workshop/filedetails/?id=8122)

**Design:** [StraySpark](https://www.strayspark.studio/blog/inventory-crafting-system-players-enjoy) ·
[Acagamic](https://acagamic.com/blog/2023/game-inventory-ux-design/) ·
[Out of Games](https://outof.games/news/6718-inventory-systems-in-games-the-platform-nightmare/) ·
[PC Gamer forum](https://forums.pcgamer.com/threads/mid-week-question-which-game-has-the-best-inventory-system.2361/) ·
[Microsoft gamepad guidance](https://learn.microsoft.com/is-is/windows/apps/develop/input/gamepad-and-remote-interactions)
