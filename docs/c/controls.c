/* Verified by an independent check: 95 claims re-checked (every branch, constant, field and param offset against
 * pseudoc 0x25C50-0x27584, the ROM words 0x3C80/0x3CB0/0x3CA0-0x3CD8, and the move-class compare tree evaluated
 * for all 81 stick-code pairs); changed: the note on the inward/outward paths (the move-class tree and the dash-latch
 * code after 0x26E70 still run on those frames), the caller note (0x25C50 only when 0x503A60 != 0). */
/*
 * controls.c - robot_controls_player, 0x25C50-0x27584 (called by robot_input 0x37E10 for every robot when
 * 0x503A60 != 0; robot_controls_alt 0x25BA8 is called instead when it is 0, 0x37E10-0x37E38).
 *
 * Annotated C derived instruction by instruction from `python tools/pseudoc.py work/prog.bin 25c50`
 * (work/scratch/cdec/25C50.txt). Documentation form, not compiled. Every block cites its address range.
 * Branch conditions and constants are the code's; "s16(x)" = (x << 16) >> 16 as the code does.
 * Where the purpose of a value is not established it is marked unknown.
 *
 * Register use: r15/r14 hold obj+0xEC ("fp+0x140"), so r15+N is obj+0xEC+N:
 *   +0x1C obj+0x108 sticks, +0x16 obj+0x102, +0x28 obj+0x114, +0x38 obj+0x124, +0x4A obj+0x136,
 *   +0x4C obj+0x138 ... +0x57 obj+0x143 (structure in robot.h).
 */
#include "robot.h"
#include <math.h>   /* fabs stands for the cpysre at 0x26D54 */

void cpu_ai_frame(struct robot *o);        /* 0x73840 (cpuai.md) */
void cpu_button_timers(struct robot *o);   /* 0x73AD0 (cpuai.md) */
void F_44fc0(struct robot *o);             /* unknown (state 12, kinds 0/1) */
u16  F_88e38(struct robot *o);             /* unknown (state 20, kind 0), returns new sticks */
u16  F_88e88(struct robot *o);             /* unknown (state 20, kind 1) */
void F_d6698(struct robot *o);             /* unknown (kind 5) */

