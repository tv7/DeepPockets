# Where each watch's face is printed in its colours (middle across, middle down, half its size, hands 1/0).
# Found from the blue of its mask where it has one; the rest from the sister model with the same layout. Checked by eye.
import gzip, json, sys
DIAL = {
 's01_watchdress_fr1_030':      (.296, .698, .288, 1),
 's01_watchcrowex_fr1_002':     (.354, .646, .256, 1),
 's01_watchcrowex_fr1_001':     (.354, .646, .256, 1),
 's01_watchcasual_fr1_001':     (.264, .734, .256, 1),
 's01_watchnovak_fr1_000':      (.327, .668, .256, 1),
 's01_watchcrowex_mr1_002':     (.354, .646, .256, 1),
 's01_watchblancgiroux_fr1_000':(.354, .645, .240, 1),
 's01_watchcasual_mr1_000':     (.195, .770, .180, 1),
 's01_watchblancgiroux_mr1_000':(.354, .645, .240, 1),
 'watchnovak_mr1_000':          (.327, .668, .256, 1),
 's01_watchblancgiroux_fr1_001':(.354, .643, .240, 1),
 's01_watchsports_mr1_000':     (.288, .698, .225, 0),
 'watchsports_mr1_000':         (.288, .698, .225, 0),
 's01_watchblancgiroux_mr1_002':(.335, .683, .235, 1),
 's01_watchcrowex_mr1_001':     (.354, .646, .256, 1),
 's01_watchnovak_mr1_000':      (.327, .668, .256, 1),
 's01_watchcrowex_mr1_000':     (.354, .649, .257, 1),
 's01_watchblancgiroux_fr1_002':(.335, .683, .235, 1),
 'watchcrowex_mr1_000':         (.354, .649, .257, 1),
 's01_watchcrowex_fr1_000':     (.354, .646, .256, 1),
 's01_watchblancgiroux_mr1_001':(.354, .643, .240, 1),
 's01_watchcasual_mr1_001':     (.264, .734, .256, 1),
 's01_watchdress_mr1_005':      (.352, .650, .260, 1),
}
p = sys.argv[1]
b = json.load(gzip.open(p))
n = 0
for k, v in b['items'].items():
    name = b['models'][v['m']].split('/')[-1].split('_regular')[0]
    if v.get('k') == 'Watches' and name in DIAL:
        v['dial'] = list(DIAL[name]); n += 1
gzip.open(p, 'wt').write(json.dumps(b, separators=(',', ':')))
print(n, 'watches got a face')
