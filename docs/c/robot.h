/* Verified by an independent check: 160 claims re-checked (field offsets, writer/reader addresses, param offsets and
 * table layouts against pseudoc of 0x25C50, 0x33440, 0x301B0..0x31C18, 0x28160, 0x37E10 and the ROM words); changed:
 * status (+0x02) "0 fighting" -> what the code shows, health_max writer 0x28330 -> 0x2832C, shot_state "1 idle" ->
 * "1 set with action 0", heading_held condition completed, g_cur_params also written by robot_input 0x37E24. */
/*
 * robot.h - robot object and machine parameter block of arcade Virtual-On (MAME "vonu"), as annotated C.
 *
 * Documentation form: not compiled, not checked by a compiler. Every field gives the instruction that
 * writes/reads it, or the docs section it comes from (docs/notes.md, docs/sections/*.md). A field whose
 * meaning is not established is called unk_XXX / pNNN / fNN and says "unknown". Offsets are exact; the pads
 * (unk_XXX[n]) are the gaps where no access is documented here.
 *
 * Generated from the field lists in work/scratch/cdec/genh.py (pads computed so every offset is exact).
 *
 * Objects: 0x503AD0 (this board's robot), 0x5040D0 (opponent), 0x600 bytes each (notes.md "Robot objects").
 * Parameter block: ROM, 0x19270[machine id] (notes.md "Machines"); obj->params.
 */
#pragma once

typedef unsigned char  u8;   typedef signed char  s8;
typedef unsigned short u16;  typedef signed short s16;
typedef unsigned int   u32;  typedef signed int   s32;
typedef float          f32;

/* ---- globals used by the robot code (addresses) ---- */
#define g_mode          (*(u32 *)0x5039F4)  /* main mode; 4 = game (notes.md "Main loop") */
#define g_game_state    (*(u32 *)0x503A00)  /* game state; 10 = fight, 12, 20 tested in 0x25C50 */
#define g_cur_params    (*(struct robot_params **)0x51AB14)  /* params of the robot being processed; set by robot_input (0x37E24) and robot_move (0x3353C) */
#define g_anim_rec_a    (*(void **)0x51AB08) /* animation record; its u16 at +4 is the length (damage.md, machine_2/3.md) */
#define g_anim_rec_b    (*(void **)0x51AB0C) /* second animation record pointer of the pair */
#define g_anim_frame_a  (*(s16 *)0x51AB10)   /* frame for rec_a */
#define g_anim_frame_b  (*(s16 *)0x51AB12)   /* frame for rec_b */
#define g_in_pressed    (*(u32 *)0x50249C)   /* pressed bits (notes.md "Inputs") */
#define g_in_new        (*(u32 *)0x5024A4)   /* newly pressed bits */
#define g_frame_5024E8  (*(u32 *)0x5024E8)   /* incremented frame counter as used by cpuai.md / damage.md; tested & 1, & 3 here */
#define g_fight_t       (*(s32 *)0x503A20)   /* fight frame counter (damage.md) */
#define g_dmg_scale     (*(s32 *)0x503AB4)   /* S of the damage formula (damage.md) */
#define g_link_role     (*(u32 *)0x503A04)   /* tested == 2 by the part/draw code; meaning per link.md */
#define g_cam_player    ((u8 *)0x504B90)     /* camera block for ctrl_kind 0 (notes.md "Camera") */
#define g_cam_other     ((u8 *)0x504BE0)     /* camera block for other kinds */
#define CAM_YAW(c)      (*(s16 *)((c) + 0x1A)) /* camera yaw word, follows the robot (notes.md, run cam1) */
#define g_cam_roll_bac  (*(s16 *)0x504BAC)   /* player camera block +0x1C: moved +-0x100/frame by turn_rate (0x3476C-0x34814); meaning unknown */
#define g_cam_bd8       (*(s16 *)0x504BD8)   /* set to 36 / 48 by actions 18 / 19 (0x3481C-0x34854); meaning unknown */

