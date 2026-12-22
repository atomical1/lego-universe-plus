# C  •  Combat values and twelve kit trials

[Back to 07  •  Implementation handbook](README.md)

**Six actives plus basic attack.** These are first-pass Plus values. The classic profile keeps its original gear. Read [02  •  Six active abilities for each of the 12 kits](../02-six-active-abilities-for-each-of-the-12-kits.md) for the kit identities.

## Reading the cards

- **Cost / cooldown** · 2/8 means 2 Imagination and an eight-second cooldown, starting on accepted use. A valid miss spends the cost. No target, missing prerequisite, blocked destination or invalid build spends nothing. Recalls and alternate finishers consume their shared object once.
- **Damage** · A hit of 1 equals the pre-mitigation damage of one uncharged first combo hit of the equipped rank. For a supporting action, include the caster in the affected party. Restore only to the normal maximum. Shield points absorb incoming damage before Armor. Unqualified hits deal 1. No implicit damage on movement or control. Accumulate fractions per source and target for 4 s, apply whole points through normal mitigation and discard leftovers on expiry. Use one maintained instance per named construct per owner. No stacking copies of the same buff.
- **Range** · Default hostile range 8 m, friendly area 5 m. Require a clear path. Test meters against actual client scale. Stop at walls, safe floor and encounter bounds. A dash cannot skip a sealed objective. Forced movement on bosses becomes a 0.5 s stagger only in a marked opening. Marks still apply. Threat drops never reset a solo boss or award a bypass.
- **Pacing** · Basic attack and normal Quick Builds remain available independently. Start a fresh trial at full resources. Finishing a basic combo against a hostile restores 1 Imagination at most once every 3 s in Plus encounters. Training dummies count only inside trials. A marked pickup replenishes 3 every 8 s when needed. No damage resource is needed to escape a failed puzzle.
- **Gear** · A character with a trained kit selects a single active kit at a safe pad outside combat. It must belong to their faction and have an eligible matching main item equipped. The kit grants three adapted techniques at its current item rank from the first fitting. Replace duplicate automatic/held versions of those techniques while active. Preserve ordinary charge and set behavior where unrelated. Base attack remains separate.
- **Changing kits** · Dismiss owned constructs and markers. Keep cooldown expiry per kit and slot across swaps and relogs. Losing a required item suspends the kit, never a saved grant. Tower loans expire on exit. No sixth-slot power or item can be taken out of a preview.

## Unlocks and trial rules

Slots 1–4 arrive with the first kit. Slot five follows two distinct opening clears. Slot six requires a level-30-or-higher solo trial with a matching Rank 3 item, owned or issued for that room. The first five slots must suffice. Grant the tested kit’s mastery once. Replaying with another kit shares the two-job milestone. Veterans can practice the extra hazard without new powers.

Give each trial a rehearsal with visible cues, then a 45 s attempt. Reset only the room on a failed objective. Provide an immediate retry, a 4 m neutral build pad, two repairable targets and repeatable practice enemies. Interpret instructions literally. A cart fails on a direct hit, a courier moves at walking speed, the scout waits on a ledge. Add 2 s of visible warning before a pass. Trigger the objective check only on the server. In the Knight trial, start passes at 4, 14 and 24 s. In mobility trials keep anchors within the listed range, place a safe return step and reset failed jumps locally.

## Sentinels

### Knight · Riposte / Hold the Line / Rally

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Shield rush | 2/8 | travel 6 m, stop at first foe, stagger 1 s |
| 2 | Whirlwind | 3/10 | two 0.75 hits in 3 m |
| 3 | Armor boost | 2/18 | shield nearby party for 3 damage, 6 s |
| 4 | Riposte | 0/7 | press to brace 0.6 s. First frontal hit is blocked and returns 1.5, otherwise lose the window. |
| 5 | Hold the Line | 3/15 | place a 3 m wall for 8 s or three hits. |
| 6 | Rally | 0/12 | consume a live wall to restore 2 Armor in 5 m. |

**Trial** · Intercept two charges with a timed brace and protect the cart through a third with cover.

