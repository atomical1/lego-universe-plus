// Offline reference model. Only a trusted harness supplies completed objectives.
import { DatabaseSync } from 'node:sqlite';

const openings = new Set(['NS01', 'NS02', 'PC01', 'AG03', 'PP02-open', 'S602-open',
  'MB01', 'RC01', 'DF01', 'PB01']);
const chapters = new Map([['PP02-clear', 'PP02-open'], ['S602-clear', 'S602-open']]);
const finales = new Map([['PP-final', 'cargo-crane'], ['S6-final', 'wind-up-drill-pet']]);
const veteran = new Map([['NS01', 'skunk-drummer'], ['AG03', 'shield-appearance'],
  ['PP-final', 'PP-stamp'], ['S6-final', 'S6-stamp']]);
const sets = [
  [['NS01', 'NS02', 'PC01'], 'pet-stage'],
  [['MB01', 'RC01', 'DF01'], 'co-pilot'],
];
const thresholds = { slot5: 6420, rank3: 40870, cap: 124370 };

function check(ok, message) {
  if (!ok) throw new Error(message);
}
function natural(x) {
  check(Number.isSafeInteger(x) && x >= 0, 'Expected nonnegative integer');
  return x;
}
function issueRank(s, rank) {
  if (s.ranks.includes(rank)) return;
  s.ranks.push(rank);
  s.vouchers.push(rank);
}
function deliver(s, item) {
  if (s.items.includes(item)) return;
  if (s.items.length < s.capacity) {
    s.items.push(item);
    s.pending = s.pending.filter(i => i !== item);
  } else if (!s.pending.includes(item)) {
    s.pending.push(item);
  }
}
function first(s, key, action) {
  if (Object.hasOwn(s.receipts, key)) return;
  const { score, tokens, coins } = s;
  const native = action() ?? 0;
  s.receipts[key] = { native, supplemental: s.score - score - native,
    tokens: s.tokens - tokens, coins: s.coins - coins };
}