/* input masks (words at 0x3CA4/0x3CA8/0x3CD4/0x3CD8, notes.md "Controls") */
#define M_LSHOT   0x100     /* [0x3CA4] */
#define M_LTURBO  0x200     /* [0x3CA8] */
#define M_RSHOT   0x10000   /* [0x3CD4] */
#define M_RTURBO  0x20000   /* [0x3CD8] */

/* copro FIFO (notes.md "Copro"): write cmd, write args, read results */
#define COPRO (*(volatile u32 *)0x884000)
f32 copro_dist(f32 x1, f32 x2, f32 y1, f32 y2, f32 z1, f32 z2); /* cmd 31: sqrt((x2-x1)^2+(y2-y1)^2+(z2-z1)^2) (notes.md) */
s16 copro_atan2(f32 a, f32 b);         /* cmd 10: FIX(atan2(b, a) * 32768/pi) (notes.md) */
f32 copro_sin(u16 angle, f32 s);       /* cmd 29: sin(angle*pi/32768) * s */
f32 copro_cos(u16 angle, f32 s);       /* cmd 30: cos(angle*pi/32768) * s */

/* ---- structures ---- */

typedef struct proj_slot {
    u8    kind;                    /* +0x000  0 free, 1..0xCC */
    u8    unk_001[0x1];            /* +0x001  unknown */
    u16   flags;                   /* +0x002  bit15 end state, bit14, bit13 homing, bit10 hit (weapons.md, damage.md) */
    u16   age;                     /* +0x004  +1/frame in flight; end-state countdown */
    s16   pitch;                   /* +0x006   */
    s16   heading;                 /* +0x008   */
    s16   unk_0a;                  /* +0x00A  0 at spawn */
    u16   floor_c;                 /* +0x00C  written by 0x6FA10; unknown */
    u16   floor_e;                 /* +0x00E  written by 0x6FA10; unknown */
    f32   pos[3];                  /* +0x010  x, y, z */
    f32   floor_y;                 /* +0x01C  floor height under the projectile */
} proj_slot;  /* sizeof = 0x20 */