### Samurai · Sidestep / Ember Trail / Phoenix Guard

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Flaming arrow | 2/6 | hit and burn for 0.25 each second for 5 s |
| 2 | Timed guard | 0/6 | block one frontal hit in 0.7 s |
| 3 | Armor boost | 2/18 | shield nearby party for 3 damage, 6 s |
| 4 | Sidestep | 1/5 | dodge 3 m sideways, evade for 0.25 s. |
| 5 | Ember Trail | 2/9 | link two burns up to 8 m apart for 4 s. A crossing foe takes 1. With one burn, link to your feet. |
| 6 | Phoenix Guard | 0/14 | consume up to three own burns within 8 m for 2 shield each, 6 s. |

**Trial** · Dodge the first pass, then burn the dummy and lay a trail across the cart route before its escort reaches it.

### Space Ranger · Beacon / Warp / Reverse Gravity

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Gravity pull | 3/12 | group light foes inside 4 m for 3 s |
| 2 | Positive energy | 2/14 | restore 2 Armor to self and one ally |
| 3 | Orbital strike | 3/10 | marked circle, 1.5 after 1 s |
| 4 | Beacon | 1/8 | mark your safe ground for 12 s. |
| 5 | Warp | 1/9 | consume beacon to return within 12 m and the same room. |
| 6 | Reverse Gravity | 1/8 | release your active pull to scatter light foes 3 m and stagger for 1 s. |

**Trial** · Mark the cart, draw two intruders off its path and warp back before the cart crosses the line.

## Assembly

### Engineer · Repack / Relay / Overclock

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Turret | 2/7 | deploy a 12 s Quick Build, fires 0.35 each second |
| 2 | Magnet | 1/8 | suspend a light foe for 2 s |
| 3 | Fortified turret | 3/12 | second 12 s emplacement, 0.25 per second and cover for two hits |
| 4 | Repack | 0/5 | consume one own paid turret older than 1 s. Return 1 Imagination once. |
| 5 | Relay | 1/10 | two turrets within 8 m slow crossings 40% for 5 s. Ends if either leaves. |
| 6 | Overclock | 2/14 | double one turret’s fire rate for 4 s, then it cools for 3 s. Never extend its life. |

**Trial** · Build both machines, slow a courier with Relay, then repack one to finish the exit bridge.

### Summoner · Fetch / Swap / Fusion

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Ranged critter | 2/8 | 0.35 per second for 12 s |
| 2 | Taunting critter | 2/10 | draw nearby light foes for 4 s, lasts 12 s |
| 3 | Scratch | 3/12 | sweep 0.5 every 2 s in 3 m for 12 s |
| 4 | Fetch | 0/6 | have a living summon collect one owned drop within 10 m. |
| 5 | Swap | 1/8 | exchange positions with a safe summon within 8 m. |
| 6 | Fusion | 2/18 | consume two summons for a new 8 s guardian with a 3 m sweep of 1 each second and a 2 s taunt. |

**Trial** · Use a summon to recover a dropped cog, then swap to the opposite repair pad.

### Inventor · Coil / Buzz In / Short Circuit

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Electric orb | 2/5 | hit and arc for 0.5 to one neighbor |
| 2 | Bees | 2/9 | swarm deals 0.25 each second for 6 s |
| 3 | Mechanical critter | 2/12 | distract for 2 s, then fire 0.25 each second for 8 s |
| 4 | Coil | 1/10 | place for 9 s. Nearby orb impacts charge it once per cast, maximum two. |
| 5 | Buzz In | 0/5 | retarget live bees within 8 m to distract one foe for 2 s. |
| 6 | Short Circuit | 0/8 | spend coil charges to interrupt within 3 m and deal 0.75 each charge. |

**Trial** · Charge the coil, then redirect the bees away from the second machine before the repair bot arrives.

## Paradox

### Sorcerer · Siphon / Seal / Rupture

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Energy burst | 2/8 | pulse for 1 within 3 m |
| 2 | Maelstrom breath | 2/6 | cone hits twice for 0.6 |
| 3 | Sonic push | 1/7 | push 3 m and mark for 4 s |
| 4 | Siphon | 0/12 | channel on a hostile for 2 s, gain 1 Imagination each second. Moving cancels. |
| 5 | Seal | 1/8 | bind a push-marked foe for 4 s. |
| 6 | Rupture | 1/7 | consume a seal for 1.5 in a 3 m radius. |

