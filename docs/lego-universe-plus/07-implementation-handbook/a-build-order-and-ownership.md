# A  •  Build order and ownership

[Back to 07  •  Implementation handbook](README.md)

**Deliverable** · A private, solo-completable extension to the final era of LEGO Universe. The payoff is a real choice of what to do next. Keep funny failures, familiar jumps, the sound of a Quick Build and the satisfaction of finding a shortcut.

## Start with a clean comparison

Play a clean character through the first faction choice. Save a second copy immediately after joining. Time the current trip from launchpad to first meaningful decision. Preserve the original hub, faction identity, gear, pets, achievements, missions and routes as the comparison. Record what the selected server actually supports. The design does not assume a working fork, maps or modified client have been provided.

**Scope** · 16 original destinations, eight new open worlds, two Ninjago dungeons, 12 kits, 45 levels, three existing ranks. Frostburgh is a return. Properties and instances count under their home world. Leave extra classes, Rank 4, a level-cap increase, forced PvP, cash shops and calendar requirements out of this release.

## Work queue

| Work | Needs | Deliver and prove |
| --- | --- | --- |
| 00 · Baseline and compatibility | Existing project or a user-selected DLU checkout, matching test assets for runtime checks | Record versions, data paths, save boundaries and G’s capability results. Build a disabled extension and round-trip an unchanged save. |
| 01 · Progress and saves | B, isolated tests can start immediately | Implement the character journal, once-only grants and recovery. Pass I01–I05 on a disposable store. |
| 02 · Travel | 00 for integration, G | Validate a map manifest and both ends of every route. Show only available trips. Return to Nimbus after an interrupted transfer. |
| 03 · Combat | 00 controls and C | Prove Knight and Engineer first. Test cover, refunds, swaps and a six-action loadout in the practice room. |
| 04 · First playable route | 01–03, H | Complete the four pilot jobs and both short boss tests under the same save. Verify time to skill five, route switching and a second character. |
| 05 · Original worlds | 04, F | Provide the remaining original adventures, all six properties and the hub trials. Keep each cluster independently switchable. |
| 06 · Roster | 03 and pilot review | Complete the other ten kits, run each trial with five moves and verify all 12 can solve a shared build encounter. |
| 07 · First five maps | 02 and 04, D and E | Finish Port Plunder and Sector 6 first. Add Vanguard, Tar-ranno and Spikes Peak. Validate each set of five chapters and its zero-preparation finale. |
| 08 · Longer expeditions | 05 and 07, D and E | Complete Kingdoms, Cinder Isle, Brick Mesa and both dungeons. Verify two distinct solo routes to 45 and one early visit to every late region. |
| 09 · Release candidate | 05–08, I | Run the full regression set. Archive exact versions, results, failed cases, load times, tuning changes and a tested rollback. |

## Implementation log · 18 December 2026

**02 / 04 · Expedition departures enabled** · The local Release server is running with `plus_worlds=1`. Character selection and Venture Explorer reported ready. After joining a faction, use `/voyage port` or `/voyage rail` at Nimbus Station. Visit the marked stations on foot. `/voyage` repeats directions, `/voyage pause` lets you switch objectives, and `/voyage home` returns to Nimbus.<br />**Worlds** · Port Plunder and Sector 6 run in dedicated instances of the supplied Portabello and Robot City environments. Each has six spawned landmarks, a chapter and a finale. Both zones loaded in the isolated WorldServer. Detour found a complete walkable path from each spawn to each station. Some existing map objects logged missing paths and behavior 0. Client rendering, collision and a player round trip still need confirmation. Custom terrain and the rest of the chapters remain open.<br />**01 · First-clear payouts enabled on SQLite** · The first two qualifying openings pay up to 2,125 U-Score each, with catch-up to 6,420 on the second. Each short chapter pays up to 6,890 U-Score, 3,000 coins and 60 native faction tokens by mail. `/rewards` lists receipts. The isolated character run completed both routes and both finales, reopened the database and repeated completion saves. It recorded 18,030 U-Score gained, 6,000 coins, two 60-token attachments and one each of construction crane model 11632 and mobile drill model 12505. The models are interim souvenirs. The exact keepsakes and in-client pickup remain open. `/pilot` practice stays unpaid.

**03 · Knight and Engineer fittings deployed** · The supplied client has six core pieces per rank and kit. Rank 2 uses the Nimbus Plaza faction vendors. Rank 3 uses Nexus Tower. The native book teaches the achievement needed to equip the item, so a missing book must travel with the gear. Use `/fit` to locate your faction vendor, then stand beside them and choose a piece, for example `/fit 2 weapon` or `/fit 3 chest`. The choices are head, chest, legs, weapon, offhand and back. Rank 2 requires level 15 and Rank 1 learned. Rank 3 requires level 30 and Rank 2 learned. The server checks existing gear, books, outstanding mail and bag space. A successful fitting commits the receipt and attachments together without charging currency. In the isolated server, all four vendor NPCs spawned from the packed client after the first world updates. Both expedition instances loaded and the two-chapter payout run passed again. An expired shuttle request can no longer redirect a player after a retry. The local Release executable is installed for newly spawned worlds. No live character exists yet. Client travel, vendor redemption, mailbox pickup and equipping gear still need an in-game session.

