"""Makes src/data/*.inc from Kerosene's catalogs (MIT, github: KeroseneGTA) and the research table of gun numbers.
   python tools/make_tables.py <kerosene/src> <guns.json>"""
import json, re, sys
K, G = sys.argv[1], sys.argv[2]
rd = lambda p: open(p, encoding='utf-8').read()
out = lambda n, s: open('src/data/' + n, 'w', encoding='utf-8', newline='\n').write('// Made by tools/make_tables.py. See THIRD_PARTY.md.\n' + s)
s = rd(K + '/items_catalog.inc')
items = sorted({(int(m[1], 16), int(m[2])) for m in re.finditer(r'\{0x(\w{8})u, (\d+), \d+, \d+, "', s) if int(m[2]) != 14})
out('items.inc', 'constexpr struct { uint32_t item; uint8_t group; } kCatalog[] = {\n' + ''.join('{0x%08Xu,%d},%s' % (h, c, '\n' if n % 6 == 5 else ' ') for n, (h, c) in enumerate(items)) + '\n};\n')
s = rd(K + '/weapon_mods_catalog.inc')
kinds = re.findall(r'"([^"]*)"', s[s.index('kWmKinds[]'):s.index('};', s.index('kWmKinds[]'))])
part = s[s.index('kWmSlots[]'):]
slots = {}
for m in re.finditer(r'\{0x(\w{8})u, (\d+), (\d+), \d+, \d+, -?\d+\}', part[:part.index('};')]):
    slots.setdefault(int(m[1], 16), kinds[int(m[2])].split('|')[-1])
out('slots.inc', 'constexpr struct { uint32_t slot; const char* name; } kPartSlots[] = {\n' + ''.join('    {0x%08Xu, "%s"},\n' % x for x in sorted(slots.items())) + '};\n')
g = json.loads(rd(G))
out('guns.inc', '// accuracy, damage, handling, range (of 100), rounds in a magazine, most you carry\nconstexpr struct { uint32_t item; uint8_t is[4]; uint16_t clip, most; const char* fire; } kGunNumbers[] = {\n' +
    ''.join('    {0x%su, {%d, %d, %d, %d}, %d, %d, "%s"},\n' % (x['id'], *x['st'], x.get('clip') or 0, x.get('max') or 0, x.get('fire') or '') for x in g if x.get('st')) + '};\n')
print(len(items), len(slots), sum(1 for x in g if x.get('st')), sorted(set(slots.values())))