static const u16 stick_code_l[16] = { /* 0x3C80 (notes.md "Stick direction code") */
    0xFF, 4, 0, 0xFF, 6, 5, 7, 0xFF, 2, 3, 1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
/* 0x3CB0 holds the same values for the right stick; shift counts are the words 0x3CA0 = 12 and 0x3CD0 = 20 */

#define K 1.4142135623730951   /* 0x3FF6A09E6665983E (0x26364) */

/* decay helper as coded: c -= step; then either "bit 15 set -> 0" (floor 0) or "s16(c) < floor -> 0" */
#define DECAY_FLOOR0(c, step)   do { (c) -= (step); if ((u16)(c) & 0x8000) (c) = 0; } while (0)
#define DECAY_BELOW(c, step, f) do { (c) -= (step); if ((s16)(c) < (f)) (c) = 0; } while (0)

/* counter of the held direction d (0x25FB4-0x26034 left, 0x26134-0x261B4 right) */
static void hold_up(struct robot *o, s16 *c, int d)
{
    if ((s16)*c > 0x5FF)            *c = 0x600;                     /* 0x25FC0: > 0x5FF0000 after <<16 */
    else if ((s16)*c > 0x400)       *c += 1;                        /* 0x25FEC: 1<<26 = 0x400<<16 */
    else                            *c += o->params->hold_inc[d];   /* param 0x4A8 + d*4 */
}

/* peak-hold of a change, 0x267C0-0x26878 (same code for +0xFE at 0x2687C and +0x100 at 0x26938) */
static void peak_hold(s16 *v, f32 old_minus_new)
{
    s32 n = (s32)((double)old_minus_new * 4096.0);      /* 0x40B00000:0 = 4096.0, cvtzri (truncate) */
    if (n > 0 && *v < n)        *v = n;
    else if (n < 0 && *v > n)   *v = n;
    else if (*v > 0x100)        *v -= 0x100;            /* 1<<24 = 0x100<<16 */
    else if (*v < -0x100)       *v += 0x100;            /* 0xFFFFFF00 */
    else                        *v = 0;
}

void robot_controls_player(struct robot *o)             /* g0 = o */
{
    struct robot_params *p;
    int i, l, r;
    f32 strafe, fwd;          /* r5, r4 */
    float turn;               /* g13 */
    s16 rel;                  /* g6: opp_angle - yaw */

    /* ---- 0x25C5C-0x25C90: inputs ---- */
    o->in_pressed  = g_in_pressed;                     /* 0x25C68 */
    o->in_new      = g_in_new;                         /* 0x25C7C */
    o->prev_sticks = o->sticks;                        /* 0x25C90 */

    /* ---- 0x25C8C-0x25D6C: where the stick codes come from ---- */
    if (g_game_state == 12) {                          /* 0x25C94 */
        if (o->ctrl_kind == 0 || o->ctrl_kind == 1)
            F_44fc0(o);                                /* 0x25CA8 */
    } else if (g_game_state == 20) {                   /* 0x25CB0 */
        if (o->ctrl_kind == 0)       o->sticks = F_88e38(o);   /* 0x25CBC */
        else if (o->ctrl_kind == 1)  o->sticks = F_88e88(o);   /* 0x25CD4 */
    } else if (o->ctrl_kind == 1) {
        cpu_ai_frame(o);                               /* 0x25CEC */
    } else if (o->ctrl_kind == 5) {
        F_d6698(o);                                    /* 0x25CFC */
    } else if (o->ctrl_kind == 6) {                    /* 0x25D08 */
        o->sticks = 0xFFFF;
        o->in_pressed = 0;
        o->in_new = 0;
    } else {                                           /* 0x25D28-0x25D6C: player and other kinds */
        o->sticks = (stick_code_l[(o->in_pressed >> 12) & 15] << 8)
                  |  stick_code_l[(o->in_pressed >> 20) & 15];   /* right uses table 0x3CB0 (same values) */
    }

    p = o->params;                                     /* 0x25D74 */
    /* g2 = p->hold_floor (0x25D7C), g3 = &p->hold_decay (0x25D90), g13 = &p->hold_decay2 (0x25D98) */

    /* ---- 0x25D9C-0x25F30: both levers inward (L right + R left) ---- */
    if (o->sticks == 0x602) {
        if (o->inward_t > 1)                o->inward_t -= 1;      /* 0x25DB8 */
        else if (o->inward_t == 0)          o->inward_t = 0xFF;    /* 0x25DD0 (1 stays 1) */
        o->outward_t = 0;                                          /* 0x25DE0 */
        for (i = 0; i <= 7; i++) {                                 /* 0x25DE4-0x25E50 */
            DECAY_FLOOR0(o->hold_l[i], p->hold_decay[i]);
            DECAY_FLOOR0(o->hold_r[i], p->hold_decay[i]);
        }
        o->move_class = 0xFF;                                      /* 0x25F2C */
        goto timers;                                               /* 0x25F30 -> 0x26E70 */
    }
    /* ---- 0x25E58-0x25F30: both levers outward (L left + R right) ---- */
    if ((o->sticks & 0xFFFF) == 0x206) {
        if (o->outward_t > 1)               o->outward_t -= 1;     /* 0x25E84 */
        else if (o->outward_t == 0) {       o->outward_t = 0xFF;   /* 0x25E9C */
                                            o->stick_heading = 0; }/* 0x25EA0 */
        o->inward_t = 0;                                           /* 0x25EB0 */
        for (i = 0; i <= 7; i++) {                                 /* 0x25EB4-0x25F20 */
            DECAY_FLOOR0(o->hold_l[i], p->hold_decay[i]);
            DECAY_FLOOR0(o->hold_r[i], p->hold_decay[i]);
        }
        o->move_class = 0xFF;                                      /* 0x25F2C */
        goto timers;
    }
    /* Note: these two paths skip 0x25F34-0x26E6C: hold-counter update, commands, turn rate, stick heading and
       the 0xFF resets of stick_heading/move_class/dash_latch at 0x26D6C-0x26D74. Everything from 0x26E70 on
       (stick-unchanged counters, button timers, the move-class tree 0x272B8 and the dash latch 0x274D4) still
       runs; sticks 0x602/0x206 match no move-class case, so move_class stays 0xFF from 0x25F2C. */

    /* ---- 0x25F34-0x26260: hold counters ---- */
    o->outward_t = 0;  o->inward_t = 0;                            /* 0x25F38, 0x25F3C */
    l = (o->sticks >> 8) & 0xFF;                                   /* g0 */
    r = o->sticks & 0xFF;                                          /* g1 */
    if (l != 0xFF) {                                               /* 0x25F64 */
        for (i = 0; i <= 7; i++) if (i != l) DECAY_FLOOR0(o->hold_l[i], p->hold_decay[i]);   /* 0x25F70 */
        hold_up(o, &o->hold_l[l], l);                                                       /* 0x25FB4 */
        for (i = 0; i <= 7; i++) if (i != l) DECAY_BELOW(o->hold_l[i], p->hold_decay2[i], p->hold_floor); /* 0x26040 */
    } else {
        for (i = 0; i <= 7; i++) DECAY_BELOW(o->hold_l[i], p->hold_decay[i], p->hold_floor);  /* 0x26090-0x260DC */
    }
    if (r != 0xFF) {                                               /* 0x260E4 */
        for (i = 0; i <= 7; i++) if (i != r) DECAY_FLOOR0(o->hold_r[i], p->hold_decay[i]);   /* 0x260F0 */
        hold_up(o, &o->hold_r[r], r);                                                       /* 0x26134 */
        for (i = 0; i <= 7; i++) if (i != r) DECAY_BELOW(o->hold_r[i], p->hold_decay2[i], p->hold_floor); /* 0x261C0 */
    } else {
        for (i = 0; i <= 7; i++) DECAY_BELOW(o->hold_r[i], p->hold_decay[i], p->hold_floor);  /* 0x26210-0x2625C */
    }

    /* ---- 0x26260-0x2664C: stick vectors from the counters (double precision; c = s16 counter) ----
       direction codes: 0 up, 1 up-left, 2 left, 3 down-left, 4 down, 5 down-right, 6 right, 7 up-right */
    {
        s16 *L = o->hold_l, *R = o->hold_r;
        double yl = 2*L[0] + K*L[1] - K*L[3] - 2*L[4] - K*L[5] + K*L[7];  /* g6 -> g11 (float) */
        double yr = 2*R[0] + K*R[1] - K*R[3] - 2*R[4] - K*R[5] + K*R[7];  /* g4 -> g10 (float) */
        double xl = -K*L[1] - 2*L[2] - K*L[3] + K*L[5] + 2*L[6] + K*L[7]; /* g6 at 0x26630 */
        double xr = -K*R[1] - 2*R[2] - K*R[3] + K*R[5] + 2*R[6] + K*R[7]; /* g0 at 0x26634 */
        /* turn input, 0x26578-0x266C4 */
        turn = (float)(((float)yr - (float)yl) / 6144.0);          /* 0x40B80000:0 = 6144.0 */
        if (turn > 1.0)        turn = 1.0f;                        /* 0x2664C */
        else if (turn < -1.0)  turn = -1.0f;                       /* 0x2666C (0xBFF00000:0 = -1.0) */
        if (turn > 0.05)       turn = turn * turn;                 /* 0x3FA999999999999A = 0.05 */
        else if (turn < -0.05) turn = -turn * turn;                /* 0x266B4 */
        else                   turn = 0;                           /* 0x266C0 */
        /* commands, 0x266C4-0x266EC */
        strafe = (f32)(-((float)xr + (float)xl) / 5120.0);         /* 0x40B40000:0 = 5120.0 */
        fwd    = (f32)(((float)yr + (float)yl) / 5120.0);
    }

    /* ---- 0x266F0-0x267BC: scale down near the opponent ---- */
    if (o->opp_dist < 70.0) {                                      /* 0x40518000:0 = 70.0 */
        strafe *= 0.7;  fwd *= 0.7;                                /* 0x3FE6666666666666 */
    } else if (o->opp_dist < 100.0) {                              /* 0x40590000:0 = 100.0 */
        strafe *= 0.7 + (o->opp_dist - 70.0) / 100.0;
        fwd    *= 0.7 + (o->opp_dist - 70.0) / 100.0;
    }

    /* ---- 0x267C0-0x26A7C: change detectors (old command still in the object) ---- */
    peak_hold(&o->d_strafe, o->strafe_cmd - strafe);               /* 0x267C0-0x26878 */
    peak_hold(&o->d_fwd,    o->fwd_cmd - fwd);                     /* 0x2687C-0x26934 */
    peak_hold(&o->d_mag,    copro_dist(o->strafe_cmd, 0, 0, 0, o->fwd_cmd, 0)
                          - copro_dist(strafe, 0, 0, 0, fwd, 0));  /* 0x26938-0x26A7C, cmd 31 twice */

    o->strafe_cmd = strafe;                                        /* 0x26A88 */
    o->fwd_cmd    = fwd;                                           /* 0x26A8C */
    o->turn_sign  = 0;                                             /* 0x26A90 */
    rel = o->opp_angle - o->yaw;                                   /* 0x26A94-0x26AFC */

    /* ---- 0x26A9C-0x26D3C: turn rate. "front" = ((rel + 0x17FF) & 0xFFFF) <= 0x2FFE ---- */
#define FRONT ((((u32)rel + 0x17FF) & 0xFFFF) <= 0x2FFE)
    {
        s32 f;
        int turbo = (o->lturbo_t != 0 || o->rturbo_t != 0);       /* +0x142 / +0x143 */
        if (copro_dist(strafe, 0, 0, 0, fwd, 0) < 0.1) {           /* 0x26AF8: 0x3FB999999999999A */
            /* no move command */
            if (turbo) f = o->lock_a0 ? p->turn_rate[5] /*0x520*/ : FRONT ? p->turn_rate[4] /*0x51C*/ : p->turn_rate[3] /*0x518*/;
            else       f = o->lock_a0 ? p->turn_rate[2] /*0x514*/ : FRONT ? p->turn_rate[1] /*0x510*/ : p->turn_rate[0] /*0x50C*/;
            o->turn_rate = (s16)(s32)(turn * (float)(s16)f);       /* 0x26B90-0x26C04, truncate */
            if (o->turn_rate > 0)              o->turn_sign = 1;   /* 0x26C1C */
            else if (o->turn_rate & 0x8000)    o->turn_sign = -1;  /* 0x26C34 */
        } else {                                                   /* 0x26C3C: moving: the two sets swap */
            if (turbo) f = o->lock_a0 ? p->turn_rate[2] /*0x514*/ : FRONT ? p->turn_rate[1] /*0x510*/ : p->turn_rate[0] /*0x50C*/;
            else       f = o->lock_a0 ? p->turn_rate[5] /*0x520*/ : FRONT ? p->turn_rate[4] /*0x51C*/ : p->turn_rate[3] /*0x518*/;
            o->turn_rate = (s16)(s32)(turn * (float)(s16)f);       /* 0x26CC8-0x26D3C */
        }
    }
#undef FRONT

    /* ---- 0x26D40-0x26E6C: stick heading ---- */
    o->stick_heading = (s16)0x8000;                                /* 0x26D6C */
    o->move_class    = 0xFF;                                       /* 0x26D70 */
    o->dash_latch    = 0xFF;                                       /* 0x26D74 */
    if (fabs(turn) > 0.2) {                                        /* 0x26D78: 0x3FC999999999999A, cpysre = |turn| */
        u32 h = ((u16)copro_atan2(fwd, strafe)) >> 1;              /* cmd 10 (fwd, strafe), (a<<16)>>u17 */
        if      (((h + 0xEFFF) & 0xFFFF) <= 0x0FFF) o->stick_heading = 0x2000;   /* 0x26DC0 */
        else if (((h + 0xDFFF) & 0xFFFF) <= 0x3FFE) o->stick_heading = 0x4000;   /* 0x26DE8 */
        else if (((h + 0xA000) & 0xFFFF) <= 0x0FFF) o->stick_heading = 0x6000;   /* 0x26E08 */
        else                                        o->stick_heading = 0;        /* 0x26E20 */
    } else if (o->sticks != 0xFFFF) {                              /* 0x26E38 */
        o->stick_heading = ((u16)copro_atan2(fwd, strafe)) >> 1;   /* 0x26E6C */
    }
    /* With cmd 10 = atan2(b, a): fwd only -> 0, strafe left only -> 0x2000, back -> 0x4000, right -> 0x6000
       (derived from the cmd 10 formula; the same buckets are compared with move_dir_code in act31, actions.c). */

timers:
    /* ---- 0x26E70-0x26F1C: stick-unchanged counters ---- */
    if (o->sticks == 0xFFFF) {
        o->sticks_same = 0;                                        /* 0x26E90 */
        if (o->sticks_centred <= 0xFE) o->sticks_centred += 1;     /* 0x26EAC */
    } else {
        if ((o->sticks & 0xFFFF) != (o->prev_sticks & 0xFFFF)) o->sticks_same = 0;   /* 0x26ECC */
        else if (o->sticks_same <= 0xFE)                       o->sticks_same += 1;  /* 0x26EEC */
        o->sticks_centred = 0;                                     /* 0x26EF4 */
        if (o->sticks_same <= 10 && !(o->stick_heading & 0x8000))
            o->heading_held = o->stick_heading;                    /* 0x26F0C */
        else
            o->heading_held = -1;                                  /* 0x26F1C */
    }

    /* ---- 0x26F20-0x26F5C: CPU / special states take their button timers elsewhere ---- */
    if (o->ctrl_kind == 1 || (o->ctrl_kind == 0 && g_game_state == 20) || g_game_state == 12) {
        cpu_button_timers(o);                                      /* 0x26F50 */
        return;
    }

    /* ---- 0x26F60-0x27010: dash heat ---- */
    if (o->dash_heat > 0)                    o->dash_heat -= 1;                    /* 0x26F78 */
    if (o->dash_heat > p->dash_heat_max)     o->dash_heat = p->dash_heat_max;      /* 0x26F9C */
    o->can_dash   = (o->dash_heat <= p->dash_heat_max - p->dash_heat_per);         /* 0x26FD4 */
    o->dash_gauge = (p->dash_heat_max - o->dash_heat) * 100 / p->dash_heat_max;    /* 0x26FF0-0x27010 (x*25*4) */

    /* ---- 0x27014-0x2720C: shot timers ---- */
    if (o->rshot_t != 0) {                                         /* 0x27020 */
        o->rshot_t -= 1;                                           /* 0x27034 */
        if ((o->in_pressed & M_RSHOT) && o->rshot_t == 0) o->rshot_t = 1;   /* 0x27054 */
    }
    if (o->lshot_t != 0) o->lshot_t -= 1;                          /* 0x27074 */
    if (o->both_t  != 0) o->both_t  -= 1;                          /* 0x27090 */
    if (o->lshot_new_t > 1) o->lshot_new_t -= 1;                   /* 0x270AC */
    if (o->rshot_new_t > 1) o->rshot_new_t -= 1;                   /* 0x270C8 */
    if (o->in_new & M_RSHOT) { o->rshot_new_t = 0xFF; o->rshot_count += 1; }       /* 0x270E4-0x270F0 */
    else if (!(o->in_pressed & M_RSHOT)) { o->rshot_t = 0; o->rshot_new_t = 0; }   /* 0x27108-0x2710C */
    if (o->in_new & M_LSHOT) { o->lshot_new_t = 0xFF; o->lshot_count += 1; }       /* 0x2712C-0x27138 */
    else if (!(o->in_pressed & M_LSHOT)) { o->lshot_t = 0; o->lshot_new_t = 0; }   /* 0x27150-0x27154 */
    if (o->rshot_new_t > 0xFB && o->lshot_new_t > 0xFB) {          /* 0x2716C-0x27178 */
        o->lshot_new_t = 0;  o->rshot_new_t = 0;  o->both_t = 0xFF;                /* 0x2717C-0x27184 */
    } else if (!(o->in_pressed & M_LSHOT)) {                       /* 0x2718C-0x271AC (tested twice) */
        o->both_t = 0;                                             /* 0x271B4 */
    }
    if (o->rshot_new_t <= 0xFD && o->rshot_new_t != 0) { o->rshot_t = 0xFF; o->rshot_new_t = 0; }  /* 0x271DC */
    if (o->lshot_new_t <= 0xFD && o->lshot_new_t != 0) { o->lshot_t = 0xFF; o->lshot_new_t = 0; }  /* 0x27208 */

    /* ---- 0x27210-0x272B4: turbo timers ---- */
    if (o->in_new & M_LTURBO)            o->lturbo_t = 0xFF;       /* 0x2722C */
    else if (o->in_pressed & M_LTURBO) { if (o->lturbo_t > 1) o->lturbo_t -= 1; }  /* 0x27254 */
    else                                 o->lturbo_t = 0;          /* 0x27260 */
    if (o->in_new & M_RTURBO)            o->rturbo_t = 0xFF;       /* 0x27280 */
    else if (o->in_pressed & M_RTURBO) { if (o->rturbo_t > 1) o->rturbo_t -= 1; }  /* 0x272A8 */
    else                                 o->rturbo_t = 0;          /* 0x272B4 */

    /* ---- 0x272B8-0x274D0: move class from the stick pair (compare tree, decoded case by case) ----
       left code << 8 | right code -> move_class; every value not listed keeps 0xFF (set at 0x26D70).
       Notes.md names: 0 forward, 1 back, 2 forward-left, 3 left, 4 back-left, 5 forward-right, 6 right, 7 back-right. */
    switch (o->sticks) {
    case 0x0000: case 0x0001: case 0x0007: case 0x00FF: case 0x0100: case 0x0107:
    case 0x0700: case 0x0701: case 0xFF00:
        o->move_class = 0; break;                                  /* 0x274B0 */
    case 0x0403: case 0x0404: case 0x0405: case 0x04FF: case 0x0304: case 0x0305:
    case 0x0503: case 0x0504: case 0xFF04:
        o->move_class = 1; break;                                  /* 0x274A0 */
    case 0x0101: case 0x01FF: case 0xFF01:
        o->move_class = 2; break;                                  /* 0x274C8 */
    case 0x0201: case 0x0202: case 0x0203: case 0x0102: case 0x0103: case 0x02FF:
    case 0x0301: case 0x0302: case 0xFF02:
        o->move_class = 3; break;                                  /* 0x27480 */
    case 0x0303: case 0x03FF: case 0xFF03:
        o->move_class = 4; break;                                  /* 0x27490 */
    case 0x0707: case 0x07FF: case 0xFF07:
        o->move_class = 5; break;                                  /* 0x274BC */
    case 0x0506: case 0x0507: case 0x0605: case 0x0606: case 0x0607: case 0x06FF:
    case 0x0705: case 0x0706: case 0xFF06:
        o->move_class = 6; break;                                  /* 0x27460 */
    case 0x0505: case 0x05FF: case 0xFF05:
        o->move_class = 7; break;                                  /* 0x27470 */
    }

    /* ---- 0x274D4-0x27578: dash latch ---- */
    if ((o->rturbo_t > 0xEE || o->lturbo_t > 0xEE) && o->prev_sticks == 0xFFFF)
        goto latch;                                                /* 0x274E8-0x27508 */
    if ((o->rturbo_t > 0xF5 || o->lturbo_t > 0xF5) &&
        (o->action == 15 || o->action == 16 || o->action == 31))   /* 0x27520-0x27548 */
        goto latch;
    return;
latch:
    o->dash_latch = o->move_class;                                 /* 0x27554 */
    if (o->dash_latch != 0xFF)
        o->dash_heat += p->dash_heat_per;                          /* 0x27578 (param 0x60C) */
}
