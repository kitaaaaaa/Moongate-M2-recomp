/* Verified by an independent check: 150 claims re-checked (switch table 0x33598 and every sub-state, KO block,
 * aim_3a, per-frame clears, dispatch, camera words, effect calls, dash sounds, weapons, velocity, integration and
 * floor tests against pseudoc 0x33440-0x3708C; summary blocks spot-checked); changed: caller list (0x27D40 and
 * 0x27FE0 also call it, xref), "every frame" of 0x34520 qualified, COPRO 6/5 writes around param 0x438 added. */
/*
 * robot_move.c - robot_move, 0x33440-0x3708C (called once per frame per robot by the handlers 0x27970 / 0x28000 /
 * 0x27D40 / 0x27FE0: xref calls at 0x27A0C, 0x280A0, 0x27FCC, 0x27FEC). Movement, turning, action dispatch, velocity, integration and floor tests.
 *
 * Annotated C derived instruction by instruction from `python tools/pseudoc.py work/prog.bin 33440`
 * (work/scratch/cdec/33440.txt, 3335 lines). Documentation form, not compiled. Every block cites its
 * address range. Branch conditions and constants are the code's. Blocks marked SUMMARY (damage, KO effects,
 * part/matrix submission, hit-effect parts) are described with their range and the source section instead of
 * being written out; everything else is written out.
 *
 * In the code g0 = r8 = obj, r9 = obj->opp (0x3344C; r9 is not reassigned in the function).
 * "clamp step" below = the pattern  d = s16(a - b); step = d > lim ? lim : d < -lim ? -lim : d.
 * Careful when reading the pseudo-C: in "cc = cmp(g6, g1); g6 = g5; if (g6 < g1)" the condition uses the
 * value of g6 *before* the move (the cc was set by the cmp); it is written out correctly below.
 */
#include "robot.h"

f32  floor_query(struct robot *o, f32 x, f32 z, u16 *wall_angle);  /* 0x70320 (geom.md); returns floor y.
       *wall_angle: the u16 it leaves at fp+0x50, used here as an angle; what floor_query stores there is
       not documented in geom.md */
void F_3f900(f32 x, f32 y, f32 z, f32 s, int kind);  /* 0x3F900; purpose unknown (damage.md) */
u32  rng_next(void);                                 /* 0xF5C98 */
void sound_cmd(u16 code);                            /* 0x2B0F0 */
void fire_weapon_r(struct robot *), fire_weapon_l(struct robot *), fire_weapon_c(struct robot *); /* 0xBFB10/0xBFA20/0xBFC00 */
void F_40118(struct robot *o, s32 angle), F_400a8(struct robot *o, s32 angle); /* unknown */

static s32 clamp_step(s32 d, s32 lim) { return d > lim ? lim : d < -lim ? -lim : d; }

