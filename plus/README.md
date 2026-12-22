# LEGO Universe+ server work

[Build order](https://app.notion.com/p/43615a8414fc810eae7de5f76cc35d81) · [Travel contract](https://app.notion.com/p/43615a8414fc812c963ae8d2b2655457) · [Pilot](https://app.notion.com/p/43615a8414fc81598751eef9d011b281)

Based on DarkflameServer main at `7bc42293`. The native code is in `dGame/dPlus`. The [SQLite reward model](journal/README.md) runs independently. It has no connection to live character balances.

## Start the local game

If Darkflame is stopped, open `1 - Start Darkflame Server` in the project folder. Skip that step if the server is already running. Open `2 - Nexus LU Launcher`, select **LEGO Universe Plus**, press Play and sign in with your local account. It has an active local play key. When running MasterServer in a console, quit the game before stopping it with Ctrl+C.

Nexus 2.4.1 uses the current packed client in `client-1.10.64` and targets `localhost`. The profile is in the launcher's standard `.nlul/launcher.json`. Run `node plus/check-client.mjs` from the project root to compare it against the server settings, client catalog and content database. This check does not open the game or prove that a zone loads. The previous script is backed up in the build folder with a .disabled extension.

## Live expeditions

Create a character, play through the tutorial and join a faction. At Nimbus Station, choose either departure. Each takes you into a dedicated instance with six marked stations. Walk to a station on foot to act. To repeat an action there, leave the station and re-enter. Use `/voyage` to refresh directions, `/voyage pause` to change jobs, and `/voyage home` to return to Nimbus. Check `/rewards` for first clears and lifetime faction tokens.

| At Nimbus | Start the chapter | Start the finale |
| --- | --- | --- |
| `/voyage port` | Walk to the Crane. Free the hook, balance the crane, lower the crate over the east pier and deliver four units. | Walk to the Fish plinth. Ring the bell and get the statue ashore before the ship leaves. |
| `/voyage rail` | Walk to the Turnout. Repair the line, send the empty cart and deliver two loads. | Walk to the Drill. Aim it at both seams, build the step, lift the latch and remove the power brick. |

Each of the first two eligible openings pays up to 2,125 U-Score. After the second, the character catches up to at least 6,420 U-Score. The Red Blocks concert counts toward those two openings. Later openings give five faction tokens. Each first chapter clear pays up to 6,890 U-Score, 3,000 coins and 60 faction tokens. Score stops at the level cap. Check the in-game mailbox for tokens and first-finale souvenirs. The construction crane and mobile drill models are interim prizes. The planned custom keepsakes are still in development.

The second opening also earns a Rank 2 fitting. A qualifying expedition payout at 40,870 total U-Score unlocks Rank 3. Use `/fit` in Nimbus Plaza for Rank 2 or Nexus Tower for Rank 3 to locate your faction vendor. Stand beside them and use `/fit 2 weapon` or `/fit 3 chest`. Choose head, chest, legs, weapon, offhand or back. Sentinel Knights and Assembly Engineers must know the previous rank. Rank 2 requires level 15 and Rank 3 requires level 30. Leave room for the item and a missing book. Check your mailbox and read the book before equipping the piece. No coins or tokens are spent.

The live routes use Portabello and Robot City terrain from the supplied client. Custom geometry, additional chapters and Veteran modes are unfinished. The two zones loaded in isolated WorldServer processes and the server verified paths to all twelve stations. Client travel, collision and mailbox collection still need a player session.

## Practice and other activities

Type `/pilot` on flat ground in Venture Explorer, Avant Gardens or Nimbus Station to open the practice menu. Type `/plus` to see the board. These encounters use existing terrain, movement and personal cues. No live XP, inventory or mastery is granted.

### Port Plunder and Sector 6 practice

Choose a route, then either the job or its finale. Each finale is available immediately. Face forward with the camera behind you, walk in the indicated direction, then return to your starting point. In tight spaces enter `/pilot 1`, `/pilot 2` and so on in the order shown. Use `/pilot off` to pause. An unfinished route resumes from the character's practice checkpoint. Replays leave the original completion intact.

- `/pilot crane` lets you balance the hook with blocks or water. Line up the crate and choose between two trips or a pontoon. Finishing unlocks the fast winch.
- `/pilot statue` starts The Original Copy. Bring the statue back before the ship sails. Try the winch at low tide, flotation at high tide or a replica at either tide.
- `/pilot freight` lets you inspect a looping cart, repair the turnout and wait for the far sensor. Send two loads separately or reinforce the line. Completing both unlocks the heavy cart.
- `/pilot drill` starts End of the Line. Aim at both seams, then climb into the cabin. Use the heavy cart or build a junction during a warning to redirect a pass.

### Other activities

- On open ground, face forward with the camera behind you. Use `/spar knight`. Jump on GO twice, then move backward and hold to take cover.
- Use `/spar engineer`. Go left, then right, then back to center. Wait for the courier, return to the left tower and run forward to repair the bridge. Use `/spar off` to stop either drill.
- After joining a faction, use `/wall` in Avant Gardens. Step left or right to lure the burrower, then return to the starting point between moves. Choose a build, wait for the shell to open, and step toward an unopened catch. Backward cuts the cart free. Forward opens the latch once both catches are open. Use `/wall off` to pause.
- After joining a faction, use `/concert` at Nimbus Station's Red Blocks stage. Quick Build the four instruments in any order, then walk the patterns shown in chat. Use `/concert off` to pause.

Source defaults are off. The local installation enables `plus_worlds`, `plus_pilot`, `plus_spar`, `plus_wall` and `plus_concert` in `build/server/worldconfig.ini`. Each zone reads them on startup. The two payout and freight test switches stay off.

## Reproduce on this PC

The source folder stays at `C:\Users\Preston\Documents\Lego Universe Plus`. The upstream CMake project rejects spaces, so the build uses this PC’s short alias. From PowerShell at the project root, use the following commands. Initial configuration fetches dependencies. The tests use the repository fixture and do not need a game client.

```powershell
$tools = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
$root = 'C:\Users\Preston\DOCUME~1\LEGOUN~1'
$build = "$root\build\server"
& "$tools\cmake.exe" -S $root -B $build -G 'Visual Studio 18 2026' -A x64 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' '-DFETCHCONTENT_UPDATES_DISCONNECTED=ON'
& "$tools\cmake.exe" --build $build --config Release --target PlusTravelTests PlusCheckpointTests PlusRewardTests PlusCombatTests dCommonTests dGameTests WorldServer --parallel 4
& "$tools\ctest.exe" --test-dir $build -C Release --output-on-failure
node --test plus/journal/routes.test.mjs plus/journal/recovery.test.mjs
```

For a quick native check, append `-R '^(SavingTest\.|Plus\.|PlusPractice\.)'` to the CTest command. The standalone checkpoint test removes the new node from the changed document and compares its compact XML to the original. PlusFreightRoundTrip pairs the real serializer with the TestSQL stub. PlusSQLiteReconnect uses the server's SQLite backend with a temporary charxml table, rolls back a delivery, closes and reopens the database, then verifies the retry and a second character's untouched row. It checks the path and database type before connecting.

## 00 · What the server actually does

| Boundary | Source and consequence |
| --- | --- |
| Reward | `dGame/dMission/Mission.cpp` calls `YieldRewards` during `Complete`. At cap a native mission may convert score into coins. Plus must apply its separate clamp and record the actual native delta. |
| Character | `dGame/Character.cpp` sends the current document through `Entity::UpdateXMLDoc`, then `WriteToDatabase`. `InventoryComponent::UpdateXml` writes bags and items, and `CharacterComponent` writes score to `char/@ls`. |
| Persistence | `dDatabase/GameDatabase/{SQLite,MySQL}/Tables/CharXml.cpp` compares the previous XML byte-for-byte before replacing a reward snapshot. On SQLite, `plus_worlds` also protects ordinary saves against stale writes. Expedition attachments and their receipts share a transaction. Classic overflow mail follows its own path. |
| Actions | `InventoryComponent::FindSkill` resolves the active gear skill from the object template. `SkillComponent::CastSkill` resolves the behavior. `QuickBuildComponent::CompleteQuickBuild` dispatches `OnQuickBuildComplete` to the object script. A completed build alone cannot prove the test cart reached its sensor. |
| Travel | `CharacterComponent::SendToZone` uses `dNet/ZoneInstanceManager.cpp` to request a destination, saves before transfer and destroys the old entity. `Entity.cpp` selects a saved pad, target scene or zone spawn. `WorldServer.cpp` handles disconnects. `FvDragonInstanceServer::OnPlayerLoaded` is an existing zone hook. The request callback map is transient. |

## 01 · Freight checkpoint

`plus_freight_checkpoints=0` is the default in worldconfig.ini. A missing flag also disables staging. Keep it off on any live server. The test enables it only in its own configuration. The server hook is `Character::StageFreightEvent`. No packet, command or live map emits these test events.

A repaired turnout persists first. The far sensor for the repaired test cart marks S602-open. Load A and load B may arrive in either order, once each. A derailment never revokes a delivered load. Two distinct loads mark S602-clear. A stage change modifies the in-memory document until the normal character save. Reaching a stage does not issue an item, score or voucher. The server must verify builder, cart, instance and load identity before sending events.

## 02 · Travel

`Travel.cpp` contains 43 bidirectional links across 26 logical destinations. VE is the return instance. `WorldGrants.cpp` enables the Nimbus (1200) connections to Portabello (1604) and Robot City (1602) using clone 62004 on the two destination maps. The original launchers and ordinary instances remain available.

`StageTrip` records the caller's unique trip ID, origin and destination with both pad names and fingerprints. Persist the snapshot before handoff. `ResolveTrip` checks a matching response once and returns the destination, saved origin or Nimbus. If the manifest has no safe fallback, keep the pending record. Store the resolved landing and cleared trip together before acknowledging arrival. Neither operation changes a quest or pays a reward. `Worlds.cpp` uses the native zone transfer and resolves the saved trip on the first grounded movement.

## 01 · Pilot reward persistence

Leave `plus_reward_test_mode=0` in worldconfig.ini outside a disposable test server. The mode guards all writers while enabled, including sessions that loaded before enrollment. A profile with a reward ledger also uses conditional saves after the flag is turned off. Restart all writers together when changing mode. No runtime quest or public packet invokes this test API.

Use `Character::CommitPlusReward` with a server-confirmed faction enrollment followed by trusted completion events. NS01, AG03, RC01, PP02 and S602 are the pilot subset. S602 reads checkpoint evidence. Other events require trusted proof at the call site. The supplied native score delta must already be in the component balance. Each receipt records native score, top-up, catch-up, coins and tokens. Rank vouchers are pending entitlements. The ledger records lifetime tokens. The live SQLite implementation sends native faction token attachments through the mailbox. Only a successful conditional write updates the in-memory balances. On a conflict, discard the stale session and reload the authoritative save before any further play.

The SQLite regression challenges a successful claim with both an old snapshot and a stale autosave, then reopens the file to check replay and chapter credit. MySQL support is compiled only. The Node journal remains a separate model for redemption and crash scenarios.

### Fitting voucher checks

`ReservePlusFitting` and `ConfirmPlusFitting` use the same conditional write as pilot rewards. Supply the vendor's validated kit, faction, level, ownership, non-Valiant item, book and free-space evidence. Reserve exactly once, then reconcile the exact item and any missing book before confirming. If both inventory and mail report the item, leave the reservation unresolved. Full bags retain the voucher. The live SQLite path checks the current vendor, matching faction, previous kit rank, actual equip level, inventory, vault and mail. It enqueues gear and any missing book, checks the attachments and commits the voucher receipt in the same transaction. The client collects each attachment separately. Only Knight and Engineer are wired.

The client’s six core pieces per set require level 15 for Rank 2 and 30 for Rank 3. Knight sets 8 and 9 require achievement IDs 569 and 570 respectively and player flag 49. Engineer sets 3 and 4 require 547 and 548 respectively and flag 47. Resolve each LOT via ComponentsRegistry type 11 before reading ItemComponent. Preserve the native checks. Use `plus/mysql-check.sql` only in a disposable MySQL schema to test byte-sensitive conditional updates.

## 03 · Knight and Engineer

`Combat.cpp` models all six actions for each pilot. Absolute times use server milliseconds. Supply validated contacts, geometry and loadout eligibility. Apply the returned effects through the world simulation, with one fractional damage accumulator per source and target. Movement, targeting, health changes and animation are outside this model.

`Practice.h` models five-slot, 45-second attempts. Knight intercepts two charges and uses cover against the third. Engineer links two towers, slows the courier, reclaims one paid tower and completes the bridge. Stage the timers on exit and the per-kit mastery on success in the originating document before saving. No construct or loan is serialized. `PlusPractice.KnightAndEngineer` checks success, failures, cooldown reload and cross-profile rejection. A live practice instance and UI bindings remain open.

## Before release

Use a disposable profile and an untouched Classic control. The 1.10.64 archive hash and CDClient thresholds were verified. Confirm collision, actual landing points, six independent controls, normal save/relog and transfer interruption. Run the same stale-writer regression on MySQL. Test the inventory, mail, ledger and voucher together before integrating rewards. Preserve the previous profile on unknown schema or rules versions.