export class Journal {
  #db;
  #hook;
  #catalog;
  constructor(path, { enabled = false, hook = () => {}, catalog = [] } = {}) {
    if (enabled !== true) return;
    this.#hook = hook;
    this.#catalog = new Map(catalog.map(c => [c.item, { ...c }]));
    check(this.#catalog.size === catalog.length, 'Duplicate item');
    const db = this.#db = new DatabaseSync(path);
    try {
      db.exec('PRAGMA busy_timeout=5000; PRAGMA synchronous=FULL; BEGIN IMMEDIATE');
      const version = db.prepare('PRAGMA user_version').get().user_version;
      if (version === 0) {
        check(!db.prepare("SELECT 1 FROM sqlite_schema WHERE type='table'").get(),
          'Use an empty disposable store');
        db.exec(`CREATE TABLE plus_profiles(id TEXT PRIMARY KEY, data TEXT NOT NULL);
                 PRAGMA user_version=1;`);
      } else {
        check(version === 1 && db.prepare("SELECT 1 FROM sqlite_schema WHERE name='plus_profiles'").get(),
          'Unknown store version');
      }
      db.exec('COMMIT');
    } catch (err) {
      db.close();
      throw err;
    }
  }
  close() {
    this.#db?.close();
    this.#db = undefined;
  }
  #read(id) {
    check(this.#db, 'Journal disabled');
    check(typeof id === 'string' && id.trim(), 'Invalid character');
    const row = this.#db.prepare('SELECT data FROM plus_profiles WHERE id=?').get(id);
    if (!row) return;
    const state = JSON.parse(row.data);
    check(state.ruleset === '1.0', 'Unknown ruleset');
    return state;
  }
  state(id) {
    const s = this.#read(id);
    check(s, 'Not enrolled');
    return s;
  }
  summary(id) {
    const {score, tokens, coins, openings, slot5, vouchers, items, catchup} = this.state(id);
    return {score, tokens, coins, openings, slot5, vouchers, items, catchup};
  }
  // One locked read-modify-write stores receipts and balances together.
  #change(id, mutate) {
    const db = this.#db;
    if (!db) return;
    db.exec('BEGIN IMMEDIATE');
    try {
      const next = mutate(this.#read(id));
      db.prepare(`INSERT INTO plus_profiles VALUES(?,?)
        ON CONFLICT(id) DO UPDATE SET data=excluded.data`).run(id, JSON.stringify(next));
      this.#hook('beforeCommit');
      db.exec('COMMIT');
    } catch (err) {
      if (db.isTransaction) db.exec('ROLLBACK');
      throw err;
    }
    this.#hook('afterCommit');
  }
  #update(id, fn) {
    this.#change(id, s => {
      check(s, 'Not enrolled');
      fn(s);
      return s;
    });
  }
  enroll(id, { score, faction = 'fixture', kits = ['pilot'], capacity = 20 }) {
    this.#change(id, existing => {
      if (existing) return existing;
      check(natural(score) <= thresholds.cap, 'Outside fixture range');
      check(faction && Array.isArray(kits) && kits.length && kits.every(k => typeof k === 'string' && k),
        'Faction and owned kits required');
      const s = { ruleset: '1.0', score, faction, kits, active: kits[0], capacity: natural(capacity),
        tokens: 0, coins: 0, openings: [], slot5: false, catchup: 0, ranks: [], vouchers: [],
        items: [], pending: [], books: [], trials: [], receipts: {} };
      if (score >= thresholds.rank3) issueRank(s, 3);
      return s;
    });
  }
  complete(id, key, { native = 0, veteranClear = false, cartSaved = false } = {}) {
    this.#update(id, s => {
      const opening = openings.has(key);
      const parent = chapters.get(key);
      check(opening || parent || finales.has(key), 'Unknown objective');
      check(!parent || s.openings.includes(parent), 'Opening required');
      check(!cartSaved || key === 'AG03', 'Invalid bonus');
      check(!veteranClear || veteran.has(key), 'Unknown Veteran objective');
      natural(native);
      first(s, key, () => {
        let budget = 0;
        if (opening) {
          s.openings.push(key);
          if (s.openings.length <= 2) budget = 2125;
          else s.tokens += 5;
          for (const [keys, item] of sets) {
            if (keys.includes(key) && keys.every(k => s.openings.includes(k))) deliver(s, item);
          }
        } else if (parent) {
          budget = 6890;
          s.tokens += 60;
          s.coins += 3000;
        } else deliver(s, finales.get(key));

        // native is the actual same-objective delta, not already in the snapshot.
        check(native <= thresholds.cap - s.score, 'Native delta exceeds fixture headroom');
        s.score += native;
        s.score += Math.min(thresholds.cap - s.score, Math.max(0, budget - native));
        if (opening && s.openings.length === 2) {
          s.catchup = Math.max(0, thresholds.slot5 - s.score);
          s.score += s.catchup;
          s.slot5 = true;
          issueRank(s, 2);
        }
        if (s.score >= thresholds.rank3) issueRank(s, 3);
        return native;
      });
      if (cartSaved) first(s, 'AG03:cart', () => deliver(s, 'model-pack'));
      if (veteranClear) first(s, key + ':veteran', () => {
        s.tokens += 10;
        deliver(s, veteran.get(key));
      });
    });
  }
  setCapacity(id, capacity) {
    this.#update(id, s => {
      check(natural(capacity) >= s.items.length, 'Occupied slots');
      s.capacity = capacity;
      for (const item of [...s.pending]) deliver(s, item);
    });
  }
  switchKit(id, kit) {
    this.#update(id, s => {
      check(s.kits.includes(kit), 'Unowned kit');
      s.active = kit;
    });
  }
  passTrial(id) {
    this.#update(id, s => {
      check(s.slot5 && s.ranks.includes(3), 'Trial locked');
      first(s, 'trial:' + s.active, () => { s.trials.push(s.active); });
    });
  }
  redeem(id, item) {
    this.#update(id, s => {
      const c = this.#catalog.get(item);
      check(c && c.faction === s.faction && s.kits.includes(c.kit) && c.valiant === false &&
        c.book && s.score >= natural(c.minScore), 'Ineligible item');
      if (!s.vouchers.includes(c.rank) || s.items.length >= s.capacity ||
          s.items.includes(item) || s.pending.includes(item)) return;
      first(s, 'fitting:' + c.rank, () => {
        s.vouchers = s.vouchers.filter(r => r !== c.rank);
        if (!s.books.includes(c.book)) s.books.push(c.book);
        deliver(s, item);
      });
    });
  }
}