void robot_move(struct robot *o)
{
    struct robot *opp = o->opp;                                    /* r9, 0x3344C */
    u8 *cam;
    s32 d, step;

    /* ================= 0x33448-0x3354C: opponent distance and angle ================= */
    o->opp_x = opp->x;                                             /* 0x33458 */
    o->opp_z = opp->z;                                             /* 0x33464 */
    o->opp_dist  = copro_dist(o->x, opp->x, 0, 0, o->z, opp->z);   /* cmd 31, 0x33468-0x334B8 */
    o->opp_angle = copro_atan2(opp->z - o->z, o->x - opp->x);      /* cmd 10, 0x334BC-0x334F8 */
    o->opp_dy    = o->y - opp->y;                                  /* 0x334FC-0x33508 */
    g_cur_params = o->params;                                      /* 0x3353C */
    o->facing_opp = ((u32)(o->opp_angle - o->yaw + 0x9FF) & 0xFFFF) <= 0x13FE;  /* 0x3350C-0x3354C */
    o->snd_code = 0xFF;                                            /* 0x33554 */

    /* ================= 0x33558-0x33CAC: turning, switch on substate (table 0x33598) ================= */
    if (o->ctrl_kind == 3) goto ko_check;                          /* 0x3355C -> 0x33CB0 */
    cam = (o->ctrl_kind == 0) ? g_cam_player : g_cam_other;        /* 0x33568-0x33574 */
    if ((u32)(s16)o->substate > 13) goto ko_check;                 /* 0x33588 (unsigned compare) */

    switch (o->substate) {
    case 1:                                                        /* 0x335D0 */
        CAM_YAW(cam) = o->disp_yaw;
        o->yaw = o->disp_yaw;
        o->unk_32 = 0; o->twist = 0; o->yaw_ofs_186 = 0; o->move_dir_code = 0; o->substate = 0;
        /* falls into case 0 */
    case 0:                                                        /* 0x335F4 */
        if (action_table[o->action].f1 != 0) {                     /* word 0x33194 + action*16, 0x33600 */
            d = (s16)(o->yaw + o->twist - o->disp_yaw);
            o->disp_yaw += clamp_step(d, 0x300);                   /* 0x33618-0x33658 */
            o->yaw      += o->turn_rate;                           /* 0x33668: the stick turn */
            o->disp_yaw += o->turn_rate;                           /* 0x33678 */
        }
        /* 0x3367C-0x336B4 -> 0x3391C: camera yaw follows yaw */
        CAM_YAW(cam) += clamp_step((s16)(o->yaw - CAM_YAW(cam)), g_cur_params->turn_step_b);
        break;
    case 2:                                                        /* 0x336B8-0x33720 */
        o->twist += clamp_step((s16)(o->opp_angle - (o->yaw + o->twist)), g_cur_params->turn_step_a);
        CAM_YAW(cam) = CAM_YAW(cam) + o->yaw;   /* 0x33718/0x3371C -> 0x33A64: loads cam (g3+0x1A) and yaw,
                                                   adds them. Literal; differs from case 9 (yaw + twist).
                                                   No writer of substate 2 was found (moves.md). */
        break;
    case 3:                                                        /* 0x33724-0x3374C */
        o->yaw += o->twist;
        o->disp_yaw = o->yaw;
        o->yaw_ofs_186 = 0; o->move_dir_code = 0; o->twist = 0; o->unk_32 = 0;
        o->substate = 4;
        /* falls into case 4 */
    case 4:                                                        /* 0x33750-0x337A8 */
        d = (s16)(o->disp_yaw - CAM_YAW(cam));
        if (d > g_cur_params->turn_step_a)       CAM_YAW(cam) = g_cur_params->turn_step_a;   /* stored, not added */
        else if (d < -g_cur_params->turn_step_a) CAM_YAW(cam) = -g_cur_params->turn_step_a;
        else { o->substate = 0;                  CAM_YAW(cam) = d; }                         /* 0x337A0 */
        break;
    case 5:                                                        /* 0x337AC-0x337EC -> 0x3391C */
        CAM_YAW(cam) += clamp_step((s16)(o->opp_angle - CAM_YAW(cam)), g_cur_params->turn_step_b);
        break;
    case 6:                                                        /* 0x337F0-0x33848 */
        o->yaw += clamp_step((s16)(CAM_YAW(cam) - o->yaw), g_cur_params->turn_step_b);
        break;
    case 7:                                                        /* 0x3384C-0x33928 */
        d = (s16)(o->opp_angle - o->yaw);
        if (d > g_cur_params->turn_step_a) {                       /* 0x3386C */
            o->yaw += g_cur_params->turn_step_a;
            o->disp_yaw += g_cur_params->turn_step_a;              /* -> 0x33CAC */
        } else if (d < -g_cur_params->turn_step_a) {               /* 0x33894 */
            o->yaw -= g_cur_params->turn_step_a;
            o->disp_yaw -= g_cur_params->turn_step_a;
        } else {                                                   /* 0x338B8 */
            o->yaw += d;  o->disp_yaw += d;
            d = (s16)(o->yaw - CAM_YAW(cam));
            if (d > g_cur_params->turn_step_b)       step = g_cur_params->turn_step_b;
            else if (d < -g_cur_params->turn_step_b) step = -g_cur_params->turn_step_b;
            else { step = d; o->substate = 0; o->yaw_ofs_186 = 0; o->move_dir_code = 0; o->unk_32 = 0; } /* 0x3390C */
            CAM_YAW(cam) += step;                                  /* 0x3391C */
        }
        break;
    case 8: {                                                      /* 0x3392C-0x339F8 */
        int done = 0;                                              /* g7 */
        d = (s16)(o->opp_angle - o->yaw);
        if (d > 0x200)        o->yaw += 0x200;
        else if (d < -0x200)  o->yaw += -0x200;                    /* 0xFFFFFE00 */
        else                { o->yaw += d; done = 1; }
        o->disp_yaw = o->yaw;  CAM_YAW(cam) = o->yaw;  o->twist = 0;   /* 0x33984-0x33990 */
        if (o->unk_32 > 0x100)        o->unk_32 -= 0x100;
        else if (o->unk_32 < -0x100)  o->unk_32 += 0x100;
        else { o->unk_32 = 0; o->yaw_ofs_186 = 0; done |= 2; o->move_dir_code = 0; }  /* 0x339E0-0x339EC */
        if (done == 3) o->substate = 0;                            /* 0x339F4 */
        break; }
    case 9:                                                        /* 0x339FC-0x33A6C */
        o->twist += clamp_step((s16)(o->opp_angle - (o->yaw + o->twist)), g_cur_params->turn_step_a);
        CAM_YAW(cam) = o->yaw + o->twist;                          /* 0x33A5C-0x33A68 */
        break;
    case 10:                                                       /* 0x33A70-0x33AA0 */
        o->yaw += o->twist;
        o->disp_yaw = o->yaw;  CAM_YAW(cam) = o->yaw;
        o->yaw_ofs_186 = 0; o->move_dir_code = 0; o->unk_32 = 0; o->twist = 0; o->substate = 0;
        break;
    case 11:                                                       /* 0x33AA4-0x33AD0 */
        o->yaw += o->twist;
        o->disp_yaw = o->yaw;
        o->yaw_ofs_186 = 0; o->move_dir_code = 0; o->twist = 0; o->unk_32 = 0;
        o->substate = 12;
        break;
    case 12: {                                                     /* 0x33AD4-0x33BFC */
        s16 a = copro_atan2(o->opp_z - o->z, o->x - o->opp_x);    /* cmd 10, same arguments as opp_angle */
        d = (s16)(a - o->disp_yaw);
        if (d > g_cur_params->turn_step_c) {                       /* 0x33B34 */
            o->disp_yaw += g_cur_params->turn_step_c;
            if (o->flag_19c != 0) o->speed = o->speed * 0.5;       /* 0x33B78: 0x3FE00000:0 */
        } else if (d < -g_cur_params->turn_step_c) {               /* 0x33B5C */
            o->disp_yaw -= g_cur_params->turn_step_c;
            if (o->flag_19c != 0) o->speed = o->speed * 0.5;
        } else {                                                   /* 0x33BA0 */
            if ((((u32)(a - o->disp_yaw) + 0x400) & 0xFFFF) > 0x800 && o->flag_19c != 0)
                o->speed = o->speed * 0.75;                        /* 0x33BC0: 0x3FE80000:0 */
            o->disp_yaw += d;
            o->substate = 0;                                       /* 0x33BF0 */
        }
        o->yaw = o->disp_yaw;                                      /* 0x33BF8 */
        break; }
    case 13: {                                                     /* 0x33C00-0x33CAC */
        s16 a;
        o->yaw_ofs_186 = 0; o->move_dir_code = 0; o->twist = 0; o->unk_32 = 0;
        a = copro_atan2(o->opp_z - o->z, o->x - o->opp_x);
        o->yaw += clamp_step((s16)(a - o->yaw), g_cur_params->turn_step_b);
        CAM_YAW(cam) = o->yaw;
        o->disp_yaw = o->yaw;                                      /* 0x33CAC */
        break; }
    }

ko_check:
    /* ================= 0x33CB0-0x33EAC: after a KO (status == 2). SUMMARY ================= */
    if (o->status == 2) {
        struct { f32 dx, dy, dz; } *rec;   /* 12-byte records at 0x2BE45C8 (what they hold: unknown) */
        u16 c = o->ko_count;
        if ((c & 3) == 0 && c <= 0x3B) {                           /* 0x33CB8-0x33D44 */
            rec = (void *)(0x2BE45C8 + (c >> 2) * 12);
            F_3f900(rec.dx + o->x, rec.dy + o->y, rec.dz + o->z, 0.7f /*0x3F333333*/, 1);
            if ((rng_next() & 31) == 0) sound_cmd(0x1105);
        } else if ((c & 5) == 0 && c <= 0x59) {                    /* 0x33D48-0x33DD4 */
            rec = (void *)(0x2BE45C8 + (c >> 3) * 12);
            F_3f900(rec.dx + o->x, rec.dy + o->y, rec.dz + o->z, 1.9f /*0x3FF33333*/, 0);
            if ((rng_next() & 0x3F) == 0) sound_cmd(0x1106);
        }
        o->ko_count += 1;                                          /* 0x33DE0 */
        if (o->ko_count > 0x3B && (o->ko_count & 15) == 0) {       /* 0x33DE4-0x33E98 */
            rec = (void *)(0x2BE45C8 + (o->ko_count >> 4) * 12);   /* count re-read after the increment */
            F_3f900(2*rec.dx + o->x, 2*rec.dy + o->y, rec.dz + o->z, 2.9f /*0x4039999A*/, 2);
            if ((rng_next() & 0x7F) == 0) sound_cmd(0x1121);
        }
        if (o->ko_count == 0x4B) o->status = 3;                    /* 0x33EAC */
    }
    /* What 0x3F900 draws or spawns and what the record table holds: unknown. */

    /* ================= 0x33EB0-0x34584: hit application. SUMMARY (docs/sections/damage.md) =================
       Skipped entirely when ctrl_kind == 3 or status != 0 (0x33EB4, 0x33EBC).
       0x33EC0-0x33EF0  unk_1da: 0xFF when ctrl_kind == 0 and opp->dmg_frame != 0, else -1/frame to 0.
       0x33EF4-0x33F14  status 2/3 or hit_ignore != 0 -> hit_dmg_in = 0 (0x3451C); dmg_frame = 0 (0x33F04);
                        no incoming damage -> 0x34520.
       0x33F18-0x33FCC  scale by fight time g_fight_t and g_dmg_scale (bands t <= 0x59F, <= 0xB3F, else).
       0x33FD0          hit_ignore = 2.
       0x33FD4-0x34034  action modifiers (hit_kind 16 + action 11: param 0x63C %; not 16 + action 14: 0x640 %).
       0x34038-0x340BC  machine 8 multiplier by 0x503AC0.   0x340C0-0x340D8  cap at 0x503AB8.
       0x340DC-0x34108  absorber obj+0x192.   0x3410C  dmg_frame = d.
       0x34110-0x343AC  reaction table (actions 18, 19, 26; hit_accum; move_dir = hit_angle; params 0x648..0x66C).
       0x343B0-0x34468  hit_level thresholds (max/3, max/5).   0x34470  health -= d.
       0x34474-0x344A4  player and d > health_max/4: sound 0x1311.
       0x344A8-0x3450C  0x503A7C != 0 ... call 0x3F900 with +0x3E..+0x46.   0x34514  hit_46 = -1.
       0x34520-0x34548  every frame that enters this block (not with ctrl_kind 3 or status != 0):
                        hit_ignore -1 if != 0; hit_accum -1 if > 0.
       0x3454C-0x34584  KO: health <= 0 and status not 2/3 -> status = 2, health = 0, action = 41,
                        shot_state = anim_frame = ko_count = 0. */

    /* ================= 0x34588-0x346A4: aim_3a ================= */
    if (g_mode == 4 && g_game_state == 12) {                       /* 0x34590-0x3459C */
        o->aim_3a = 0;  o->unk_38 = 0;                             /* 0x345A0-0x345A4 */
    } else {
        if (o->yaw_ofs_186 > 0x2000 && o->yaw_ofs_186 <= 0x5FFF)   /* 0x345AC-0x345CC (s16 compares) */
            o->aim_3a = o->opp_angle - o->disp_yaw - o->unk_36 - 0x8000;
        else
            o->aim_3a = o->opp_angle - o->disp_yaw - o->unk_36;    /* 0x345F0-0x34604 */
        if (o->aim_3a > 0x3000)        o->aim_3a = 0x3000;         /* 0x3460C-0x34620 (3<<28 = 0x3000<<16) */
        else if (o->aim_3a < -0x3000)  o->aim_3a = -0x3000;        /* 0xFFFFD000 */
        if ((double)o->pt14[1] + 10.0 < opp->pt14[1]) {            /* 0x34644-0x34668: obj+0x18 vs opp+0x18 */
            if (o->unk_38 <= 0x17FF) o->aim_3a += 0x400;           /* 0x3466C-0x34688 */
        } else {
            if (o->unk_38 > 0) o->aim_3a -= 0x400;                 /* 0x3468C-0x346A4 */
        }
    }

    /* ================= 0x346A8-0x34748: per-frame clears, copro set-up, action dispatch ================= */
    o->fire_c = 0;  o->fire_r = 0;  o->fire_l = 0;                 /* 0x346A8-0x346B0 */
    o->unk_1b4 = 0; o->unk_1af = 0; o->flag_19c = 0;               /* 0x346B4-0x346BC */
    COPRO = 5;  COPRO = 18;  COPRO = *(u32*)&o->x;  COPRO = *(u32*)&o->y;  COPRO = *(u32*)&o->z;  /* 0x346C4-0x346F8 */
    COPRO = 42; COPRO = *(u32*)&o->scale_ac;                       /* 0x34704-0x3470C (geom.md: cmd 0x2A) */
    o->speed = 0;                                                  /* 0x34714 */
    if (!(o->action & 0x8000) && o->action <= 42)                  /* 0x3471C, 0x3472C (42 = 11 + 31) */
        action_table[o->action].handler(o);                        /* 0x3473C-0x34748: word 0x33190 + action*16 */

    /* ================= 0x3474C-0x34854: player camera words ================= */
    if (o->ctrl_kind == 0) {
        if (o->action == 20 || o->action == 19 || o->action == 21) {       /* 0x34754-0x34768 */
            if (g_cam_roll_bac > 0)       g_cam_roll_bac -= 0x100;
            else if (g_cam_roll_bac < 0)  g_cam_roll_bac += 0x100;
        } else if (o->turn_rate > 0) {                                     /* 0x3476C */
            if (!(g_cam_roll_bac > 0x5FF))  g_cam_roll_bac += 0x100;       /* 0x34778-0x34788 */
        } else if (o->turn_rate & 0x8000) {                                /* 0x3478C */
            if (!(g_cam_roll_bac < -0x5FF)) g_cam_roll_bac -= 0x100;       /* 0x34794-0x347B8 */
        } else {                                                           /* 0x347BC-0x347E0 */
            if (g_cam_roll_bac > 0)       g_cam_roll_bac -= 0x100;
            else if (g_cam_roll_bac < 0)  g_cam_roll_bac += 0x100;
        }
        if (o->anim_frame == 4 && o->action == 18)      g_cam_bd8 = 36;    /* 0x3481C-0x34838 */
        else if (o->anim_frame == 8 && o->action == 19) g_cam_bd8 = 48;    /* 0x3483C-0x34854 */
    }

    /* ================= 0x34858-0x34870: per-machine per-frame routine ================= */
    if (g_cur_params->fn_frame_434) g_cur_params->fn_frame_434(o);       /* param 0x434 */

    /* ================= 0x34874-0x349A0: effect calls (purpose unknown) ================= */
    {
        u32 s = *(u32 *)0x5770F0;                                  /* meaning unknown */
        if (s - 3 <= 1 || s == 7) {                                /* 0x34880 (unsigned), 0x34884 */
            if (o->unk_198 == 24 || o->unk_198 == -24)
                F_40118(o, o->yaw + 0x8000 + o->twist);            /* 0x348A4-0x348C8 */
        } else {
            if (o->unk_198 == 24 || o->unk_198 == -24)
                F_400a8(o, o->yaw + 0x8000 + o->twist);            /* 0x348EC-0x34910 */
        }
        if (o->unk_198 > 0)           o->unk_198 -= 1;             /* 0x34914-0x3493C */
        else if (o->unk_198 & 0x8000) o->unk_198 += 1;
        if (o->unk_1af == 3 && (g_frame_5024E8 & 3) == 0)        F_40118(o, o->yaw);              /* 0x34940-0x34968 */
        else if (o->unk_1af == 4 && (g_frame_5024E8 & 3) == 0)   F_40118(o, o->move_dir + 0x8000); /* 0x34970-0x349A0 */
    }

    /* ================= 0x349A4-0x35920: matrices, animation pose, parts. SUMMARY =================
       Copro matrix chain from yaw, d_strafe/d_fwd, twist, unk_36, aim_3a/unk_38 (only when param 0x484 != 0,
       0x34D4C) and the tables at 0x562430.. (geom.md "0x33440 itself"); pose from g_anim_rec_a/frame_a via
       0x8E970 and g_anim_rec_b/frame_b via 0x8EBF0 (0x34A3C-0x34C68), with arguments params_side+0x10 / +0x8,
       sub78, &part_b0 words (+0xDA / +0xB6) and unk_1aa; the 4th argument is (g_frame_5024E8 & 1) instead of 1
       when g_link_role != 2 and hit_ignore > 2 (0x34A68, 0x34BE8).
       0x34D9C-0x34EC4: four words from the params_side+0 record to 0x804000.. (with 0x101 to 0x800010);
       skipped on frames with (g_frame_5024E8 & 1) == 0 while g_link_role != 2 and hit_ignore > 2.
       Written out because it is short:                                                                 */
    COPRO = 6;                                                     /* 0x34ED4 */
    if (g_cur_params->fn_frame_438) {                              /* 0x34EC8-0x34F00: param 0x438 */
        COPRO = 5;  g_cur_params->fn_frame_438(o);  COPRO = 6;
    }
    if (o->dash_snd_on == 0) {                                     /* 0x34F04-0x34F54 */
        if (o->action == 31 || o->action == 34) {
            sound_cmd(o->side ? g_cur_params->snd_dash_on_1 : g_cur_params->snd_dash_on);   /* 0x4A0 / 0x498 */
            o->dash_snd_on = 1;
        }
    } else if (o->action != 31 && o->action != 34) {               /* 0x34F58-0x34FA0 */
        sound_cmd(o->side ? g_cur_params->snd_dash_off_1 : g_cur_params->snd_dash_off);     /* 0x4A4 / 0x49C */
        o->dash_snd_on = 0;
    }
    /* 0x34FA4-0x35470: further chain/part submission, skipped (-> 0x35470) on frames with
       (g_frame_5024E8 & 1) == 0 while g_link_role != 2 and hit_ignore > 2. 0x35474-0x35918: rebuild without the
       camera and read back with cmd 0x20: pt14 (0x355AC-0x355DC), pt158 (0x357E8..), pt164 (0x358F4-0x35910).
       What the visible effect of the skipped frames is was not viewed. */

    /* ================= 0x3591C-0x35A10: weapons ================= */
    if (o->ctrl_kind != 3) {                                       /* 0x35920 */
        if (!(o->ready_r & 1) && o->fire_r == 1) o->fire_r = 0;    /* 0x35924-0x35934 */
        if (!(o->ready_l & 1) && o->fire_l == 1) o->fire_l = 0;    /* 0x35938-0x35948 */
        if (!(o->ready_c & 1) && o->fire_c == 1) o->fire_c = 0;    /* 0x3594C-0x3595C */
        if (g_cur_params->fn_weapon_gauges) g_cur_params->fn_weapon_gauges(o);   /* 0x35960-0x35978, param 0x444 */
        if (opp->machine == 8 || opp->machine == 9) {              /* 0x3597C-0x35988: r9 = obj->opp */
            o->ready_r &= 0xFD;  o->ready_l &= 0xFD;  o->ready_c &= 0xFD;        /* 0x3598C-0x359B0 */
        }
        if (o->fire_r) {                                           /* 0x359B4-0x359F0 */
            o->snd_code = o->side ? g_cur_params->snd_fire_r[1] : g_cur_params->snd_fire_r[0];  /* 0x48C / 0x488 */
            sound_cmd(o->snd_code);
            fire_weapon_r(o);
        }
        if (o->fire_l) fire_weapon_l(o);                           /* 0x35A00 */
        if (o->fire_c) fire_weapon_c(o);                           /* 0x35A10 */
    }

    /* ================= 0x35A14-0x35B24: second point. SUMMARY =================
       cmd 47 chain with the 0x56243C.. table, result to pt20[0..2] (0x35AD0-0x35AEC), then
       o->f54 = pt20[1] - y + 3.0 (0x35AF0-0x35B1C: 0x40080000:0 = 3.0). */

    /* ================= 0x35B28-0x364D8: hit-effect parts. SUMMARY =================
       Only when status != 1 and hit_level >= 0 and hit_level < *(s32*)(params_side + 0x34) (0x35B28-0x35B54):
       12-byte record = *(params_side + 0x30) + hit_level*12 (0x35B58-0x35B80); for ctrl_kind != 0 hit_level is
       then set to -1 (0x35B8C); switch on record word 0 + 2 (table 0x35BA8, 5 cases, 0x35B98) that sets one of
       the part words (+0xDA/+0xB6/+0xB0 + index*2) to 1, sends a chain and calls 0x40228 / 0x3FAE0 / 0x3FB80
       (0x36474-0x364D8). What it shows: unknown. */

    /* ================= 0x364DC-0x36900: velocity ================= */
    COPRO = 6;                                                     /* 0x364E0 */
    if (o->ctrl_kind == 3) return;                                 /* 0x364EC -> 0x37088 */
    o->disp_yaw = 2 * o->yaw_ofs_186 + o->yaw;                     /* 0x364F0-0x36500 */

    if (o->flag_19c != 0) {                                        /* 0x36504-0x36598 */
        if (o->speed > o->opp_dist) o->speed = o->opp_dist;        /* 0x36518 */
        o->vx += copro_sin(o->yaw, -o->speed);                     /* cmd 29 */
        o->vz += copro_cos(o->yaw, o->speed);                      /* cmd 30 -> 0x367FC */
    } else if (o->action == 19 || o->action == 20) {               /* 0x3659C-0x36620 */
        o->vx += copro_sin(o->move_dir, -o->speed);
        o->vz += copro_cos(o->move_dir, o->speed);
    } else if (o->action == 31 || o->action == 34) {               /* 0x36624-0x366AC */
        o->vx += copro_sin(o->move_dir, -o->speed);
        o->vz += copro_cos(o->move_dir, o->speed);
    } else {                                                       /* 0x366B0-0x367F8: stick movement */
        if (o->opp_dist < 70.0)                                    /* 0x40518000:0 */
            o->speed = (f32)((o->opp_dist + 130.0) * o->speed / 200.0);   /* 0x40604000:0 = 130, 0x40690000:0 = 200 */
        o->vx += o->speed * -(copro_sin(o->yaw, o->fwd_cmd) + copro_cos(o->yaw, o->strafe_cmd));   /* 0x3670C-0x36798 */
        o->vz += o->speed *  (copro_cos(o->yaw, o->fwd_cmd) - copro_sin(o->yaw, o->strafe_cmd));   /* 0x3679C-0x36804 */
    }
    if (o->action == 18) {                                         /* 0x36808-0x36868 */
        o->vx += copro_sin(o->move_dir, -g_cur_params->push_act18);    /* param 0x670 */
        o->vz += copro_cos(o->move_dir,  g_cur_params->push_act18);
    } else if (o->action == 11 && o->hit_ignore != 0) {            /* 0x3686C-0x36900 */
        o->vx += copro_sin(o->move_dir, -g_cur_params->push_act11);    /* param 0x678 */
        o->vz += copro_cos(o->move_dir,  g_cur_params->push_act11);
    }

    /* ================= 0x36904-0x3708C: integration and floor tests ================= */
    {
        f32 vmag = copro_dist(0, o->vx, 0, 0, 0, o->vz);          /* r4: cmd 31, 0x36904-0x36950 */
        s16 vang = copro_atan2(o->vz, -o->vx);                     /* r5: cmd 10, 0x36958-0x3697C */
        u16 wall;                                                  /* fp+0x50 */
        f32 rise;
        int keep_y;   /* actions whose y is not snapped to the floor: 22..28, 37, 35, 19, 29 */
#define NO_SNAP(a) (((a) > 21 && (a) <= 28) || (a) == 37 || (a) == 35 || (a) == 19 || (a) == 29)

        o->floor_y = floor_query(o, o->x + o->vx, o->z + o->vz, &wall);    /* 0x36984-0x369A8 */

        if (o->floor_y >= 1000.0) goto wall_slide;                 /* 0x369C4: 0x408F4000:0 = 1000.0.
             (floor_height 0x70230 returns 99999.0 outside the map, geom.md; not checked for floor_query) */
        rise = o->floor_y - o->y;
        if (rise < -5.0) goto drop;                                /* 0x369E8: 0xC0140000:0 = -5.0 */
        if (rise > 4.0)  goto wall_slide_near;                     /* 0x36A54: 0x40100000:0 = 4.0 */
        /* -5.0 <= rise <= 4.0: walk on the floor, 0x36CF0-0x36D68 */
        o->x += o->vx;  o->z += o->vz;
        if (!NO_SNAP(o->action)) o->y = o->floor_y;                /* 0x36D5C-0x36D60 */
        return;

    wall_slide_near:   /* 0x36A58-0x36C04 (floor found, rise > 4.0) */
    wall_slide:        /* 0x36D6C-0x36F50 (floor >= 1000.0); same code except where noted */
        {
            s16 diff = vang - wall;                                /* g6 */
            u16 a = (diff & 0x8000) ? wall - 0x4010 : wall + 0x4010;   /* chkbit 15 / bno, 0x36A60-0x36A78 */
            o->vx = copro_sin(a, -vmag);                           /* cmd 29, 0x36A80-0x36AB4 */
            o->vz = copro_cos(a,  vmag);                           /* cmd 30, 0x36AB8-0x36ADC */
            if (o->action == 31) {                                 /* 0x36AE0 */
                s16 ad = diff < 0 ? -diff : diff;
                if (ad <= 0xFFF &&
                    (o->phase_17e == 0 || (o->phase_17e > 0 && o->sel_174 == 0))) {   /* 0x36B00-0x36B18 */
                    o->action = 32;                                /* 0x36B20 (32 = 1 + 31) */
                    if (o->substate == 9) o->substate = 10;        /* 0x36B30 */
                    o->anim_frame = 0;                             /* 0x36E48 */
                    return;
                }
            }
            if (o->machine == 0 && o->action == 27) {              /* 0x36B38-0x36B50 / 0x36E54-0x36E68 */
                o->action = 28;
                o->shot_state = 0; o->anim_frame = 0; o->phase_17c = 0; o->phase_17e = 0; o->vy = 0;  /* 0x36E6C-0x36E7C */
                return;
            }
            o->floor_y = floor_query(o, o->x + o->vx, o->z + o->vz, &wall);   /* 0x36B74 / 0x36EA8 */
            rise = o->floor_y - o->y;
            if (rise > 4.0) {                                      /* 0x36B9C / 0x36ED0: blocked again */
                if (o->action == 31) {
                    o->action = 32;
                    if (o->substate == 9) o->substate = 10;
                    o->anim_frame = 0;
                } else if (o->machine == 0 && o->action == 27) {
                    o->action = 28;
                    o->shot_state = 0; o->anim_frame = 0; o->phase_17c = 0; o->phase_17e = 0; o->vy = 0;
                }
                o->vz = 0;  o->vx = 0;                             /* 0x36BF4-0x36BFC / 0x36F28-0x36F30 */
                /* only on the floor >= 1000.0 path: */
                /* o->floor_y = floor_query(o, o->x, o->z, &wall);    0x36F34-0x36F48 */
                return;
            }
            if (rise < -5.0) goto drop;                            /* 0x36C18 / 0x36F64 */
            o->x += o->vx;  o->z += o->vz;                         /* 0x36C74-0x36C90 / 0x37014-0x37030 */
            if (!NO_SNAP(o->action)) o->y = o->floor_y;            /* 0x36CE4 / 0x37084 */
            return;
        }

    drop:   /* 0x369EC-0x36A40, 0x36C1C-0x36C70, 0x36F68-0x37010: floor more than 5.0 below */
        if (!NO_SNAP(o->action)) {
            if (o->action == 18) { o->phase_17c = 1; o->hit_ignore = 2; }   /* 0x36FBC-0x36FC8 */
            else                 { o->phase_17c = 0; }                      /* 0x36FD0 */
            o->action = 28;                                        /* 0x36FD8 */
            o->shot_state = 0; o->anim_frame = 0; o->phase_17e = 0; o->vy = 0;  /* 0x36FDC-0x36FE8 */
        }
        o->x += o->vx;  o->z += o->vz;                             /* 0x36FEC-0x37008; y not changed */
        return;
#undef NO_SNAP
    }
}
/* Observation from the code above (not a measured claim): every action outside NO_SNAP that moves onto a floor
   more than 5.0 below is switched to action 28 (0x36FD8); moves.md measured 28 only after action 27. */
