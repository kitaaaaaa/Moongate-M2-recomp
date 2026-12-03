# Robot sub-states and remaining moves (actions 2-41, sub-state obj+0x1B2)

Verified by an independent check: about 160 claims re-checked against the code (pseudoc/i960dis/store scans) and by
re-reading the cited run logs plus new runs movesvj1, movesvjip, movesvjip2, movesvj15, movesvdha, movesvdja, movesvbt,
movesvwbase, movesvb1 (scripts in work/scratch/movesv/). Changed: a non-zero writer of +0x1DB exists (0xE2A04);
sub-state 4 stores the clamped difference, not a step; action 28 is entered from the wall branch and "landing" is not
established; action 39 reads +0x59C only (+0x5A4 is action 40's); rising pre-handlers set +0x170 = 2 on the frame
+0x138 = 0xFF, not while held; 24 → 11 also needs +0x17E = 0; 18's "not airborne" is "action not 23/24/28";
27/28 durations differ between runs; decrement address of +0x138 is 0x27034; names act19/20/21/36/37/28 rejected
(posture words not established). Smaller omissions added inline.

Every fact gives its source: a code address or a measured run (tools/run2.sh name, frame). Runs are the player robot
(obj 0x503AD0, Temjin, machine id 0 in all runs: 0x503A98 = 0 in work/runs/movesji_work.bin) against the stage-1
CPU. Change logs: work/scratch/moves/t.sh (writes to obj+0x170..0x177, +0x180, +0x188, +0x1B2, last value per frame).
Anything not established is **unknown**.

## Corrections to docs/notes.md

| notes.md said | what the code / runs show |
|---|---|
| action 18 "after a diagonal walk start (run tour188 f3949)" | the write at tour188 f3949 is at **0x342D4**, inside the damage code of 0x33440 (hit reaction, below). Not caused by the stick input. |
| 19→20→21 "on both turbos with no lever" (run act2 f3112) | the write at act2 f3112 is at **0x34228**, the accumulated-damage knock-down (below). Both turbos with no lever changed no action (run movesbt, f2450-2455). |
| +0x170 "walk variant 2..5, meaning unknown" | writers seen: 2 on right timer +0x138 = 0xFF with 0x1DE bit0 and +0x170 = 1 (0x388A0), 3 likewise for the left (0x38A5C); 2/3/6 when action 14 is entered (inward levers + right/left/both shots, 0x38344, 0x383A0, 0x383FC); 2 by the rising pre-handlers (0x37754); 1 with action 0 (0x38660). What the values mean beyond these writers is **unknown**. |

## Measurement caveat

Runs are **not always reproducible**: movesidle (f5869 action 19 at 0x34330) and movesidle2/3 (same input, f5910 action
18) differ, and 5 of ~40 repeated runs diverged before their first scripted input (moveswk0, moveswbt, moveswbr,
moveswbbb, movescib) (this count was not re-checked). movesidle ran while another heavy process was running. A
re-run of the same idle input (movesvwbase, 6500 frames) gave action 18 at f5910 (0x342D4) like movesidle2/3 and no
action 19 at f6154 (the moveswb* runs' inputs are not recorded). Only results seen identically in two
runs are reported below, except where marked "one run". The cause (a board-0 wait at the boot link check, f363) is in
docs/notes.md under "Measurement build hooks".

## Controls bytes used by the move logic (decoded from 0x25C50, base r15 = obj+0xEC)

| field | meaning | source |
|---|---|---|
| +0x134 u8 | frames the stick code +0x108 has been unchanged (0 on change, saturates 0xFF); 0 while both sticks are centred (0x26E90) | 0x26EB4-0x26EEC |
| +0x135 u8 | frames both sticks centred (+0x108 = 0xFFFF) | 0x26E90-0x26EAC |
| +0x138 u8 | right-shot hold timer: 0xFF two frames after the press (if the left shot was not also pressed), −1 per frame while held (min 1), 0 on release | 0x271DC, 0x27034, 0x27108; runs movesb1 f2500-2506, movesvb1 (right press f2500 → 0xFF at f2502, 0 at f2507) |
| +0x139 u8 | left-shot hold timer, same rules | 0x27208, 0x27074, 0x27150; runs movesb1 f2450-2456, movesvb1 (left press f2450 → 0xFF at f2452) |
| +0x13A u8 | both-shots timer: 0xFF when both shot press timers are > 0xFB (pressed within 4 frames of each other), −1 per frame, 0 when the left shot is released | 0x2717C-0x27184, 0x27088, 0x271B4 |
| +0x13B u8 | both levers **inward** (L stick right + R stick left, +0x108 = 0x602) timer: 0xFF on the first frame, −1 per frame while held (min 1), 0 otherwise | 0x25D9C-0x25DD0, 0x25F3C |
| +0x13C u8 | both levers **outward** (L left + R right, +0x108 = 0x206) timer, same rules | 0x25E68-0x25E9C, 0x25F38 |
| +0x13E / +0x13F u8 | left / right shot new-press timers (0xFF on the press, −1 per frame) | 0x2712C, 0x270E4 |
| +0x140 / +0x141 u8 | left / right shot press counts (+1 per press) | 0x27138, 0x270F0 |
| +0x142 / +0x143 u8 | left / right turbo hold timers (0xFF on press, −1 per frame while held, 0 on release) | 0x2722C-0x27260, 0x27280-0x272B4 |

Timer windows used below: "> 0xF9" = first 6 frames of the hold, "0xF7..0xF9" = frames 7-9, "== 0xFF" = first frame.

## Weapon readiness (0x4B050 = Temjin's per-machine routine param+0x444, called from 0x33440)

Three heat counters with the same scheme as the dash heat (0x4B050-0x4B39C):

| heat | +per shot (flag) | max | ready bit0 | close bit1 (dist ≤, angle ≤, param ptr ≠ 0) | gauge % |
|---|---|---|---|---|---|
| +0x1EC | +0x5D0 (obj+0x1AB = 1) | +0x5DC | +0x1DE (right weapon) | +0x5B0, +0x5BC, +0x3E4 | +0x1E4 |
| +0x1EA | +0x5D4 (obj+0x1AC = 1) | +0x5E0 | +0x1DD (left weapon) | +0x5B4, +0x5BE, +0x3E8 | +0x1E2 |
| +0x1EE | +0x5D8 (obj+0x1AD = 1) | +0x5E4 | +0x1DF (both / centre) | +0x5B8, +0x5C0, +0x3EC | +0x1E6 |

bit0 = heat ≤ max − per-shot. bit1 also needs |obj+0x80| (height difference) < 9.0 (0x4B21C-0x4B23C). Distance =
obj+0x7C. Measured (run movesdist, idle player, CPU dashing in): 0x1DF bit1 set f2496-2560, 0x1DE bit1 f2530-2550,
0x1DD bit1 never (Temjin +0x5B4 = 15); distance 120 at f2400, 32.9 at f2540.
Whether the other machines' param+0x444 routines are the same is **not checked**.

## Action selection in robot_input 0x37E10 (after the controls routine)

1. Per-action pre-handler: table **0x37D60** (43 words, indexed by action; called at 0x37FB8 for actions 0..42):
   0 0x37090, 15 0x372C0, 16 0x37420, 17 0x375B0, 19 0x37870, 23 0x37720, 24 0x377E0, 26 0x378F0, 28 0x37980,
   29 0x37A10, 31 0x37AA0, 33 0x37B20, 35 0x37BC0, 37 0x37C90; others 0.
2. Then the input checks below, in this order (first match wins; addresses are the writes).

| condition (action at entry) | result | source |
|---|---|---|
| action 1, dash latch +0x137 ≠ 0xFF, machine ≠ 3 | action 31 | 0x37FE0 |
| action 1, inward timer 0xF7..0xF9, any close bit1 | action 11 | 0x380DC |
| action 11, right-shot timer 0xFF, 0x1DE bit1, param+0x400 ≠ 0 | +0x180 = 7 | 0x38130 |
| action 11, left-shot timer 0xFF, 0x1DD bit1, param+0x404 ≠ 0 | +0x180 = 8 | 0x38160 |
| outward timer 0xFF, action 19 or 20 | +0x180 = 9 | 0x38188 |
| outward timer 0xFF, action 0, 15-17 or 2..10 (action 1: also, 0x3809C) | action 22 (jump) | 0x381E4 |
| inward 0xF7..0xF9, action 0/15/16/17/2..13, any close bit1 | action 11 | 0x38290 |
| inward > 0xF9, same actions, right timer > 0xFB, 0x1DE bit0, param+0x424 | action 14, +0x170 = 2 | 0x3833C |
| … left timer > 0xFB, 0x1DD bit0, param+0x428 | action 14, +0x170 = 3 | 0x38398 |
| … both timer > 0xFB, 0x1DF bit0, param+0x42C | action 14, +0x170 = 6 (if +0x42C = 0 and +0x170 = 1: action 1) | 0x383F4, 0x3841C |
| machine 0 or 1, +0x108 = 0 (both sticks up), +0x134 ≤ 6, all three bit0, action 23/35/37 with +0x17A > 24, both timer > 0xF9, param+0x430 | +0x180 = 15 | 0x384C8 |
| machine 4, +0x1B0 = 0, all bit0, action 0/15/16/17/2..13 (1 only if +0x17A > 6), +0x108 = 4, +0x134 ≤ 6, both timer > 0xF9, param+0x430 | action 30 | 0x38590 |
| inward timer 0xFF, action 23/35/37 | action 29, obj+0x150 = −param+0x618 | 0x385D8 |
| inward 1..0xF9 and action 0, or +0x10E ≠ 0 with +0x170 ∈ {0,1} in 15/16/17 | action 0 | 0x38658 |
| dash latch ≠ 0xFF, action 2..10 | action 31 | 0x386B0 |
| right timer 0xFF: action 20 + param+0x418 → +0x180 = 10; 0x1DE bit1: action 2/3 → +0x180 3/2, +0x170 = 1 → action 2, +0x170 2/3 → +0x180 13; else 0x1DE bit0: action 2/3 → +0x180 14, +0x170 3 → +0x180 6, +0x170 1 → +0x170 = 2 (15→16, 17→0) | | 0x38764-0x388F4 |
| left timer 0xFF: mirror with 0x1DD, params +0x41C (→ 11), +0x3F0/+0x3FC, +0x3E8 → action 3, +0x410/+0x408, +0x170 = 3 | | 0x388FC-0x38AB0 |
| both timer 0xFF: action 20 + param+0x420 → +0x180 = 12; action ≠ 4, 0x1DF bit1, +0x170 1, param+0x3EC → action 4; 0x1DF bit0, +0x170 1 → action 1 | | 0x38AB8-0x38B5C |

+0x180 is a weapon request code consumed by the per-machine weapon routines (param+0x3E0..+0x430 pointers, table in
params +0x3E0..+0x430); the meaning of each code beyond the inputs above is **unknown**.

## Actions: triggers, durations, parameters

Durations are from the frame the action was written to the frame the next action was written (Temjin).

| action | handler | trigger (source) | measured | params read |
|---|---|---|---|---|
| 2 | 0x2F080 | right shot, 0x1DE bit1 (close), +0x170 = 1, param+0x3E4 (0x38998) | 64 frames, ends at 0x4D344 (movescra/b f2535-2599) | per-machine +0x3E4 |
| 3 | 0x2F1C0 | left shot, 0x1DD bit1, param+0x3E8 (0x38998) | not reached (Temjin +0x5B4 = 15) | +0x3E8 |
| 4 | 0x2F320 | both shots, 0x1DF bit1, param+0x3EC (0x38B14) | 60 frames (movescba/b f2533-2593) | +0x3EC |
| 11 | 0x2FC40 | levers inward held 7-9 frames at close range (0x38290); also 0x380DC, 0x37838 (landing), 0x37A60, 0x32CE8 (from 20), 0x32E3C (from 21) | 24 frames (movescia f2539-2563, one run) | |
| 14 | 0x30090 | levers inward + a shot within the first 6 frames (0x3833C/0x38398/0x383F4), no range condition | right 60 frames (movesinr f2452-2512), left 60 (movesinl), both 78 (movesinb f2450-2528) | +0x424/+0x428/+0x42C |
| 18 | 0x32540 | hit, damage < param+0x648 with hit kind obj+0x4C = 16 (0x34170), or damage in [+0x648, +0x64C) (0x342D4, +0x17E = 0) or [+0x64C, +0x650) (0x342F0, +0x17E = 1) when the action is not 23/24/28 (0x34280-0x34294) | 11 frames (movesidle2 f5910-5921; movesvwbase same) → 0 | anim +0x278..+0x284 by +0x176 & 3 (+0x176 = 0x182C8(obj+0x50 − yaw − twist), 0x34320; what +0x50 is: **unknown** here); +0x664 |
| 19 | 0x326E0 | accumulated damage obj+0x4E ≥ param+0x654 (0x34228, vy 0.8) or damage ≥ param+0x650 (0x34330, +0x174 = damage > 500, vy 0.9 if +0x174 else 0.8) | 71 frames (moveswbase f6154-6225; movesair2_6147 f6153-6224) → 20; at the end of the animation the write to 20 (0x32938) also needs +0x17C ≠ 0 (0x328F8) | anim +0x288..+0x294 by +0x174 and +0x176 & 3; speed +0x674 |
| 20 | 0x32950 | end of 19's animation (0x32938) | 64 frames with no input (moveswbase f6225-6289) | +0x644 (=64), +0x658, +0x660, +0x664, +0x668 |
| 21 | 0x32D50 | from 20 when no wake-up input applies (0x32D0C) | 30 frames (moveswbase f6289-6319) → 0 | +0x664, +0x668 |
| 26 | 0x32F60 | hit while in 23/24/28 with damage ≥ param+0x648; vy = 0.5 (0x342A0) | not reached (a hit during 23 at movesair2_6147 f6153 went to 19 via 0x34228) | anims +0x340..+0x34C, +0x664 (handler); +0x620, +0x630 (pre-handler 0x378F0) |
| 27 | 0x31010 | at the apex of 23/35/37 when +0x180 = 15 (0x37794, 0x37C40, 0x37D10) | jump, then both sticks up + both shots at rise frame 27: 27 for 97 frames (movesj15a/b f2515-2612); 64 frames in movesvj15 (outward f2450-2453, up+shot both levers f2480-2482: 27 f2515, 28 f2579) — duration is run-dependent | calls param+0x430 (Temjin 0x4CC80); → 0 when +0x17E bit 15 set (0x3102C); → 28 from the integration (next row) |
| 28 | 0x31090 | machine 0 in action 27 in the wall branch of the integration (floor rise > 4.0, slide cmds 29/30; 0x36B4C, 0x36BDC) | 34 frames (movesj15a/b f2612-2646), 33 frames (movesvj15 f2579-2612) → 0; in movesvj15 obj+0xC was still rising (8.44 → 8.57) at f2579 | anims +0x318..+0x324; +0x664 |
| 29 | 0x311C0 | levers inward (first frame) during 23/35/37 (0x385D8) | vy = −3.8 per frame, speed +0x1C4 = 0 (0x31280), 5 frames from y (obj+0x18) 32.07 to the floor (movesjip, movesvjip2 f2465-2470) → 25 | +0x618 (=3.8), +0x628, +0x638 |
| 30 | 0x31050 | Dorkas only (table above) | not reached (Temjin) | calls param+0x430 |
| 33 | 0x31970 | dash (31) phase 3 ends with the stick heading still in the dash direction +0x188 (0x31684) | lever held after a forward dash: 31 for 75 frames, 33 for 25, then 16 (movesdha/b f2450-2525-2550); same backward (movesdba/b) | anim +0x178/+0x17C by direction; speed +0x540 fwd / +0x544 back / +0x53C side |
| 35 | 0x31C20 | levers outward during a dash (+0x174 = 16 at 0x31590), taken at the end of the current dash phase (0x316A4) | outward at f2470 → 35 at f2481, rising 69 frames, apex y (obj+0x18) 67.35 at f2547-2548 (vy +1.8 − 0.03/frame), then 24 (59), 25 (19) (movesdja/b, movesdjp; movesvdja same frames) | +0x614, +0x65C, +0x660, speed +0x54C/+0x550/+0x548, sound param+0x490/+0x494 (handler); +0x62C (pre-handler 0x37BC0) |
| 36 | 0x31E40 | in 20 after +0x17A ≥ param+0x644: turbo timer +0x142 or +0x143 ≠ 0 and move class +0x136 ≠ 0xFF (0x32BC8-0x32BF4) | turbo + up during 20: 36 for 16 frames, then 31 (phase +0x17E = 1, 0x31F88) 90 frames, then 0 (moveswbt2/3) | anim +0x368/+0x36C; speed +0x570/+0x574/+0x56C |
| 37 | 0x32010 | outward first frame during 19/20 (+0x180 = 9, 0x38188), taken at the end of 20 (0x32AB8) | 37 63 frames rising, 24 59, 25 19 (moveswbo f6287-6428) | +0x614, +0x65C, +0x660, speed +0x54C/+0x550/+0x548, sound +0x490/+0x494 |
| 38 | 0x321D0 | +0x180 = 11 (left shot during 20) and 0x1DD bit1 at the end of 20 (0x32B18) | left shot in 20 set +0x180 = 11 (moveswbla/b f6267), then 21 at f6289 (0x32D0C); 0x1DD was not logged, so why 38 was not taken is **unknown** | calls param+0x41C; speed +0x59C (machines 0/1) or +0x5A0 |
| 39 | 0x32300 | +0x180 = 10 (right shot) and 0x1DE bit1 (0x32B5C) | +0x180 = 10 set (moveswbra/b f6267), then 21 at f6289 (0x1DE not logged) | calls param+0x418; speed +0x59C (0x323C8) |
| 40 | 0x32420 | +0x180 = 12 (both shots) and 0x1DF bit1 (0x32BA0) | +0x180 = 12 set (moveswbba f6265), then 21 at f6289 (0x1DF not logged) | calls param+0x420; speed +0x5A4 |
| 41 | 0x33110 | health obj+0x1D0 ≤ 0 and obj+2 ∉ {2,3}: obj+2 = 2, +0x1D0 = 0 (0x34578) | not reached | calls param+0x440 |

Other measured transitions:
- Outward levers during 20 → +0x180 = 9 at the first frame (moveswbo f6265). +0x180 is cleared while 20's counter
  +0x17A < param+0x644/2 (0x32A5C), so wake-up inputs count only in the second half of 20.
- 20's counter +0x17A gets +1 extra on frames where the stick code changes (0x32A1C-0x32A34).
- 18 and 19 advance their animation counter only while obj+0x1DB and obj+0x1DC are both ≤ 0xF9 (0x326A4; 19: in
  its +0x17E = 0 branch, 0x32810). Writers (stob scan, work/scratch/movesv/scan.py): 0xFF to (g0)+0x1DB at **0xE2A04**
  (in 0xDFCB0, on an object with a param pointer at +0x6C, next to a write of 16 to another object's +0x4C);
  decrement-if-non-zero of both in robot_input (0x37E54, 0x37E6C) and in 0x3F210 (0x3F434, 0x3F44C); all other
  stores write 0. No non-zero writer of +0x1DC was found. They were not written in run moveswig (sticks alternated
  during 19). What 0xDFCB0 is: **unknown**.
- Damage is applied only while obj+0x190 = 0 (0x33F0C); 18/19/20/21 set +0x190 = 2 each frame and param+0x664 (24)
  or +0x668 (32) on exit (0x32688, 0x32BC0, 0x32F44).
- Turbo + lever during a jump (23): no action change (movesja f2470-2476). Inward levers during a dash: no change
  (movesdi). Inward levers held at long range: only action 0 rewritten (0x38658, movesin1).
- Dash released early: 31 lasts 99 frames → 0 (movesdla/b). Dash phase +0x17E 0..4 (anims +0xF8/+0xFC, +0x100/+0x104,
  +0x108/+0x10C); a shot during phases 0-3 sets +0x174 = 1 right, 2 left, 3 both (0x31590), which calls
  param+0x3CC/+0x3D0/+0x3D4 and afterwards sets the post-dash lock +0x18E from +0x5E8..+0x608 by direction
  (0x312E0-0x31410; by +0x176, only if the action is 0 after the call). The shot needs the matching ready bit0 (0x31524,
  0x31540, 0x3155C; left writes at 0x31568); outward timer 0xFF sets +0x174 = 16. Action 0's pre-handler only
  decrements +0x18E while it is non-zero (0x370A0-0x370B4).
- Rising pre-handlers (23 0x37720, 35 0x37BC0, 37 0x37C90; 35/37 only when +0x17A > 0): while vy > 0, on a frame with
  right timer +0x138 = 0xFF and +0x170 ≠ 2 → +0x170 = 2 (0x37754); vy −= +0x62C; sub-state 7; at vy ≤ 0 → 27 if
  +0x180 = 15, else 24 (0x377B0).
- Falling (24, 0x377E0) and 29 (0x37A10) on reaching the floor (y = floor, vy = 0): action 11 if inward timer ≠ 0 and
  a close bit1 (24 also needs +0x17E = 0, 0x37810), else 25.

## Sub-state obj+0x1B2 (switch 0x33598 in 0x33440)

g3 = camera block (0x504B90 player). Steps: param+0x524 and +0x528 (Temjin 0xA00 both), +0x52C.

| value | case | effect (code) | written by |
|---|---|---|---|
| 0 | 0x335F4 | if action f1 ≠ 0: display yaw +0x2E follows yaw + twist +0x34 (±0x300), yaw += turn rate; camera yaw moves toward yaw by ±+0x528 | many clears |
| 1 | 0x335D0 | yaw = display yaw, clear +0x32/+0x34/+0x186/+0x188, sub = 0, then case 0 | **no writer found** |
| 2 | 0x336B8 | twist +0x34 moves toward (opponent angle +0x84 − yaw) by ±+0x524; camera = yaw + twist | **no writer found** |
| 3 | 0x33724 | yaw += twist, display = yaw, clear twist, sub = 4 (0x3374C) | **no writer found** |
| 4 | 0x33750 | camera word g3+0x1A is **set to** (display − camera) clamped to ±+0x524 (the clamped difference itself is stored, 0x337A4, not added); sub = 0 when within (0x337A0) | 0x3374C |
| 5 | 0x337AC | camera moves toward the opponent angle by ±+0x528 (yaw unchanged) | 19 (0x328B4), 20 (0x32A40) |
| 6 | 0x337F0 | yaw moves toward the camera yaw by ±+0x528 | **no writer found** |
| 7 | 0x3384C | yaw and display move toward the opponent angle by ±+0x524 (measured 0xA00/frame, run turn1); camera follows; sub = 0 when camera within (0x3390C) | rising pre-handlers each frame (0x37780, 0x37C2C, 0x37CFC), 20 at its end (0x32A84), per-machine code (e.g. 0x4BFE0, 0x4C3C0) |
| 8 | 0x3392C | yaw steps toward the opponent angle by ≤ ±0x200, display = camera = yaw, +0x32 decays 0x100/frame; sub = 0 when both done | **no writer found** |
| 9 | 0x339FC | twist +0x34 toward the opponent by ±+0x524; camera = yaw + twist | routines param+0x3CC/+0x3D0/+0x3D4 (called from action 31 when +0x174 = 1/2/3) at their start (Temjin 0x4E6B4, 0x4E914, 0x4EB24); also other per-machine code (e.g. 0x52074, 0x59AE4, 0x5D624) |
| 10 | 0x33A70 | yaw += twist, display = camera = yaw, clear, sub = 0 | end of those routines (0x4E838, 0x4EA94, 0x4EC4C); 9→10 in 18, 19, at dash end (0x37B10, 0x36B30, 0x36BBC, 0x36E44, 0x36EF0) |
| 11 | 0x33AA4 | yaw += twist, display = yaw, clear, sub = 12 (0x33ACC) | the handlers of actions 2-13 (e.g. 0x2F0C0, 0x2FFAC), 38/39/40 (0x321E8, 0x32318, 0x32438) |
| 12 | 0x33AD4 | display yaw turns toward the direction to the opponent (copro cmd 10 of the position difference) by ±+0x52C, yaw = display; if +0x19C ≠ 0: speed +0x1C4 × 0.5 when the step is clamped (0x33B78), × 0.75 when not clamped but ((diff + 0x400) & 0xFFFF) > 0x800 (0x33BC0); sub = 0 when within (0x33BF0) | 0x33ACC |
| 13 | 0x33C00 | clear twist; yaw turns toward the direction to the opponent by ±+0x528; display = camera = yaw | per-machine code 0x4CDBC (Temjin param+0x430 routine, action 27; run movesvj15 f2515), 0x54578 (Viper2 +0x430), 0x5F838 (in 0x5F720, owner machine **unknown**) |

Run notes: during 23 (rising) the log shows 7 written by the pre-handler and 0 by case 7 (0x3390C) every frame
(movesja f2454-2514), i.e. the camera reached the robot yaw each frame.

## Functions named with confidence

| address | name | purpose | source |
|---|---|---|---|
| 0x37D60 (table) | robot_action_prehandlers | per-action pre-handler table used by robot_input | 0x37FA8 |
| 0x37090 | pre_act00_stand | dash latch → 31; +0x18E lock; stick → 15/16 | code |
| 0x37720 | pre_act23_rise | right shot → +0x170 2, gravity, sub 7, apex → 24/27 | code; run movesja |
| 0x377E0 | pre_act24_fall | floor reached → 25, or 11 (inward timer ≠ 0, close bit1, +0x17E = 0) | code; run movesja f2574 |
| 0x37A10 | pre_act29_drop | floor reached → 25 or 11 | code; run movesji f2470 |
| 0x37BC0 | pre_act35_rise | as 0x37720 for 35, but only when +0x17A > 0 | code; run movesdja |
| 0x37C90 | pre_act37_rise | as 0x37720 for 37, but only when +0x17A > 0 | code; run moveswbo |
| 0x37B20 | pre_act33_to_walk | 33 → 16 when +0x174 ≠ 0 | code; run movesdha f2550 |
| 0x37AA0 | pre_act31_dash | if +0x17E > 0, +0x174 = 0, dash latch set and 0x18348(+0x176, 0x18260[latch]) ≠ 0 → 32 (meaning of 0x18348 **unknown**) | code |
| 0x4B050 | temjin_weapon_gauges | three weapon heat counters → ready/close flags +0x1DD..+0x1DF, gauges +0x1E2..+0x1E6 | code; run movesdist |
| 0x31C20 | act35_dash_jump | jump out of a dash | code; run movesdja |
| 0x31970 | act33_dash_to_walk | dash end with lever held → walk | code; run movesdha |
| 0x311C0 | act29_drop | vy = −param+0x618 (set by robot_input 0x385F8), speed 0 | code; run movesjip |

Not named (verifier): 0x326E0 (19), 0x32950 (20), 0x32D50 (21), 0x31E40 (36), 0x32010 (37), 0x31090 (28). The
proposed names used knock-down / lying / get-up / wake-up / landing; no run or code here shows the robot's posture,
and 28 is entered from the wall branch with the height still rising (movesvj15 f2579). Neutral names that follow
from the code: act19_big_hit (19), act20_after_19 (20), act21_after_20 (21), act36_dash_from_20,
act37_jump_from_20, act28_after_27_wall.

## Open questions

- What the per-machine routines behind +0x180 codes 1..15 and params +0x3E0..+0x430 do (weapon section).
- Writers of sub-states 1, 2, 3, 6, 8 and of obj+0x1DB/+0x1DC: none found by the store scan
  (work/scratch/moves/stores.txt, sw.txt).
- Actions 3, 26, 30, 38, 39, 40, 41 not reached in runs (need close range at wake-up, a single big hit in the air,
  Dorkas, or a robot at 0 health).
- Run nondeterminism (Measurement caveat) — cause **unknown**.

## Dash selectors obj+0x174 / +0x176 and the obj+0x4E pre-load (workflow wf_b54b3ba9-3ab, runs ds*, checked)

Runs (tools/run2.sh via work/scratch/dash/t.sh, Temjin): dsfwd `2450-2470:in1=dd,in2=dd`, dsback `ed`, dsleft `7d`,
dsright `bd`, dsjump `2450-2453:in1=7f,in2=bf`, dswalk `2450-2490:in1=df,in2=df;2458-2470:in1=dd,in2=dd`, dsshotr2
`...;2462-2475:in1=dd,in2=dc`, dssider2 `...bd/bc`, and poked caps dscap36/38/3a, dsjcap41/42/43.

- **param +0x658 / +0x65C / +0x660 are not frame counts** (notes.md said so). They pre-load the accumulated small-hit
  damage obj+0x4E: on every dash entry, if obj+0x4E + param[0x658] < param[0x660] then obj+0x4E += param[0x658]; on
  every jump entry the same with param[0x65C]. Temjin: 15 (dash), 5 (jump), cap 70. Dash entries: 0x3715C-0x3717C
  (0 → 31), 0x37648-0x3766C (17 → 31), 0x38068-0x3808C (1 → 31), 0x38738-0x3875C (2..10 → 31), 0x31BD0-0x31BF4
  (34 → 31), 0x31FB8-0x31FDC (36 → 31), 0x32C88-0x32CAC (20 → 36). Jump entries: 0x30B6C-0x30B90 (22 → 23),
  0x31C3C-0x31C60 (35), 0x320DC-0x32100 (37). No other readers.
- Measured: dsfwd f2450 obj+0x4E = 15 (0x3717C), then −1 per frame (0x34548) to 0 at f2464; dswalk f2481 15 (0x31BF4);
  dsjump f2453 5 (0x30B90). The cap is strict: poked 53 + 15 → 68 written; 55 + 15 = 70 → no write; jump 63 → 68,
  64 → 69, 65 + 5 = 70 → no write.
- So dashes and jumps bring a later small hit closer to action 19 (obj+0x4E ≥ param[0x654], 0x34228; Temjin 260).
  This follows from the code; no run combined a dash with a hit.
- The jump-crouch and dash-phase durations come from animation lengths (act22 0x30B2C-0x30B4C, act34 0x31B60-0x31B84,
  act31 0x31594-0x315B4). dsjump: action 22 f2450-2453. dsfwd: phase +0x17E 1 at f2459, 2 at f2481, 3 at f2503, 4 at
  f2525, action 0 at f2549.
- **+0x176 at dash entry = direction class** = obj+0x188 = table 0x18260[dash latch +0x137] (u16: 0,1,0,2,1,0,3,1).
  The latch also gives a yaw offset 0x18270[latch] (0, 0x8000, 0x2000, 0x4000, 0x6000, −0x2000, −0x4000, −0x6000),
  added to +0x184 and stored to +0x3C. +0x186 = 0x18280[latch] >> 1 in the stand path (0x3712C), the 16 path (0x374A4)
  and the action 1 / 2..10 paths (0x3803C, 0x3870C); 0 in the 15 path (0x3732C), the 17 path (0x3761C) and 20 → 36
  (0x32C60). Writers: 0x370E8, 0x37300, 0x37460, 0x375F0, 0x37FF8, 0x386C8; 20 → 36 (0x32C34) uses 0x18260[+0x136]
  after a 0x18290 value stored at 0x32C20 that is overwritten at once.
- Measured mapping: forward (latch 0) → +0x176 = 0, speed +0x570 (3.2); back (1) → 1, +0x574 (2.0); left (3) → 2 and
  right (6) → 3, +0x56C (3.5) (latch write 0x27554, +0x176 0x370E8, speed 0x31814 / 0x31830 / 0x31844). Side dashes
  end through action 32 at f2541 (0x36E34), then 0 at f2565; forward/back end with action 0 at f2549 (0x316CC).
- **+0x174 in a dash = shot/jump request.** Every dash entry stores 0 (0x37130, 0x37330, 0x374A8, 0x37620, 0x38040,
  0x38710, 0x32C64). During 34, and during 31 while +0x17E ≤ 3, it becomes 3 (both-shot timer 0xFF with 0x1DF bit0),
  1 (right timer 0xFF with 0x1DE bit0), 2 (left, 0x1DD bit0) or 16 (outward timer 0xFF), in that order (0x31568 /
  0x31590, 0x31B5C, 0x31F44). In action 33 +0x174 is an animation-done flag (1 at 0x31A24, 0 at 0x31A64). Measured
  dsshotr2: right timer 0xFF at f2464, +0x174 = 1 (0x31590), speed 2.74 = +0x57C (0x31720); dssider2: +0x174 = 1 with
  +0x176 = 3 → 2.7 = +0x578 (0x31750); both ended with action 0 from Temjin's param+0x3CC routine (0x4E868) at f2555.
  This confirms the table in notes.md: rows +0x174, columns +0x176.
- Dash from walk goes through action 34 (23 frames, 0x372E8 / 0x37448) before 31; from stand, 17 and actions 1 / 2..10
  straight to 31 (0x370D0, 0x375D8, 0x37FE0, 0x386B0). dswalk: 34 at f2458, 31 at f2481 with phase 1.
- Other writers of +0x174 / +0x176: hit side 0..3 from 0x182C8 (0x34320); +0x174 = damage > 500 (0x34354, action
  19); 0x4B3B0 (0x4B4C8), 0x4B5C0 (0x4B6F4), 0x4B7F0 (0x4B964) set action 9 with +0x176 = −1 and +0x174 = +0x182;
  0x4B980 sets action 9 with +0x176 = +0x188 (0x4BA78-0x4BA7C); 0x27D40 copies both from the link block; 0x4BD80
  stores 1 or 0 to +0x176 (0x4BDB4 / 0x4BDBC); other machines' routines (0x4F010..0x66B30) store non-zero values.
- **Unknown:** the lever inputs for latch values 2, 4, 5, 7 (diagonals; only from the tables); the full stick-code →
  class switch in 0x25C50 (0x27330-0x274D0); the +0x174 = 2 / 3 rows and the +0x176 = 1 column with a shot; why side
  dashes end through action 32; 0x18348 in pre_act31; the dead 0x18290 value.

## Why dashes end through action 32 (workflow wf_5be4770f-5e4, runs de*, checked)

- **Wall stop at 0x36E34** (robot_move): after x += vx, z += vz it calls floor_query 0x70320 at the new point
  (0x369A4). A height ≥ 1000.0 (0x369B8-0x369C4) is a wall: the velocity is turned to slide along it (wall angle
  ± 0x4010, same magnitude, 0x36DC8 / 0x36DF0); then, if the action is 31 and |movement angle − wall angle| ≤ 0xFFF
  (about ±22.5°), and (+0x17E == 0 or +0x174 == 0), action = 32 (0x36E34), +0x1B2 9 → 10, +0x17A = 0, and the robot
  does not move this frame (0x36E50). Otherwise (0x36E54): Temjin (+0x64 == 0) in action 27 → 28 without moving;
  else a second floor_query at the slid point (0x36EA8), and a rise > 4.0 in action 31 gives 32 at 0x36EE0 with the
  velocity zeroed; else it slides. Other writers of 32 with a floor rise > 4.0: 0x36B20 (same angle test), 0x36BAC
  (no angle test). None of these three was triggered in the runs.
- **floor_query 0x70320:** outside the grid (int(coord + 512) >> 1 above 0x1FF) it returns 99999.0 and angle 0. Inside,
  the cell is ((z + 640)/40)·32 + (x + 640)/40 in the table at [0x51BB20]; the height comes from copro commands 0x41 / 53
  with a 20-byte record from [0x51BB24]; cell bytes with bit 5 set call a handler from 0x6F7A0. At ≥ 1000 the stored
  angle is cell byte << 8; below 1000 the robot at 0x503AD0 gets 0x562C80, other objects 0x562C84 (1P) or 0 (meaning
  **unknown**).
- **Measured (Temjin):** deright2 (`2450-2470:in1=bd,in2=bd`): x += 3.5 per frame; at f2541 the query point (322.0,
  −60.02) returns 199999.98 with wall angle 0xC000 = movement angle → 32 at 0x36E34 (phase 4, +0x174 = 0); x stays
  318.5; action 0 at f2565 (0x318C8). deleft: mirror (x = −322, angle 0x4000). A forward dash from z = −60 at 3.2 per
  frame reaches only z = 256.8 before its end at f2549, and back at 2.0 only −258, so they end with 0 at 0x316CC; a
  second dash near the wall also stops at 0x36E34 (defwd2: 32 at f2579, z 320.8, angle 0; deback2: 32 at f2591, z
  −322, angle 0x8000). In 32 against the wall the robot slides (defwd2 x −2.77, −5.43, −7.96 at z ≈ 317.6). On this
  stage the wall starts at |x| or |z| ≈ 320 (cells 24 / 7). The Apharmd forward dash in machine_6.md that stopped at
  z = 318 fits the same rule by arithmetic (not measured).
- **Opposite-dash cancel, pre_act31 0x37AA0:** 0x18348(a, b) is 1 only for (0,1), (1,0), (2,3), (3,2), i.e. opposite
  direction classes. If +0x17E > 0, +0x174 == 0, the latch +0x137 != 0xFF and 0x18348(+0x176, 0x18260[latch]) == 1 →
  action 32 (0x37B00). decancel (right dash, then left turbo at f2480): 32 at f2480, velocity magnitude decays,
  action 0 at f2503 (0x318C8); obj+0x1C4 stays 3.5.
- The latch +0x137 is reset to 0xFF each frame at 0x26D74 and set at 0x27554 (from byte +0x4A of the input record
  [fp+0x140], under conditions at 0x274FC-0x27548 that were not traced); in decancel it was written f2450-2459 but not
  f2460-2479 although the input was held (why is **unknown**).
- **Unknown:** the slide case and the floor-rise writers (never measured); the cell table at 0x2FC0D50 and wall
  positions on other stages; the 0x6F7A0 handlers.
