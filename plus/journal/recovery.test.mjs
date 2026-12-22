import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtempSync, rmSync, existsSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';
import { execFile, spawnSync } from 'node:child_process';
import { promisify } from 'node:util';
import { Journal } from './journal.mjs';

const fitting = { item: 'test-boots', faction: 'fixture', kit: 'pilot', rank: 2,
  book: 'test-book', minScore: 6420, valiant: false };
const options = { enabled: true, catalog: [fitting] };
function store(t) {
  const dir = mkdtempSync(join(tmpdir(), 'journal-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  return join(dir, 'test.sqlite');
}
function session(path, run, opts = options) {
  const j = new Journal(path, opts);
  try { run(j); } finally { j.close(); }
}
// A child exits without closing SQLite. Reopening exercises recovery of the file.
function child(path, phase, action) {
  const source = `
    import {Journal} from '${new URL('./journal.mjs', import.meta.url).href}';
    const j = new Journal(process.argv[1], { ...${JSON.stringify(options)},
      hook(step) { if (step === process.argv[2]) process.exit(77); }
    });
    ${action}
    j.close();`;
  return ['--input-type=module', '-e', source, path, phase];
}
function crash(path, phase, action) {
  const r = spawnSync(process.execPath, child(path, phase, action), {encoding:'utf8', timeout:10000});
  assert.equal(r.status, 77, r.stderr || String(r.error));
}
const win = "j.complete('a','NS01',{veteranClear:true});";
for (const phase of ['beforeCommit', 'afterCommit']) {
  test('I04 process exit ' + phase + ' and lost acknowledgment', t => {
    const path = store(t);
    session(path, j => j.enroll('a', {score:2170}));
    crash(path, phase, win);
    session(path, j => {
      const committed = phase === 'afterCommit';
      const s = j.state('a');
      assert.equal(s.score, committed ? 4295 : 2170);
      assert.equal(s.tokens, committed ? 10 : 0);
      assert.equal(s.items.length, committed ? 1 : 0);
      j.complete('a','NS01',{veteranClear:true});
      j.complete('a','NS01',{veteranClear:true});
      assert.equal(j.state('a').score, 4295);
      assert.equal(j.state('a').tokens, 10);
      assert.deepEqual(j.state('a').items, ['skunk-drummer']);
    });
  });

  test('I05 voucher process exit ' + phase, t => {
    const path = store(t);
    session(path, j => {
      j.enroll('a',{score:124370, kits:['pilot','other'], capacity:0});
      assert.throws(() => j.passTrial('a'), /locked/);
      j.complete('a','PP-final');
      j.complete('a','AG03');
      j.switchKit('a','other');
      j.complete('a','PP02-open');
      j.complete('a','PP02-clear');
      j.complete('a','PP-final');
      j.passTrial('a');
      j.passTrial('a');
      j.redeem('a','test-boots');
      const s = j.state('a');
      assert.deepEqual(s.pending,['cargo-crane']);
      assert.deepEqual(s.items,[]);
      assert.deepEqual(s.books,[]);
      assert.deepEqual(s.vouchers,[3,2]);
      assert.deepEqual(s.trials,['other']);
      assert.equal(s.score,124370);
      assert.equal(s.tokens,60);
      assert.equal(s.coins,3000);
      j.setCapacity('a',2);
      assert.deepEqual(j.state('a').pending,[]);
    });
    crash(path, phase, "j.redeem('a','test-boots');");
    session(path, j => {
      const committed = phase === 'afterCommit';
      const s = j.state('a');
      assert.equal(s.vouchers.includes(2), !committed);
      assert.equal(s.books.includes('test-book'), committed);
      assert.equal(s.items.includes('test-boots'), committed);
      j.redeem('a','test-boots');
      j.redeem('a','test-boots');
      j.complete('a','PP-final');
      j.enroll('a',{score:0});
      const final = j.state('a');
      assert.deepEqual(final.items,['cargo-crane','test-boots']);
      assert.deepEqual(final.books,['test-book']);
      assert.deepEqual(final.vouchers,[3]);
      assert.deepEqual(final.pending,[]);
      assert.equal(final.score,124370);
    });
  });
}

test('I04 independent writers race on one character and leave the other untouched', async t => {
  const path = store(t);
  session(path, j => {
    j.enroll('a',{score:1000,capacity:0});
    j.enroll('b',{score:1000});
  });
  const run = promisify(execFile);
  await Promise.all([1,2].map(() => run(process.execPath,child(path,'normal',win.repeat(4)),{timeout:15000})));
  session(path, j => {
    const s = j.state('a');
    assert.equal(s.score,3125);
    assert.equal(s.tokens,10);
    assert.deepEqual(s.pending,['skunk-drummer']);
    assert.deepEqual(j.state('b').receipts,{});
    assert.equal(j.state('b').score,1000);
  });
});

test('00 disabled mode creates no store and leaves an existing file byte-identical', t => {
  const path = store(t);
  session(path, j => j.enroll('a',{score:0}), {});
  assert.equal(existsSync(path),false);
  const control = Buffer.from('untouched test fixture');
  writeFileSync(path,control);
  session(path, j => j.complete('a','NS01'), {});
  assert.deepEqual(readFileSync(path),control);
});

test('Native overlap, surplus, late bonus, prerequisites and cap', t => {
  session(store(t), j => {
    assert.throws(() => j.complete('a','NS01'), /enrolled/);
    j.enroll('a',{score:2170});
    assert.throws(() => j.complete('a','PP02-clear'), /Opening/);
    assert.throws(() => j.complete('a','invalid'), /Unknown/);
    assert.throws(() => j.complete('a','AG03',{native:-1}), /integer/);
    j.complete('a','AG03',{native:125});
    j.complete('a','AG03',{cartSaved:true});
    j.complete('a','AG03',{cartSaved:true});
    j.complete('a','NS01',{native:3000});
    const s = j.state('a');
    assert.equal(s.score,7295);
    assert.equal(s.receipts.AG03.supplemental,2000);
    assert.equal(s.receipts.NS01.supplemental,0);
    assert.deepEqual(s.items,['model-pack']);
    j.enroll('b',{score:124369});
    j.complete('b','S602-open');
    assert.equal(j.state('b').receipts['S602-open'].supplemental,1);
  });
});

test('I06 all six orders for both sets and an unrelated second opening', t => {
  session(store(t), j => {
    for (const [keys,item] of [[['NS01','NS02','PC01'],'pet-stage'],[['MB01','RC01','DF01'],'co-pilot']]) {
      for (const a of keys) for (const b of keys.filter(k => k !== a)) {
        const id = a + b;
        const c = keys.find(k => k !== a && k !== b);
        j.enroll(id,{score:2170});
        j.complete(id,a);
        j.complete(id,b);
        assert.deepEqual(j.state(id).items,[]);
        j.complete(id,c);
        j.complete(id,c);
        assert.deepEqual(j.state(id).items,[item]);
        assert.equal(j.state(id).tokens,5);
      }
    }
    j.enroll('x',{score:2170});
    for (const k of ['MB01','PB01','RC01']) j.complete('x',k);
    assert.equal(j.state('x').slot5,true);
    assert.deepEqual(j.state('x').items,[]);
    j.complete('x','DF01');
    assert.deepEqual(j.state('x').items,['co-pilot']);
  });
});
