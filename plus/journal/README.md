# LEGO Universe+ · Offline character journal

Work 01, design baseline 1.0 · [Build order](https://app.notion.com/p/43615a8414fc810eae7de5f76cc35d81) · [Rules](https://app.notion.com/p/43615a8414fc811db89dca956f350d36) · [Acceptance register](https://app.notion.com/p/43615a8414fc81a2ad8ec74a43b1a7a4)

Run `node --test` from this folder. Tested with Node 24.22.3 and its built-in SQLite 3.54.1. No package installation, game files, credentials or network needed. Tests use temporary files and remove them on completion.

## What to inspect

- `journal.mjs` stores one snapshot per character. An immediate SQLite transaction reads the latest snapshot and commits balances, pending items, kit trials and receipts together. A retry uses the persisted component key. Opening order survives reconnects. A chapter needs its own opening. Either finale can come first.
- `routes.test.mjs` covers I01–I03. Reconnect after NS01 at 4,295 and take S602-open to 6,420. Reverse the order of AG03 and PP02-open from 1,000 and check the 1,170 catch-up. Move PP-final across the chapter route and verify one crane and 13,310 points. RC01 is an opening in both orders.
- `recovery.test.mjs` covers I04–I06 and additional guards. Child processes quit just before commit and just after commit before acknowledgment. Two independent processes replay a Veteran claim. The fitting test verifies that a full bag retains the voucher and a retry after interruption produces one book and one item. Both three-job sets run in all six orders.

## Boundary for integration

The journal defaults to disabled and leaves the supplied path untouched. Use `new Journal(freshTestPath, {enabled:true})` only with a disposable, dedicated SQLite file. Close it with `.close()`. The disabled test uses a synthetic control. No Classic save has been opened or round-tripped.

This reference model accepts trusted results from the test harness. Enrollment means the faction was already chosen. A successful objective, continuous Veteran run, owned kit, inventory space and item catalog must all be proven by a server adapter before use with players. The sample fitting uses a score threshold as a stand-in for an equip-level check. The native parameter is the actual same-objective gain absent from the starting snapshot. Do not feed in a balance already containing that gain. Verify 6,420, 40,870 and 124,370 against the selected build before enabling awards.

Coverage includes selected openings, two short chapters, two finales and selected bonuses. Outstanding work includes checkpoint evidence, long chapters, combined events, real equipment and mail, and integration with the authoritative save. The prototype does not install a server, edit the client, or provide a playable game.

## Next checks

1. **00** · Identify the selected server revision and compatible client, record content fingerprints and trace reward, save and transfer paths. Compare a disposable character with an untouched control after a trip, skill use, property save and relog with the extension disabled.
2. **01** · Add checkpoint and evidence tests. Prove that standing at the switch cannot grant S602-open and that a reconnect cannot count a cargo load twice.
3. **02** · Independently test an offline route manifest for duplicate IDs, unavailable destinations, return landings and interrupted transfers. Keep runtime IDs unassigned until compatibility is established.
