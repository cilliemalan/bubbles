# Bubbles

A bubble popping game for children: young children pop bubbles freely, older children play against a timer for a score.

## Language

### Bubbles

**Bubble**:
A round object that drifts down the screen and can be popped.
_Avoid_: Ball, balloon, sprite

**Big bubble**:
A bubble about 15% of the largest screen dimension across; the easiest target.
_Avoid_: Large bubble, normal bubble

**Small bubble**:
A bubble about 9% of the largest screen dimension across; a harder target worth more than a big bubble.
_Avoid_: Mini bubble

**Rainbow bubble**:
A rare iridescent bubble of either size, worth the most regardless of its size.
_Avoid_: Special bubble, bonus bubble

**Pop**:
The player tapping or clicking a bubble, which destroys it.
_Avoid_: Burst, hit, kill

**Escape**:
A bubble leaving through the bottom of the screen without being popped. It carries no penalty.
_Avoid_: Miss, leak

### Modes

**Free play**:
The mode with no timer, no score and no game over, meant for young children.
_Avoid_: Zen mode, kids mode, endless mode

**Timed mode**:
The mode with a timer and a score, which ends when the timer reaches zero.
_Avoid_: Challenge mode, score mode, arcade mode

### Timer

**Timer**:
The time remaining in a timed-mode game.
_Avoid_: Clock, countdown

**Time bonus**:
The time added to the timer by one pop.
_Avoid_: Extra time, refill

**Drain rate**:
How fast the timer runs down relative to real time. It rises as a game goes on, up to a ceiling.
_Avoid_: Decay, timer speed

### Scoring and pace

**Pace**:
How fast the player is popping, measured over the last few seconds. It sets how often bubbles appear and how fast they fall.
_Avoid_: Difficulty, level, skill

**Base points**:
The points a bubble is worth before the speed multiplier: 1 for a big bubble, 5 for a small bubble, 20 for a rainbow bubble.
_Avoid_: Value, raw score

**Speed multiplier**:
The factor applied to a bubble's base points, fixed when the bubble appears from how fast it falls.
_Avoid_: Combo, bonus multiplier

**Score**:
The total points from all pops in one timed-mode game.
_Avoid_: Points total

**Best score**:
The highest score reached on this device.
_Avoid_: High score, record