typedef struct robot {
    s16   f00;                     /* +0x000  0 at init (0x2816C); meaning unknown */
    s16   status;                  /* +0x002  written from g13 at init (0x28174); the hit-application block runs only when 0 (0x33EBC); 2 = KO (0x3456C); 3 when ko_count == 0x4B (0x33EAC); 1 tested (0x35B2C) - meaning of 1 unknown */
    void * handler;                /* +0x004  per-frame handler, set by robot_init 0x28160 from the control kind */
    f32   x;                       /* +0x008  position x: x += vx (0x36C7C ff) */
    f32   y;                       /* +0x00C  position y: = floor_y when on the floor (0x36CE4), += vy in act23/24 */
    f32   z;                       /* +0x010  position z: z += vz */
    f32   pt14[3];                 /* +0x014  copro cmd 0x20 result (0x355AC); what it represents unknown (geom.md); [1] compared with the opponent at 0x34644 */
    f32   pt20[3];                 /* +0x020  copro cmd 0x20 result (0x35AC0); unknown (geom.md) */
    u8    unk_02C[0x2];            /* +0x02C  unknown */
    s16   disp_yaw;                /* +0x02E  displayed yaw; = yaw + 2*yaw_ofs_186 at 0x36500 */
    s16   ctrl_kind;               /* +0x030  control kind g2 of 0x28160: 0 player, 1 CPU, 3 link, 4, 5, 6 (0x25CF4, 0x25D04) */
    s16   unk_32;                  /* +0x032  decays 0x100/frame in sub-state 8 (0x33994); cleared by many sub-states; meaning unknown */
    s16   twist;                   /* +0x034  added to yaw by sub-states 3/10/11 (moves.md "twist") */
    s16   unk_36;                  /* +0x036  subtracted when building aim_3a (0x345D8); unknown */
    s16   unk_38;                  /* +0x038  tested at 0x3466C/0x3468C; cleared in game state 12; unknown */
    s16   aim_3a;                  /* +0x03A  opp_angle - disp_yaw - unk_36 (-0x8000 when 0x2000 < yaw_ofs_186 <= 0x5FFF), clamped +-0x3000 (0x345AC-0x346A4); use unknown */
    s16   move_dir;                /* +0x03C  direction used by the velocity code in actions 19/20/31/34 and the extra pushes of 18/11 (0x365B0, 0x36818); = hit_angle on some hits (damage.md) */
    s16   hit_x3e[4];              /* +0x03E  +0x3E..+0x44: written by the 0xDFCB0 hit path, passed to 0x3F900 (damage.md); unknown */
    s16   hit_46;                  /* +0x046  set to -1 on every applied hit (0x34514) */
    s16   hit_src;                 /* +0x048  (slot index << 8) | slot type byte (damage.md) */
    s16   hit_dmg_in;              /* +0x04A  incoming damage before scaling (damage.md) */
    s16   hit_kind;                /* +0x04C  1 slot hit, 16 from 0xDFCB0 (damage.md) */
    s16   hit_accum;               /* +0x04E  accumulated small-hit damage, -1/frame (0x34548); act22/act34 add param 0x65C/0x658 to it (0x30B90, 0x31BF4) */
    s16   hit_angle;               /* +0x050  hit angle (damage.md) */
    u8    unk_052[0x2];            /* +0x052  unknown */
    f32   f54;                     /* +0x054  = pt20[1] - y + 3.0 (0x35AF0-0x35B1C); unknown */
    u8    unk_058[0xC];            /* +0x058  unknown */
    s32   machine;                 /* +0x064  machine id 0..9 (0x2817C) */
    s32   side;                    /* +0x068  g5 of 0x28160; selects the second set of sound codes here (0x359BC, 0x30A94, 0x34F20) */
    void * params;                 /* +0x06C  machine parameter block (ROM), struct robot_params */
    void * params_side;            /* +0x070  params, or params + 0x38 when side != 0 (0x28364/0x28388) */
    void * opp;                    /* +0x074  opponent object */
    void * sub78;                  /* +0x078  0x5046D0 / 0x504930; 12-byte records read by the part code (0x35BD8); unknown */
    f32   opp_dist;                /* +0x07C  horizontal distance to the opponent, copro cmd 31 (0x33468-0x334B8) */
    f32   opp_dy;                  /* +0x080  y - opp->y (0x334FC-0x33508) */
    s16   opp_angle;               /* +0x084  cmd10(opp.z - z, x - opp.x) (0x334BC-0x334F8) */
    s16   facing_opp;              /* +0x086  ((opp_angle - yaw + 0x9FF) & 0xFFFF) <= 0x13FE (0x3350C-0x3354C) */
    f32   pts88[6];                /* +0x088  +0x88..+0x9C: written by 0x24280 (geom.md, weapons.md); unknown */
    u8    lock_a0;                 /* +0x0A0  selects turn-rate params in 0x25C50; projectiles aim at the opponent when != 0 (weapons.md); further meaning unknown */
    u8    unk_0A1[0x3];            /* +0x0A1  unknown */
    f32   opp_x;                   /* +0x0A4  copy of opp->x (0x33458) */
    f32   opp_z;                   /* +0x0A8  copy of opp->z (0x33464) */
    f32   scale_ac;                /* +0x0AC  sent with copro cmd 42 each frame (0x3470C); initial value param 0x448 (machine_8_9.md) */
    u16   part_b0[30];             /* +0x0B0  +0xB0..+0xEB: per-part words indexed from +0xB0, +0xB6, +0xDA by 0x35B28-0x364DC; +0xB2 read at 0x34DA0; layout unknown */
    u32   in_pressed;              /* +0x0EC  copy of 0x50249C (0x25C68) */
    u32   in_new;                  /* +0x0F0  copy of 0x5024A4 (0x25C7C) */
    f32   strafe_cmd;              /* +0x0F4  strafe command, + = left (0x26A88) */
    f32   fwd_cmd;                 /* +0x0F8  forward command (0x26A8C) */
    s16   d_strafe;                /* +0x0FC  peak-held (old - new strafe)*4096, decays 0x100/frame (0x267C0-0x26878) */
    s16   d_fwd;                   /* +0x0FE  same for the forward command (0x2687C-0x26934) */
    s16   d_mag;                   /* +0x100  same for the command magnitude (0x26938-0x26A7C) */
    s16   stick_heading;           /* +0x102  half-angle of (fwd, strafe) or 0/0x2000/0x4000/0x6000; 0x8000 = none (0x26D6C-0x26E6C) */
    s16   heading_held;            /* +0x104  = stick_heading while sticks unchanged <= 10 frames and stick_heading bit 15 clear, else -1; not written while sticks == 0xFFFF (0x26EF0-0x26F1C) */
    u16   prev_sticks;             /* +0x106  previous sticks (0x25C90) */
    u16   sticks;                  /* +0x108  left code << 8 | right code (0x25D6C) */
    s16   turn_rate;               /* +0x10A  yaw change per frame (0x26BA8 ff) */
    s16   unk_10C;                 /* +0x10C  copied to the link block (link.md); unknown */
    s16   turn_sign;               /* +0x10E  0, or +1/-1 when turning without a move command (0x26A90, 0x26C1C, 0x26C34) */
    u8    unk_110[0x4];            /* +0x110  unknown */
    s16   hold_l[8];               /* +0x114  left stick per-direction hold counters (0x25F70-0x2608C) */
    s16   hold_r[8];               /* +0x124  right stick per-direction hold counters (0x260E0-0x2625C) */
    u8    sticks_same;             /* +0x134  frames sticks unchanged (0x26EB4-0x26EEC) */
    u8    sticks_centred;          /* +0x135  frames both sticks centred (0x26E90-0x26EAC) */
    u8    move_class;              /* +0x136  8-way move class 0..7, 0xFF (0x272B8-0x274D0) */
    u8    dash_latch;              /* +0x137  move class latched by a turbo press (0x2754C) */
    u8    rshot_t;                 /* +0x138  right-shot hold timer (0x271DC) */
    u8    lshot_t;                 /* +0x139  left-shot hold timer (0x27208) */
    u8    both_t;                  /* +0x13A  both-shots timer (0x27184) */
    u8    inward_t;                /* +0x13B  levers-inward timer (+0x108 == 0x602) (0x25D9C-0x25DD0) */
    u8    outward_t;               /* +0x13C  levers-outward timer (+0x108 == 0x206) (0x25E68-0x25E9C) */
    u8    unk_13D[0x1];            /* +0x13D  unknown */
    u8    lshot_new_t;             /* +0x13E  left-shot new-press timer (0x2712C) */
    u8    rshot_new_t;             /* +0x13F  right-shot new-press timer (0x270E4) */
    u8    lshot_count;             /* +0x140  +1 per left-shot press (0x27138) */
    u8    rshot_count;             /* +0x141  +1 per right-shot press (0x270F0) */
    u8    lturbo_t;                /* +0x142  left turbo hold timer (0x2722C-0x27260) */
    u8    rturbo_t;                /* +0x143  right turbo hold timer (0x27280-0x272B4) */
    u8    unk_144[0xC];            /* +0x144  unknown */
    f32   vy;                      /* +0x150  vertical velocity: = param jump_vy in act22 (0x30BA0), y += vy in act23/24 */
    f32   floor_y;                 /* +0x154  floor height at the new position, floor_query (0x369A8) */
    f32   pt158[3];                /* +0x158  copro cmd 0x20 result (0x357E8); unknown (geom.md) */
    f32   pt164[3];                /* +0x164  copro cmd 0x20 result (0x358F4); unknown (geom.md) */
    s16   shot_state;              /* +0x170  shot state (weapons.md): 1 set with action 0 (meaning of the value itself unknown), 2 right, 3 left, 5, 6; 4 unknown */
    s16   action;                  /* +0x172  action id, table 0x33190 */
    s16   sel_174;                 /* +0x174  dash: shot request 1 R / 2 L / 3 C / 16 outward (0x31590); act19: damage > 500 (damage.md) */
    s16   sel_176;                 /* +0x176  dash variant (selects speed/anim/lock params); hit side 0..3 (damage.md); meaning per use unknown */
    s16   shot_counter;            /* +0x178  frame counter of the per-machine shot routines (weapons.md) */
    s16   anim_frame;              /* +0x17A  animation frame counter */
    s16   phase_17c;               /* +0x17C  per-action phase / flag; cleared on aerial shot selection (0x30AE0) */
    s16   phase_17e;               /* +0x17E  dash phase 0..4 (0x316FC); aerial shot 1/2/3 (0x30B28); reaction variant (damage.md) */
    s16   weapon_req;              /* +0x180  weapon request code (moves.md) */
    s16   weapon_req2;             /* +0x182  0..3 (weapons.md); unknown */
    s16   yaw;                     /* +0x184  base yaw, 65536 = full turn */
    s16   yaw_ofs_186;             /* +0x186  disp_yaw = yaw + 2*this (0x364F0-0x36500) */
    s16   move_dir_code;           /* +0x188  0 forward, 1 back, 2 left, 3 right (notes, run tour188) */
    u8    unk_18A[0x2];            /* +0x18A  unknown */
    s16   ko_count;                /* +0x18C  0 at KO (0x34584), +1/frame while status == 2 (0x33DD8) */
    s16   post_dash_lock;          /* +0x18E  set from param 0x5E8..0x608 after a dash shot (0x312E0 ff) */
    s16   hit_ignore;              /* +0x190  hit-ignore timer, -1/frame (0x34530) */
    s16   absorb;                  /* +0x192  damage absorber (damage.md) */
    s16   turn_anim;               /* +0x194  stand turning animation frame, -15..15 (0x3027C-0x304D0) */
    s16   dash_snd_on;             /* +0x196  1 after the dash-on sound (0x34F50), 0 after the dash-off sound (0x34FA0) */
    s16   unk_198;                 /* +0x198  +-24 triggers 0x40118/0x400A8, then moves 1/frame toward 0 (0x34874-0x3493C); unknown */
    s16   hit_level;               /* +0x19A  damage.md; meaning unknown */
    s16   flag_19c;                /* +0x19C  cleared each frame (0x346BC); when set the velocity follows yaw (0x36504) and sub-state 12 scales speed */
    s16   unk_19E;                 /* +0x19E  written 0x36150/0x36218; unknown */
    s16   unk_1A0;                 /* +0x1A0  cleared at dash start (0x31BA4); unknown */
    u8    unk_1A2[0x6];            /* +0x1A2  unknown */
    u8    unk_1a8;                 /* +0x1A8  = 2 at the end of walk stop / landing / dash; 1 at dash start; unknown */
    u8    unk_1a9;                 /* +0x1A9  = 1 at dash start (0x31BC0); unknown */
    s8    unk_1aa;                 /* +0x1AA  argument of 0x8E970/0x8EBF0 (0x34A84); unknown */
    u8    fire_r;                  /* +0x1AB  fire flag R (weapons.md); cleared each frame (0x346AC) */
    u8    fire_l;                  /* +0x1AC  fire flag L */
    u8    fire_c;                  /* +0x1AD  fire flag C */
    u8    unk_1ae;                 /* +0x1AE  unknown */
    u8    unk_1af;                 /* +0x1AF  cleared each frame (0x346B8); 1 landing, 4 dash end; 3/4 cause 0x40118 calls (0x34940); unknown */
    u8    unk_1b0;                 /* +0x1B0  unknown (machine sections) */
    u8    unk_1B1[0x1];            /* +0x1B1  unknown */
    s16   substate;                /* +0x1B2  turning sub-state 0..13, switch 0x33598 */
    u32   unk_1b4;                 /* +0x1B4  cleared each frame (0x346B4); code pointer set by per-machine code (machine_4/6.md) */
    u8    unk_1B8[0x8];            /* +0x1B8  unknown */
    s16   unk_1c0;                 /* +0x1C0  hit angle for the 0xDFCB0 path (damage.md) */
    u8    unk_1C2[0x2];            /* +0x1C2  unknown */
    f32   speed;                   /* +0x1C4  speed scalar, zeroed each frame at 0x34714, set by the action handler */
    f32   vx;                      /* +0x1C8  x velocity; zeroed each frame by 0xDF5D0 */
    f32   vz;                      /* +0x1CC  z velocity */
    s16   health;                  /* +0x1D0  health (damage.md) */
    s16   health_1d2;              /* +0x1D2  moves toward health by health_step (0x248F8) */
    s16   health_step;             /* +0x1D4  health/100 at init (0x28350) */
    s16   dmg_frame;               /* +0x1D6  damage applied this frame (0x3410C) */
    s16   health_max;              /* +0x1D8  start health (0x2832C) */
    u8    unk_1da;                 /* +0x1DA  0xFF / countdown (damage.md); unknown */
    u8    anim_hold_1db;           /* +0x1DB  animation counters advance only while <= 0xF9 (0x3052C) */
    u8    anim_hold_1dc;           /* +0x1DC  same (0x30540) */
    u8    ready_l;                 /* +0x1DD  bit0 heat ok, bit1 close (0x4B050) */
    u8    ready_r;                 /* +0x1DE  same, right weapon */
    u8    ready_c;                 /* +0x1DF  same, centre weapon */
    u8    can_dash;                /* +0x1E0  dash_heat <= max - per_dash (0x26FD4) */
    u8    unk_1E1[0x1];            /* +0x1E1  unknown */
    s16   gauge_l;                 /* +0x1E2  weapon gauge % (0x4B050) */
    s16   gauge_r;                 /* +0x1E4   */
    s16   gauge_c;                 /* +0x1E6   */
    s16   dash_gauge;              /* +0x1E8  (max - heat)*100/max (0x27010) */
    s16   heat_l;                  /* +0x1EA  weapon heat (0x4B050) */
    s16   heat_r;                  /* +0x1EC   */
    s16   heat_c;                  /* +0x1EE   */
    s16   dash_heat;               /* +0x1F0  dash heat (0x26F60-0x26FA0, 0x27578) */
    u8    unk_1F2[0x6];            /* +0x1F2  unknown */
    s16   unk_1f8;                 /* +0x1F8  per-machine code (machine_6.md); unknown */
    s16   unk_1fa;                 /* +0x1FA  same; unknown */
    s16   snd_code;                /* +0x1FC  0xFF each frame (0x33554); fire-R sound code (0x359E4); sent to the partner (link.md) */
    u8    unk_1FE[0x2];            /* +0x1FE  unknown */
    struct proj_slot slots[32];    /* +0x200  projectile slots (weapons.md) */
} robot;  /* sizeof = 0x600 */

