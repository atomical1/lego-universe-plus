# I  •  Review decisions and acceptance tests

[Back to 07  •  Implementation handbook](README.md)

**Review status** · Design review and offline checks only. Every in-game test below starts unrun. A coding agent should record revision, profile, elapsed time, observed result and evidence for each pass or failure. No editor preview or successful compile counts as a gameplay pass.

## Conflicts resolved in this edition

| Problem found | Binding decision |
| --- | --- |
| One draft counted starting a chapter, another required finishing it. | Only a completed opening job counts. A whole chapter and a finale are distinct. |
| Early drafts let unplayed chapters pay on a direct boss clear. | The keepsake is the only standard finale payout. Skipped stories remain open. |
| A timed block depended on a Knight action that was absent. | Riposte itself opens the brace window. All twelve trials use only the first five slots. |
| The concert stage could appear to pay after only the rescue. | NS01, NS02 and PC01 are all required for the model. None are prerequisites for one another. |
| Level brackets and kit ranks were treated interchangeably. | U-Score, book eligibility, item level and learned skills have independent checks. A trial can lend a Rank 3 item once the character is eligible. |
| A Veteran replay could be interpreted as a whole new chapter. | Only the two named Veteran sets pay a long chapter, once each. Standard can reach the cap alone. |
| A first-visit Veteran toggle conflicted with a level-45 event. | The setting is available when the activity is available. The optional invasion alone is a level-45 return. |
| A closed portal, missing mission and a concept map were easy to conflate. | The archive documents provenance. G requires a tested map, both landings and local resources before launch. |

## Independent playthroughs

**Both fixtures** · Start at 2,170 with faction chosen. Exclude other native rewards when checking the arithmetic. Settle every required opening before its chapter, including unlisted openings beyond the first two. The common tutorial and service hubs are expected.

- **Knight** · VG01-open and AG03, all five VG chapters, then all KG and BM chapters. Optional visits to Nexus Tower for training. No concert, pirate or Ninjago requirement.
- **Engineer** · PP02-open and RC01, then PP02, S602, PP03, S605 and PP05. Finish all CI chapters and CP-R, CP-A, CP-Q, NJ-S and NJ-T. No Vanguard, Kingdoms or Brick Mesa requirement.

**Control run** · Repeat the first two jobs on a fresh, unmodified profile through the closest existing mission equivalents. Record travel time, number of simultaneous choices, first death cause, the resource decision you made and the fastest path. If one route always wins both on speed and reward, tune it before adding more tasks.

## Offline review · design baseline 1.0

These checks use the saved tables and an independent arithmetic model. There is no client, server or persistent game database in this check.

| Check | Design result |
| --- | --- |
| Scope | All 16 original entries, 40 new-world chapters, eight finales, two dungeons and seven alternative long chapters have distinct records. |
| Travel | All 26 destinations, including the dungeons, connect to Nimbus over 43 two-way links. Removing any one larger world leaves all other destinations reachable. |
| Progress | Tested every ordered pair of 71 opening keys, 4,970 pairs. Retrying a key did not advance the two-job count. Simulations included early arrival and the level cap. |
| Complete paths | Both sample routes below reach 6,420, then 40,870 and 124,370. No required objective key appears in both. All 15 combinations of one short region and two longer regions also reached the cap. |
| Combat | Four factions, twelve kits, six slots each and twelve trial descriptions. Timing, actual input support, damage and difficulty remain playtest questions. |

**Fixture boundary** · No optional clears, Veteran extras, native overlap, spending or random drops. Each sample route totals 320 Plus tokens and 15,000 Plus coins after five short chapters, then 1,270 tokens and 65,000 coins at the cap. Each issues one Rank 2 voucher and one Rank 3 fitting. Replaying the same keys changed none of the modeled totals.

## In-game test register

| Case | Set up and act | Expected result |
| --- | --- | --- |
| I01 | Start at 2,170. Complete NS01, reconnect, replay it, then finish S602-open. | 4,295 after NS01 and its replay. 6,420 after the turnout. One voucher, two keys and slot five. No chapter grant. |
| I02 | Start at 1,000. Finish AG03 and PP02-open. Repeat in reverse on a fresh character. | 6,420 either way. Catch-up 1,170. Cart bonus failure still counts as wall success. |
| I03 | Finish PP02-open, PP02-clear, then RC01 from 2,170 with no native overlap. Run the finale first on a second character. | 13,310 in both orders. Finale awards the crane once and never consumes an opening. |
| I04 | Disconnect before commit, after commit and before UI acknowledgment. Repeat double delivery on two sessions. | Exactly one logical credit and one item or pending claim per character. No extra token on re-entry. |
| I05 | Use a full bag, switch kits and claim again at 45. Simulate a crash during voucher redemption. | A pending item or a delivered item, never both. No negative score, duplicate book, voucher loss or second trial grant. |
| I06 | Complete PC01 first, then NS02 and NS01. Try all six orders. Repeat for MB01, RC01 and DF01. | Stage and co-pilot grant once at three. A Portabello job teaches skill five when second but never substitutes in that trio. |
| I07 | Walk every route in G both ways with a newly joined character. Remove one destination from a test manifest. | Every listed map has a return. Unavailable map is hidden, stale travel request safely returns and no mission settles. |
| I08 | Take each kit through its trial with slot six locked. Exit on failure while wearing loaner items. | All 12 can pass using slots one to five. Only a qualifying success grants that kit’s sixth. All borrowed items vanish. |
| I09 | Attempt Riposte early and in the 0.6 s window. Repack a turret twice. Spend a decoy on Recall and try Collapse. | Only the timed hit is blocked. A paid turret refunds at most one. A consumed decoy cannot be spent twice. |
| I10 | Complete every new finale with zero assists. Repeat with two. Start in each mode and swap mode mid-fight. | All eight are winnable. No free row completions or duplicate keepsakes. Mixed difficulty never earns a Veteran bonus. |
| I11 | Run the two leveling fixtures below. Compare total time and resources at the same level and gear. | Each reaches cap without the other itinerary. Check rank affordability at each stop. Investigate a rate more than 15% from the median. |
| I12 | Restore a save inside a disabled area, reconnect during each moving platform and turn Plus off at a hub. | Safe pad or Nimbus. No altered Classic quest chain, lost original gear or unrecoverable pending award. |
| I13 | Run every property toy on a duplicate plot and leave a trial, race or defense halfway through. | Existing builds, inventory and best times remain intact. Preview changes never replace the real layout. |
| I14 | Play the organ and concert muted, then with color cues ignored. Complete a rescue without an owned pet. | Shape and movement cues suffice. A loaner or shared build always exists. No disabled input, wait for a second player or calendar gate. |
| I15 | Win a finale, enter at its second landing, then play all five chapters in reverse. | No chapter is consumed by the finale. Five unique clears, one collectible, no broken story or second world flag. |
| I16 | Run Cinder Isle without attacks. Leave the Fire Temple at a bank, run Earth first, then resume Fire. | Full Cinder credit, independent dungeon grants and preserved Fire checkpoint. No shared progression lock. |

## Release evidence

Do three independently timed runs per route with comparable gear. Keep the median and individual outliers. Record which attack or build changed the outcome, the last missing cue and seconds lost after a failure. Flag mandatory repetition, unskippable waits, a universal six-button rotation or any need to look up the intended solution. Keep the core interaction and remove the busywork first.

**Release blockers** · A duplicate or lost award, corrupted plot, stranded character, broken original route, inaccessible sixth action, unavailable required map or a solo progression lock. Optional unproven features stay marked unavailable. A prototype is ready for feedback, never a completed overhaul.
