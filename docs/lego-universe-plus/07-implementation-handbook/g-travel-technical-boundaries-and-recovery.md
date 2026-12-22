# G  •  Travel, technical boundaries and recovery

[Back to 07  •  Implementation handbook](README.md)

**Working assumption** · A private Darkflame Universe fork with an independently supplied, compatible game client. The working folder for this design contained neither. Paths below are discovery points in the [public upstream tree](https://github.com/DarkflameUniverse/DarkflameServer). Verify each one against the actual revision. All ticket IDs are design keys.

## Compatibility record for work 00

Record the repository revision, build settings, selected character database, client build fingerprint, content database version, map list and whether the client can be extended. Start a throwaway character and keep a separate untouched control. Record a successful baseline trip, inventory, jump, attack, skill, property save and relog. In a second run, turn Plus off and compare.

| Owner | Inspect | First evidence required |
| --- | --- | --- |
| Server rules | dGame, dScripts, tests | Trace one mission award, one active gear skill, one Quick Build and one zone script. Reuse their lifecycle and disconnect handling. |
| Character data | dDatabase, migrations and the actual save serializer | Find where balances, equipment and mission progress become durable. Prove a crash-safe once-only claim before awarding rare items. |
| Transfers | dWorldServer, dZoneManager, dMasterServer | Test two landing points, a missing destination and a mid-transfer reconnect. Preserve travel to every existing destination. |
| Client and content | Local game resources, client records, server content mirror, navigation and collision data | Show a new object with a readable interaction and prove a walkable round trip. A database row alone cannot provide terrain. |
| Interface and input | Actual action bar, bindings, skill activation, inventory and event messaging | Demonstrate six distinct requested skills, a separate basic attack, a Quick Build and a consumable without one action firing another. |

**Server work can start now** · Model grants, prerequisites, routes, checkpoints and encounter decisions in isolated tests. Use existing mission prompts, selectors and safe practice areas for a test build if supported. A test room does not count as a finished world.

**Client dependency** · Six simultaneous labeled actions, custom terrain, new animations, advanced recording, altered movement, bespoke icons and some property behaviors require proof in the chosen client. For an early functional test, try two clearly indicated banks of three skills if supported. Require direct access to all six for the finished build. If the client cannot do this, report the specific missing surface. Keep the original action bar working.

**Map dependency** · Plan each of the eight worlds with its own geometry, lighting, collision, navigation, spawn positions, checkpoints, return landing and local names. Build a traversal blockout before dressing the map. Use original or available project assets. No existing archive is assumed complete. The [Darkflame map discussion](https://github.com/DarkflameUniverse/DarkflameServer/discussions/1554) illustrates why a file path and a playable zone are different things.

## Travel contract

Read each row both ways once the character has joined a faction. Routes describe the intended Plus graph. Preserve existing links outside this table. The tutorial and travel to the original unmodified ship stay separate. F gives the original-world codes, D and E give the new destinations. NS is Nimbus Station. VE here means Return to Venture Explorer.

| From | Connects to | Landing or rule |
| --- | --- | --- |
| NS | PP VG TR SP S6 | Direct board, faction membership only. The selected landing lists its five jobs. |
| NS | AG GF FV PC NT SB CA FB | Retain native launchers and duplicate only a missing solo connection in the Plus travel list. |
| NS | VE | Return instance only. Preserve native story entry. Offer the Plus rescue from the post-faction board. |
| AG | VG TR | Bulwark gate and frontier survey flight. The repaired fossil pad is a second scenic stop. |
| GF | PP TR | Dock ferry and tar trail. Low tide is optional. |
| PC | TR | Fossil beach. Borrow a pet or cross alone. |
| FV | SP | Cliff path. Crypt is optional. |
| SB | MB DF RC PB S6 | Partner departures plus the public frontier shuttle. |
| MB | RC | Observatory shuttle. |
| DF | FB | Lookout shuttle. Clock never disables the route. |
| CA | AG GF FV NT | Max’s launchpads and station door. Retain other original connections. |
| NT | CP NJ | Tower connections. No mandatory cross-clear. |
| NT | KG | Optional one-interaction portal repair. Save for return trips. No trial required. |
| PP | CI | Docks to island beach. |
| RC | CI | Service capsule to underground transit. |
| VG | KG | Footpath at the gate. A restored road offers the mounted shortcut. |
| SP | KG TR | Summit road to the stables. Airstrip to the research camp. |
| S6 | BM | Public rail platform to the canyon. |
| CP | BM | Rivendark bypass lift or rebuilt bridge to the plateau. |
| NJ | FT EG | Independent round-trip dragon taxis. |

**Transfer order** · Validate membership, manifest, destination and landing before leaving. Save last safe position and a pending trip ID. Resolve arrival once, then clear pending. On failure return to the last safe pad or Nimbus. Never charge travel currency, complete a quest or grant an item for arrival. Show the reason when a map is unavailable. If disabling a map, evacuate its characters to the saved pad before hiding the link.

## Landing and level rules

**Early arrivals** · A long expedition is available early. Its full objective count still applies. On first entry to a Plus chapter or encounter select its challenge band using the character’s current level. For levels 1–14 use a comparable post-faction Avant Gardens pack, 15–29 a Gnarled Forest or Forbidden Valley pack, and 30–45 a Crux Prime pack. Record reference enemy IDs and measured time to defeat in work 00. Freeze the band for the attempt. On an explicit restart select it again. No scaling on the original Standard missions.

**Tune by play** · At matching gear, one regular enemy should fall in roughly two to three basic combos. An elite should present a decision before going down. A visible mistake should usually cost Armor first. If a route is too easy, change positioning or interference before adding health. Test a fresh, under-equipped character using only shared builds. Never require a tier-specific item for a new route.

## Persistent boundaries

| Record | Identity and minimum state |
| --- | --- |
| Content registry | Stable key, runtime mappings by type, revision, resource fingerprints, present/disabled, fallback landing. Reject duplicate runtime IDs in the same type. |
| Adventure | Character and key, settled checkpoints, unique target set, branch choice, normal completion, Veteran evidence, current instance and saved landing. |
| Claim | Character, key and reward component. Record native contribution, expected delta, pending or committed status and receipt. One logical payout survives a process restart. |
| Loadout | Character, faction, kit, rank proof, mastery, cooldown expiries, selected kit and normal gear snapshot before loans. |
| Persistent world | Character and region, discoveries, enabled assists, shortcut access, castle room, property layout version and ghost best by course variant. |

**Isolation** · Keep encounters and property previews personal. Only the character that earned a reward can claim it. Never edit original plot contents for a defense or a trial. Save only the validated final state. Disabling Plus hides its additions and restores the control path. A character already awarded ordinary XP or items keeps them. Use the pre-test copy to compare exact pre-award state.

**Delivery boundary** · One reviewed manifest per release ties the server revision to the content revision. Activate a feature only with all required mappings present. Save migrations must be repeatable against both an empty and populated test store. If an upgrade fails, retain the last known good profile and pending claims for reconciliation.