**Trial** · Push a courier onto the marked pad and seal it there for 2 s.

### Space Marauder · Phase Step / Recall / Collapse

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Energy sphere | 2/5 | impact for 1 in 2 m |
| 2 | Aerial barrage | 3/10 | leap in place and pulse twice for 0.7 |
| 3 | Twin rockets | 2/8 | two hits of 0.65 |
| 4 | Phase Step | 1/8 | dash 4 m and leave a 6 s decoy with a 2 s taunt. |
| 5 | Recall | 0/6 | consume decoy to return within 10 m. |
| 6 | Collapse | 1/6 | instead spend decoy to pull light foes in 4 m to its center. |

**Trial** · Draw the patrol toward a decoy, then recall to the first pad after touching the second.

### Shinobi · Afterimage / Crosscut / Vanish

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Rush | 1/5 | dash up to 5 m through a foe for 1 |
| 2 | Dark lightning | 2/9 | strike twice for 0.7 |
| 3 | Shuriken | 2/7 | fan toward up to three targets for 0.7 each |
| 4 | Afterimage | 1/10 | leave a shadow for 8 s that records your next Rush direction. |
| 5 | Crosscut | 1/6 | consume the shadow to repeat that dash from its origin for 1.25. Player stays put. |
| 6 | Vanish | 0/12 | instead consume the shadow to drop attention for 2 s. Attacking ends it. |

**Trial** · Cross a light gate with Rush. Trigger a second crossing from the shadow while standing on the exit pad.

## Venture League

### Buccaneer · Boarding Line / Loot Toss / All Hands

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Monkey distraction | 2/12 | summon for 8 s, distract for 3 s |
| 2 | Leap | 1/6 | land within 5 m for 1 in 2 m |
| 3 | Knockdown sprint | 2/8 | run 5 m, stagger for 1 s |
| 4 | Boarding Line | 1/6 | swing to a marked anchor within 10 m. |
| 5 | Loot Toss | 1/10 | place fake coins that lure light foes for 3 s. |
| 6 | All Hands | 1/12 | spend your active monkey and normal build cost to finish one flagged ordinary build within 5 m. |

**Trial** · Lure a guard off the hatch and reach the stranded scout using the overhead anchor.

### Daredevil · Kickflip / Skid / Flame Out

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | Freeze | 2/8 | slow in 3 m by 50% for 4 s |
| 2 | Burning sprint | 2/9 | dash 5 m and leave a hot strip for 4 s, 0.25 per second |
| 3 | Leap | 1/6 | land within 5 m for 1 in 2 m |
| 4 | Kickflip | 1/5 | bounce 3 m off a reachable enemy, evade for 0.25 s. |
| 5 | Skid | 1/8 | create a 4 m ice strip for 6 s, slow crossings by 40%. |
| 6 | Flame Out | 0/10 | consume your ice strip with an overlapping hot strip to break ranged targeting for 3 s. |

**Trial** · Skid to slow a pursuer and bounce off the training dummy onto the rescue platform.

### Adventurer · Grapple / Trip Line / Base Camp

| Slot | Action | I / seconds | Effect |
| --- | --- | --- | --- |
| 1 | First aid | 2/14 | restore 2 Life after a 1 s channel |
| 2 | Speed boost | 1/10 | add 35% movement for 4 s |
| 3 | Manual treasure pull | 0/8 | collect owned loose pickups within 6 m |
| 4 | Grapple | 1/6 | travel to a marked ledge within 8 m. |
| 5 | Trip Line | 1/9 | anchor a 3 m line for 8 s. First charge interrupts it and staggers the runner for 2 s. |
| 6 | Base Camp | 2/20 | set a safe marker for 10 s. Reactivate free within 12 m to consume it and return. |

**Trial** · Trip the charging dummy and grapple to the scout before the lift passes.

**Edge cases** · Repack never refunds a free, expired or already reclaimed machine. Pay the normal item cost plus All Hands only if both are affordable. The monkey cannot finish story decisions, timed shared builds or another player’s work. Fetch and treasure pull leave quest targets and unowned items untouched. Prevent returning to a checkpoint with an active summon, decoy or free cast. Markers on a moving platform expire if its landing becomes invalid. Revalidate the landing before spending Imagination.
