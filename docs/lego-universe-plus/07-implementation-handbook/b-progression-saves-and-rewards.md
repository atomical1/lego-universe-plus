# B  •  Progression, saves and rewards

[Back to 07  •  Implementation handbook](README.md)

**One character, one journal.** Changing kits, flights or difficulty never erases an objective. The server awards progress when the stated condition succeeds. Starting a conversation, entering an area and touching a checkpoint pay nothing.

## The three units of progress

| Unit | Completion | U-Score on first completion |
| --- | --- | --- |
| Opening job | A named job in F, a chapter opening in D or either dungeon opening in E | First two different jobs since joining a faction pay 2,125 each, plus the catch-up below. Later openings still earn local progress. |
| Chapter | Finish both parts in a D row, or a full replacement chapter in F or E | 6,890 for a short chapter. 8,350 for a long chapter. Fixed by chapter, independent of completion order. |
| Finale | Complete the local win condition in E | The listed keepsake. No separate U-Score. Optional even for a character who goes straight there. |

An opening and its parent chapter are separate accomplishments. A character can earn both once. Finishing an opening never requires finishing the chapter. A route change keeps its partial progress. Only an explicit set of distinct events can complete a replacement chapter. A single bonus objective or Veteran replay cannot replace a chapter. A completed standard job may be revisited for its distinct Veteran mark with no second job payment. Count the same native delta against the earliest eligible budget only. Combined milestones settle in opening, chapter, then bonus order.

## Awards in order

1. Before faction selection, keep ordinary progression. The early Avant Gardens quests use their own Classic credit. For the extended opening jobs use distinct return objectives after joining. Never pay again for loading old mission history.
2. Count the first two distinct eligible jobs on this character, regardless of kit. Defer opening grants on non-enrolled profiles. The completed opening keys for a new faction member start empty. Grant 2,125 U-Score each. After applying the second award, add only the remaining gap to 6,420, if positive. No catch-up on subsequent jobs. At two, teach slot five across this character’s faction and grant one Rank 2 fitting voucher.
3. On each unique short chapter, grant 6,890 U-Score, 60 faction tokens and 3,000 coins. On each unique long chapter, grant 8,350 U-Score, 90 tokens and 5,000 coins. These are proposed starting amounts. Each later opening, including those attached to chapters, gives 5 tokens once. Number the first two by durable completion order.
4. At the level-30 threshold, issue one Rank 3 fitting voucher and offer eligible kit trials. An imported character already at or above that level qualifies on enrollment. Trial success grants slot six only to the tested kit. Require slot five for the trial. No mandatory story region, party, Veteran clear or full armor set.
5. At level 45 clamp added U-Score to the remaining gap. Keep the listed Plus rewards, with no extra overflow conversion on Plus awards. Ordinary missions retain their own cap behavior. A first Veteran clear of a named challenge in the original-world pages, E or the two extra AG orders in F pays 10 tokens and its listed cosmetic once. One Veteran mark per eligible challenge, independent of the normal claim. If no cosmetic is specified, award a stamped Passport entry. Normal progress can settle in the same event.

**Voucher rule** · At the faction vendor choose one eligible non-Valiant item for a kit you own in that faction. Include its book entitlement if missing. Grant the entitlement and item together. The reached rank is a one-time entitlement on the character, independent of how many orders or kits are active. Require the actual equip level, exclude owned pieces and keep the voucher if there is no eligible choice or inventory space. Never auto-spend currency. The practice room lends the necessary rank locally if the equipment check cannot yet be met. A voucher is a separate award from a trial.

**Economy boundary** · Use Plus-only objectives for these grants. When an original event also supplies evidence, keep its native rewards once and count native U-Score from the same objective toward the stated Plus budget. Top up the difference only. Never deduct surplus native rewards. Log native and supplemental deltas separately. No repeat from checkpoint reload, season switch, new instance or alternate solution.

## Worked routes

| Starting point | Result before optional extras |
| --- | --- |
| Level 10 fixture, 2,170 | Two jobs reach 6,420. Five short chapters reach 40,870. Ten long chapters reach 124,370. |
| Early arrival at 1,000 | Two jobs give 4,250 plus 1,170 catch-up. Final score 6,420. |
| Returning at 40,870 | Two new jobs teach skill five. A first trial can follow immediately. U-Score never resets to a lower threshold. |
| Different order | At 2,170, finish one opening and its short chapter, then an unrelated opening. Total 13,310. No catch-up. |

These fixtures assume zero overlapping native score. Use the [community level table](https://legouniverse.fandom.com/wiki/Player_Leveling) as a provisional reference. Verify the selected build’s thresholds first. For a mismatch, bind to the actual 15, 30 and 45 thresholds, record the adjusted budget and regenerate the fixtures together before enabling payouts. Split an uneven band across its final award.

## Save and retry contract

- **Durable** · Character, stable objective key, stage, checkpoint, completed branches, item entitlement, current award state, two opening keys, kit trials, chosen exits, unlocked local assists, personal bests and layout version. Record schema and ruleset versions separately. A version bump never creates fresh reward eligibility.
- **Transient** · Cooldowns use an absolute expiry. Summons, projectiles, moving platforms, borrowed kit items and timers belong to the running encounter. Drop transient objects on exit. Restore a safe checkpoint on reconnect, with encounter resources reset to the phase baseline. Retain spent permanent items. No mid-air respawn.
- **Settlement** · Validate character, objective, prerequisites, encounter and evidence on the server. Serialize claims per character. Commit completion, reward record and durable balances as one operation. If storage cannot do that, persist a uniquely keyed pending delivery and reconcile it against the authoritative save before retry. Never grant to memory and hope the next autosave succeeds.
- **Identity** · One entry per character, objective and component such as opening, chapter, cosmetic or trial. Difficulty belongs only in the Veteran bonus identity. Check currency, inventory, mail and ledger together after a simulated crash. Keep full-bag items pending for a safe claim. No mutating another player’s property or shared world.
- **Abandon and reset** · Leaving pauses the last settled objective. Restart clears temporary puzzles and local hazards only. Changing difficulty restarts the encounter from its entrance. For a Veteran stamp finish every phase on Veteran in one continuous difficulty selection. A reconnect to the same difficulty can resume.
