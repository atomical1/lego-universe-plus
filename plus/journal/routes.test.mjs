import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Journal } from './journal.mjs';

async function withJournal(run) {
  const dir = await mkdtemp(join(tmpdir(), 'journal-test-'));
  const path = join(dir, 'journal.sqlite');
  try {
    await run(path);
  } finally {
    await rm(dir, { recursive: true, force: true });
  }
}

test('I01: completion persists and opening grants a rank 2 voucher', async () => {
  await withJournal(async (path) => {
    let journal = new Journal(path, { enabled: true });
    journal.enroll('pilot', { score: 2170 });
    journal.complete('pilot', 'NS01');
    assert.equal(journal.state('pilot').score, 4295);
    journal.close();

    journal = new Journal(path, { enabled: true });
    journal.complete('pilot', 'NS01');
    assert.equal(journal.state('pilot').score, 4295);
    journal.complete('pilot', 'S602-open');
    assert.deepEqual(journal.summary('pilot'), {
      score: 6420,
      tokens: 0,
      coins: 0,
      openings: ['NS01', 'S602-open'],
      slot5: true,
      vouchers: [2],
      items: [],
      catchup: 0,
    });
    journal.close();
  });
});

test('I02: AG03 and PP02-open converge in either order', async () => {
  await withJournal(async (path) => {
    const journal = new Journal(path, { enabled: true });
    journal.enroll('first', { score: 1000 });
    journal.enroll('second', { score: 1000 });

    journal.complete('first', 'AG03');
    journal.complete('first', 'PP02-open');
    journal.complete('second', 'PP02-open');
    journal.complete('second', 'AG03');

    for (const id of ['first', 'second']) {
      assert.equal(journal.state(id).score, 6420);
      assert.equal(journal.state(id).catchup, 1170);
    }
    journal.close();
  });
});

test('I03: finale is idempotent and independent of job order', async () => {
  await withJournal(async (path) => {
    const journal = new Journal(path, { enabled: true });
    journal.enroll('before', { score: 2170 });
    journal.enroll('after', { score: 2170 });

    journal.complete('before', 'PP-final');
    assert.deepEqual(journal.state('before').openings, []);
    journal.complete('before', 'PP02-open');
    journal.complete('before', 'PP02-clear');
    journal.complete('before', 'RC01');
    journal.complete('before', 'PP-final');

    journal.complete('after', 'PP02-open');
    journal.complete('after', 'PP02-clear');
    journal.complete('after', 'RC01');
    journal.complete('after', 'PP-final');

    for (const id of ['before', 'after']) {
      const state = journal.state(id);
      assert.equal(state.score, 13310);
      assert.equal(state.tokens, 60);
      assert.equal(state.coins, 3000);
      assert.deepEqual(state.openings, ['PP02-open', 'RC01']);
      assert.deepEqual(state.items, ['cargo-crane']);
    }
    assert.deepEqual(journal.state('before').openings, journal.state('after').openings);
    journal.close();
  });
});