typedef struct robot_params {
    u8    side_block[112];         /* +0x000  two 0x38-byte blocks, one per side (obj->params_side); read: +0x00 ptr (its +0xC at 0x34DB4), +0x08/+0x10 ptrs (0x34BD4/0x34A54), +0x30 ptr to 12-byte records and +0x34 count (0x35B44-0x35B70) */
    void * anim[206];              /* +0x070  +0x70..+0x3A7: animation record pointers (u16 at record+4 = length) where read: stand 0x70/0x74, walk start 0x78/0x7C+d*8, turn 0x98..0xB4, walk 0xB8/0xBC+d*8, walk stop 0xD8/0xDC+d*8, dash 0xF8..0x10C+s*32, dash start 0x180/0x184+s*24, jump 0x308/0x30C, rise 0x310/0x314, fall 0x318/0x31C, land 0x320..0x32C; other words unknown */
    void * fn_stand_shot2;         /* +0x3A8  shot_state 2 in stand (0x301FC) */
    void * fn_walk_shot2;          /* +0x3AC  shot_state 2 in walk (0x30768) */
    void * fn_stand_shot3;         /* +0x3B0   */
    void * fn_walk_shot3;          /* +0x3B4   */
    void * fn_stand_shot5;         /* +0x3B8   */
    void * fn_walk_shot5;          /* +0x3BC   */
    void * fn_stand_shot4;         /* +0x3C0   */
    void * fn_walk_shot4;          /* +0x3C4   */
    void * fn_act1;                /* +0x3C8  action 1 (weapons.md) */
    void * fn_dash_shot_r;         /* +0x3CC  act31, sel_174 == 1 (0x312B4) */
    void * fn_dash_shot_l;         /* +0x3D0  sel_174 == 2 */
    void * fn_dash_shot_c;         /* +0x3D4  sel_174 == 3 */
    void * fn_air_shot_1;          /* +0x3D8  act24, phase_17e == 1 (0x30D08) */
    void * fn_air_shot_2;          /* +0x3DC   */
    void * fn_air_shot_3;          /* +0x3E0   */
    void * fn_close_r;             /* +0x3E4  action 2; also the close-range condition (moves.md) */
    void * fn_close_l;             /* +0x3E8  action 3 */
    void * fn_close_c;             /* +0x3EC  action 4 */
    void * fn_req[13];             /* +0x3F0  +0x3F0..+0x420: weapon-request routines (moves.md, weapons.md); individual meaning unknown */
    void * fn_act14[3];            /* +0x424  action 14 R / L / C */
    void * fn_430;                 /* +0x430  moves.md (actions 27/30) */
    void * fn_frame_434;           /* +0x434  called every frame after the action handler (0x34870) */
    void * fn_frame_438;           /* +0x438  called every frame (0x34EF8) */
    u8    unk_43C[0x4];            /* +0x43C  unknown */
    void * fn_act41;               /* +0x440  action 41 callback (damage.md) */
    void * fn_weapon_gauges;       /* +0x444  weapon heat / ready routine (0x35978) */
    f32   scale_init;              /* +0x448  initial obj->scale_ac (machine_8_9.md) */
    s32   health_44c;              /* +0x44C  health = param[0x44C + r6*4] (0x28320); range of r6 unknown */
    u8    unk_450[0x34];           /* +0x450  unknown */
    s32   flag_484;                /* +0x484  != 0: extra copro cmds 21/20 of aim_3a/unk_38 (0x34D54) */
    s32   snd_fire_r[2];           /* +0x488  side 0 / side 1 (0x359C4) */
    s32   snd_jump[2];             /* +0x490  side 0 / 1 (0x30A94) */
    s32   snd_dash_on;             /* +0x498  side 0 (0x34F38) */
    s32   snd_dash_off;            /* +0x49C  side 0 (0x34F8C) */
    s32   snd_dash_on_1;           /* +0x4A0  side 1 */
    s32   snd_dash_off_1;          /* +0x4A4  side 1 */
    s32   hold_inc[8];             /* +0x4A8  hold counter increase per direction */
    s32   hold_decay[8];           /* +0x4C8  hold counter decay */
    s32   hold_decay2[8];          /* +0x4E8  second decay applied to the not-held directions */
    s32   hold_floor;              /* +0x508  counters below this after a decay step become 0 (0x25D7C, 0x26070) */
    s32   turn_rate[6];            /* +0x50C  turn-rate factors, selection in controls.c */
    s32   turn_step_a;             /* +0x524  sub-states 2/4/7/9 step */
    s32   turn_step_b;             /* +0x528  sub-states 0/5/6/7/13 camera/yaw step */
    s32   turn_step_c;             /* +0x52C  sub-state 12 step */
    f32   walk_start_spd[3];       /* +0x530  side, fwd, back */
    f32   walk_spd[3];             /* +0x53C  side, fwd, back */
    f32   rise_spd[3];             /* +0x548  other (side), dir 0, dir 1 (act23/24) */
    f32   walk_shot_a_spd[3];      /* +0x554  shot_state 2/4: side, fwd, back */
    f32   walk_shot_b_spd[3];      /* +0x560  shot_state 3/5: side, fwd, back */
    f32   dash_spd[12];            /* +0x56C  [sel_174: other,1,2,3][sel_176: other,0,1] */
    f32   spd_59c[3];              /* +0x59C  +0x59C/+0x5A0/+0x5A4 (moves.md, actions 38-40) */
    u8    unk_5A8[0x8];            /* +0x5A8  unknown */
    f32   close_dist[3];           /* +0x5B0  R, L, C (0x4B050) */
    s16   close_angle[3];          /* +0x5BC  R, L, C */
    u8    unk_5C2[0x2];            /* +0x5C2  unknown */
    s32   dmg_5c4[3];              /* +0x5C4  0xDFCB0 hit damage (damage.md) */
    s32   heat_cost[3];            /* +0x5D0  R, L, C */
    s32   heat_max[3];             /* +0x5DC  R, L, C */
    s32   dash_lock[9];            /* +0x5E8  post-dash lock: R (other,0,1), L, C (0x312D4 ff) */
    s32   dash_heat_per;           /* +0x60C   */
    s32   dash_heat_max;           /* +0x610   */
    f32   jump_vy;                 /* +0x614  vy in act22 (0x30B9C) */
    f32   drop_vy;                 /* +0x618  act29 vy = -this (moves.md) */
    f32   fall_vmax;               /* +0x61C  act24 stops adding gravity at vy <= -this (0x30DDC) */
    u32   p620;                    /* +0x620  pre-handler 26 (moves.md); type unknown */
    u8    unk_624[0x4];            /* +0x624  unknown */
    u32   p628;                    /* +0x628  act29 (moves.md); type unknown */
    f32   gravity;                 /* +0x62C  (0x30DF4) */
    u32   p630;                    /* +0x630  pre-handler 26; type unknown */
    u8    unk_634[0x4];            /* +0x634  unknown */
    u32   p638;                    /* +0x638  act29; type unknown */
    s32   dmg_pct_act11;           /* +0x63C  damage.md */
    s32   dmg_pct_act14;           /* +0x640  damage.md */
    s32   act20_len;               /* +0x644  moves.md */
    s32   react[4];                /* +0x648  +0x648/+0x64C/+0x650/+0x654 hit-reaction thresholds (damage.md) */
    s32   p658;                    /* +0x658  added to hit_accum at dash start (0x31BE8); unknown */
    s32   p65c;                    /* +0x65C  added to hit_accum at jump start (0x30B84); unknown */
    s32   p660;                    /* +0x660  limit for those additions (0x30B80, 0x31BE4); unknown */
    s32   ignore_664;              /* +0x664  hit_ignore after 18/19-21 (damage.md) */
    s32   ignore_668;              /* +0x668   */
    s32   ignore_66c;              /* +0x66C   */
    f32   push_act18;              /* +0x670  (0x3681C) */
    f32   spd_act19;               /* +0x674  moves.md */
    f32   push_act11;              /* +0x678  (0x36888) */
    u8    unk_67C[0x10];           /* +0x67C  unknown */
    u8    weapon_name[48];         /* +0x68C  three 16-byte weapon names */
    u8    name[16];                /* +0x6BC  machine name */
} robot_params;  /* sizeof = 0x6CC */

/* Action table 0x33190: 43 entries of 16 bytes {handler, f1, f2, f3} (dumped from ROM; notes.md "Action table").
 * f1 != 0 enables the stick turn in sub-state 0 (0x33600). robot_move calls handler(obj) for action <= 42 (0x3473C). */
struct action_entry { void (*handler)(struct robot *); u32 f1, f2, f3; };
extern struct action_entry action_table[43];   /* 0x33190 */