## Implementation log · 17 December 2026

**00 · Local play** · Nexus and Darkflame share the 1.10.64 client at [localhost](http://localhost). The existing civilian account lacked the play key required by AuthServer. Issued one local key and kept the password and key checks enabled. MasterServer confirmed Auth, Chat, character selection and the Venture Explorer starting zone were ready. The player can now open Nexus and select LEGO Universe Plus. First login and character creation remain unconfirmed.

**04 · Nimbus Station** · The Release WorldServer build succeeded. Both running zones loaded `plus_concert=1`. After joining a faction, use `/concert` at Nimbus Station to start Red Blocks. Quick Build four instruments and follow the floor cues. `/concert off` pauses the job. In-client play remains unverified. Live payouts stay off.

**04 · Route board and wall practice** · Deployed a new WorldServer for subsequent zone launches while leaving character selection and Venture Explorer online. In Avant Gardens, `/plus` shows the two jobs and their saved progress. After joining a faction, use `/wall` on flat ground. Movement chooses a post, a barricade or bouncer, the two catches and the optional cart rescue. The prototype uses personal cues and a practice meter. It does not spawn new scenery or grant items. Client handling still needs a player session.

**03 · Knight and Engineer movement previews** · Installed the Release WorldServer with `plus_spar=1` for newly launched zones. On flat ground in Avant Gardens, try `/spar knight` and jump on GO twice, then back up for cover. With `/spar engineer`, move left and right to place the towers, return to center to link them, reclaim the left tower after the courier slows, then move forward to repair the bridge. `/spar off` exits. These use the combat timing and cost rules, with personal cues instead of visible enemies and structures. They do not unlock gear, damage enemies or award mastery. The wall prototype now saves separately under `AG03Practice`. The local login and starting zone processes remained online. First client session and control tuning are still open.

**00 · Login correction** · The original player record had an empty name. The earlier key check missed this. A separate named, non-admin player now has an active local play key. The empty record’s mistakenly issued key is inactive. The named player’s key is active. MasterServer now rejects empty account setup input on its next start. Authentication and character selection stayed online. The idle tutorial zone closed normally and will start on demand. Client login is still unconfirmed.

**04 · Port Plunder and Sector 6** · Installed the Release WorldServer with `plus_pilot=1` for newly launched zones. In Venture Explorer, Avant Gardens or Nimbus Station, `/pilot` opens a two-step choice menu. Direct commands are `/pilot crane`, `/pilot freight`, `/pilot statue` and `/pilot drill`. Players can move or use numbered choices. The two jobs unlock the winch and cart assists. Both finales are available immediately. Practice checkpoints live under `pilotPractice` in character XML. Replays preserve completed runs. These prototypes use existing terrain. Dedicated maps, Veteran integration, live payouts and in-client verification remain open.

**02 / 04 · Live routes in development** · Confirmed packed terrain and navigation data for Portabello (1604) and Robot City (1602). Building distinct Plus instances on those existing environments, with a Nimbus return and separate objective records. These are playable layouts on supplied terrain. Original custom terrain remains open.

## Implementation log · 14 December 2026

**00 · Client configured.** DarkflameUniverse/DarkflameServer on `main` at `7bc42293` plus local edits. All seven submodules verified. MasterServer, AuthServer, ChatServer and WorldServer built in Release x64. Fixed the incorrect failure code on successful migration and account setup exits. The migrations-only rerun exited 0. SQLite integrity checks passed for both databases. No account created, client login, control test or live trip yet.

**01 · Offline prototype in progress.** 11 tests passed with Node 24.22.3 and SQLite 3.54.1. The suite covers offline versions of I01–I06. Replaying NS01 after reconnect held at 4,295. S602-open then reached 6,420 with one voucher. Process exits on both sides of commit, two writers, full bags and repeated voucher redemption preserved one logical award. All in-game cases remain open.

**Project root** · `the repository checkout`. See `plus/README.md` for build commands, code paths and test boundaries. Release WorldServer rebuilt. All 145 native tests passed with CTest, including Plus.Combat, Plus.Rewards, PlusPractice.KnightAndEngineer and SavingTest.PlusSQLiteReconnect. Log at `build/server/plus-ctest.log`. The standalone Node journal passed 11 tests.

**00 · Source trace at 7bc42293.** Mission::YieldRewards updates the live character. Character::SaveXMLToDatabase serializes components into one XML snapshot. SQLite and MySQL both update the character row. Overflow mail can be separate, so keep Plus payouts disabled. CharacterComponent::SendToZone saves before handing off to the world server. Entity selects the landing on arrival. No client session has run.

**01 · Native freight checkpoints verified.** `Character::StageFreightEvent` stores S602 in the character XML. Require a repair and the far sensor, then count two distinct loads in either order. Plus.Checkpoints covers disabled mode, derailment, duplicate evidence and invalid saves. SavingTest.PlusFreightRoundTrip exercises the serializer. SavingTest.PlusSQLiteReconnect rolls back a delivery in the server’s SQLite backend, reopens the disposable database, retries once and checks the second character’s row is unchanged. No in-game trigger or live payout is enabled.

**02 · Offline travel checks passed.** [Plus.Travel](http://Plus.Travel) exercised 43 links between 26 destinations in both directions with synthetic map IDs. It rejects missing and disabled destinations, duplicate IDs and stale replies. A trip saved in character XML survived reload and recovered to its origin when the destination went offline. The fallback is Nimbus if the origin is unavailable. Native launchers remain unchanged.

**01 · Native reward persistence verified on SQLite.** A disposable profile committed pilot rewards, reopened the database and replayed the same keys. A stale session could neither issue a second claim nor overwrite the newer save. A receipt and its score, coins, token balance and pending fitting entitlement share one character XML write. The MySQL implementation compiled and still needs a live database test. The reward test flag defaults to off.

**03 · Knight and Engineer practice tests passed.** Six actions per kit are modeled in C++. The 45-second attempts restrict players to five slots. Knight used two timed blocks and wall cover. Engineer linked both turrets, slowed a courier, reclaimed one and completed the bridge. The tests checked the 600 ms brace, failed casts, costs, one-time refunds, cooldown restoration, per-kit mastery and cross-profile rejection. Combat contacts and eligibility are simulated. No client input, animation or live map has been tested.

**00 · Nexus LU Launcher configured.** Verified the Windows x64 archive from [Nexus 2.4.1](https://github.com/TheNexusAvenger/Nexus-LU-Launcher/releases/tag/V.2.4.1) against the release digest. The saved profile selects LEGO Universe Plus at `localhost` and uses the existing 1.10.64 client. Use `1 - Start Darkflame Server` before `2 - Nexus LU Launcher` in the project folder. The first account setup exits after creation. Restart the server once. Neither the launcher nor a login session has been opened.

**00 · Offline configuration check passed.** `node plus/check-client.mjs` confirmed that Nexus and Darkflame select the same client and address. The packed catalog and ZoneTable agree on zones 1000, 1100 and 1200. Checked 24 core pieces through ComponentsRegistry type 11. Knight sets 8/9 and Engineer sets 3/4 require levels 15/30 plus kit-specific achievements and flags.

**01 · Voucher reservations and recovery.** WorldServer rebuilt. All 145 native and 11 journal tests passed. A full bag kept the voucher pending. The SQLite test reopened a reservation, rejected duplicate claims and conflicting delivery evidence, then confirmed once. The tests supplied inventory and mail evidence. Live item issuance and mail reconciliation remain open. No local MySQL installation was found. The isolated SQL check is in `plus/mysql-check.sql` and has not run.

**Next** · Establish a disposable Classic control after local account setup. Test login, inventory, movement, Quick Build, property save, relog and transfer. Bind the vendor to authoritative item and mail records before live redemption. Keep Plus test flags off for the control.

**Client evidence** · The supplied packed 1.10.64 archive matched the [upstream SHA-256](https://github.com/DarkflameUniverse/DarkflameServer/blob/main/README.md#verifying-your-client-files) `c1531bf9401426042e8bab2de04ba1b723042dc01d9907c2635033d417de9e05`. Both the archive and extracted folder are excluded from local Git tracking. The local server loaded 127 packs and 63,388 file entries. The converted CDServer database contains 1,056 zone records. LevelProgressionLookup confirms 2,170 / 6,420 / 40,870 / 124,370 at levels 10 / 15 / 30 / 45. Level cap is 45. No fixture adjustments needed.

## Hand this to the first coding agent

> Start with 00 and 01. Read B, G, H and I. Inspect the actual repository and its instructions. Identify the existing reward, character-save and zone-transfer paths. Work in a separate profile. Add a failing test for completing the same job twice across a reconnect, then implement the smallest persistent change that makes it pass. Report changed files, exact tests, unresolved client requirements and the next unblocked ticket. Keep the main campaign playable.

**Work in parallel** · Give one owner exclusive responsibility for persistence and the ID registry. Other owners can prepare the roster, encounter logic and world layouts against that interface. Freeze shared identifiers before integration. Each change includes a test, a way to turn it off, and a short playthrough demonstrating the decision it creates.

## Which document decides?

B owns progression and payouts. C owns active skills and trials. D owns chapter IDs and objectives. E owns finales and dungeon rules. F owns original-world completion and local rewards. G owns travel and client constraints. H specifies the pilot within those rules. I records checks and revisions. The original pages describe player intent. A historic source can explain an idea but cannot silently change a rule.

**If a test fails** · Fix the owning rule, affected overview and expected result in one revision. Keep existing keys or explicitly migrate them. Do not renumber completed content.
