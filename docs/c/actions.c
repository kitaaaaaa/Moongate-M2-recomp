/* Verified by an independent check: 140 claims re-checked (every condition, constant, field, param offset and
 * transition of the 11 handlers against their pseudoc, and the 0x33190 table entries); changed: nothing. */
/*
 * actions.c - action handlers from the action table 0x33190 (called by robot_move at 0x3473C with g0 = obj):
 *   0 act00_stand 0x301B0, 15 act15_walk_start 0x30650, 16 act16_walk 0x30750, 17 act17_walk_stop 0x30980,
 *   22 act22_jump_crouch 0x30A60, 23 act23_rise 0x30BB0, 24 act24_fall 0x30CF0, 25 act25_land 0x30E60,
 *   34 act34_dash_start 0x31A70, 31 act31_dash 0x31290, 32 act32_dash_end 0x31850.
 *
 * Annotated C derived instruction by instruction from tools/pseudoc.py output (work/scratch/cdec/<addr>.txt).
 * Documentation form, not compiled. Every block cites its address range; conditions and constants are the code's.
 * The selection of the *next* action mostly happens in robot_input 0x37E10 and its pre-handlers (moves.md);
 * only the transitions written by these handlers themselves appear here.
 *
 * Several handlers are i960 leaf procedures (entry "lda <ret>,g14; mov g14,g2; mov 0,g14", exit "bx (g2)");
 * that changes nothing in the C form.
 *
 * Animation globals (robot.h): rec_a = 0x51AB08 (its u16 at +4 = length, called LEN below),
 * rec_b = 0x51AB0C, frame_a = 0x51AB10, frame_b = 0x51AB12. P = g_cur_params (0x51AB14).
 * Parameter pairs are read as  rec_b = P[off], rec_a = P[off + 4]  unless stated.
 */
#include "robot.h"

#define P      g_cur_params
#define PW(o)  (*(void **)((u8 *)g_cur_params + (o)))     /* word of the parameter block at offset o */
#define LEN(r) (*(s16 *)((u8 *)(r) + 4))
#define ANIM_PAIR(off) do { g_anim_rec_b = PW(off); g_anim_rec_a = PW((off) + 4); } while (0)

/* speed by move_dir_code (0 forward, 1 back, other = sideways); the same 3-way pattern in many handlers */
#define BY_DIR(o, f, b, s) ((o)->move_dir_code == 0 ? (f) : (o)->move_dir_code == 1 ? (b) : (s))

/* ========================== action 0: 0x301B0-0x3055C act00_stand ========================== */
void act00_stand(struct robot *o)
{
    o->yaw_ofs_186   = 0;                                          /* 0x301B0 */
    o->move_dir_code = 0;                                          /* 0x301B4 */
    o->disp_yaw += (s16)(o->yaw + o->twist - o->disp_yaw) / 2;     /* 0x301B8-0x301E0: shrdi 1 (rounds toward 0) */

    /* 0x301E4-0x30278: per-machine shot routine for the shot state (weapons.md) */
    if (o->shot_state == 2 && P->fn_stand_shot2) { P->fn_stand_shot2(o); goto out; }   /* param 0x3A8 */
    if (o->shot_state == 3 && P->fn_stand_shot3) { P->fn_stand_shot3(o); goto out; }   /* param 0x3B0 */
    if (o->shot_state == 4 && P->fn_stand_shot4) { P->fn_stand_shot4(o); goto out; }   /* param 0x3C0 */
    if (o->shot_state == 5 && P->fn_stand_shot5) { P->fn_stand_shot5(o); goto out; }   /* param 0x3B8 */

    if (o->turn_sign > 0) {                                        /* 0x3027C-0x30318: turning one way */
        if (o->turn_anim < -15)       o->turn_anim = -15;          /* 0x3029C */
        else if (o->turn_anim < -1)   o->turn_anim += 2;           /* 0x302C0 */
        else if (o->turn_anim <= 14)  o->turn_anim += 1;           /* 0x302E0 */
        else                          o->turn_anim = 15;           /* 0x302EC */
        if (o->turn_anim & 0x8000) {                               /* 0x302F4 */
            g_anim_rec_a = PW(0xAC);  g_anim_rec_b = PW(0xA8);
            g_anim_frame_a = g_anim_frame_b = -o->turn_anim;       /* 0x30314 -> 0x303D4 */
        } else {
            g_anim_rec_a = PW(0x9C);  g_anim_rec_b = PW(0x98);     /* 0x303B8 */
            g_anim_frame_a = g_anim_frame_b = o->turn_anim;
        }
    } else if (o->turn_sign & 0x8000) {                            /* 0x3031C-0x303B4: turning the other way */
        if (o->turn_anim > 15)        o->turn_anim = 15;           /* 0x30338 */
        else if (o->turn_anim > 1)    o->turn_anim -= 2;           /* 0x30358 */
        else if (o->turn_anim > -15)  o->turn_anim -= 1;           /* 0x3037C */
        else                          o->turn_anim = -15;          /* 0x30384 */
        if (o->turn_anim > 0) {                                    /* 0x30390 */
            g_anim_rec_a = PW(0x9C);  g_anim_rec_b = PW(0x98);
            g_anim_frame_a = g_anim_frame_b = o->turn_anim;
        } else {
            g_anim_rec_a = PW(0xAC);  g_anim_rec_b = PW(0xA8);
            g_anim_frame_a = g_anim_frame_b = -o->turn_anim;
        }
    } else if (o->turn_anim > 0) {                                 /* 0x303F0-0x30458: unwinding */
        o->turn_anim -= 1;
        g_anim_rec_a = PW(0xA4);  g_anim_rec_b = PW(0xA0);
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - (o->turn_anim + 1);
        if (g_anim_frame_a < 0) g_anim_frame_a = g_anim_frame_b = 0;           /* 0x304C0 */
    } else if (o->turn_anim & 0x8000) {                            /* 0x3045C-0x304BC */
        o->turn_anim += 1;
        g_anim_rec_a = PW(0xB4);  g_anim_rec_b = PW(0xB0);
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1 + o->turn_anim;   /* lda -1(g4)[g5] */
        if (g_anim_frame_a < 0) g_anim_frame_a = g_anim_frame_b = 0;
    } else {                                                       /* 0x304D4-0x30554: idle loop */
        g_anim_rec_b = PW(0x70);  g_anim_rec_a = PW(0x74);
        if (o->anim_frame >= LEN(g_anim_rec_a)) o->anim_frame = 0; /* 0x30510 */
        g_anim_frame_a = g_anim_frame_b = o->anim_frame;
        if (o->anim_hold_1db <= 0xF9 && o->anim_hold_1dc <= 0xF9)  /* 0x3053C, 0x30548 */
            o->anim_frame += 1;
    }
out:
    o->substate = 0;                                               /* 0x30558 */
}

/* ========================== action 15: 0x30650-0x3073C act15_walk_start ========================== */
void act15_walk_start(struct robot *o)
{
    int d = o->move_dir_code;
    ANIM_PAIR(0x78 + d * 8);                                       /* 0x30660-0x306B8: rec_a = P[0x7C+d*8] */
    if (o->anim_frame >= LEN(g_anim_rec_a) - 1) {                  /* 0x306C0 */
        o->action = 16;                                            /* 0x306CC */
        o->shot_counter = 0;  o->anim_frame = 0;
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1;   /* 0x306DC, 0x306FC */
    } else {
        g_anim_frame_a = g_anim_frame_b = o->anim_frame;           /* 0x306E8-0x306FC */
        o->anim_frame += 1;
    }
    o->speed = BY_DIR(o, P->walk_start_spd[1] /*0x534*/, P->walk_start_spd[2] /*0x538*/,
                         P->walk_start_spd[0] /*0x530*/);          /* 0x30704-0x30734 */
    o->substate = 0;                                               /* 0x30738 */
}

/* ========================== action 16: 0x30750-0x30970 act16_walk ========================== */
void act16_walk(struct robot *o)
{
    int d;
    /* 0x30750-0x30894: walking while a shot routine runs (weapons.md) */
    if (o->shot_state == 2 && P->fn_walk_shot2) {                  /* param 0x3AC */
        P->fn_walk_shot2(o);
        o->speed = BY_DIR(o, P->walk_shot_a_spd[1] /*0x558*/, P->walk_shot_a_spd[2] /*0x55C*/, P->walk_shot_a_spd[0] /*0x554*/);
        goto out;
    }
    if (o->shot_state == 3 && P->fn_walk_shot3) {                  /* param 0x3B4 */
        P->fn_walk_shot3(o);
        o->speed = BY_DIR(o, P->walk_shot_b_spd[1] /*0x564*/, P->walk_shot_b_spd[2] /*0x568*/, P->walk_shot_b_spd[0] /*0x560*/);
        goto out;
    }
    if (o->shot_state == 4 && P->fn_walk_shot4) {                  /* param 0x3C4 */
        P->fn_walk_shot4(o);
        o->speed = BY_DIR(o, P->walk_shot_a_spd[1], P->walk_shot_a_spd[2], P->walk_shot_a_spd[0]);  /* 0x558/0x55C/0x554 */
        goto out;
    }
    if (o->shot_state == 5 && P->fn_walk_shot5) {                  /* param 0x3BC */
        P->fn_walk_shot5(o);
        o->speed = BY_DIR(o, P->walk_shot_b_spd[1], P->walk_shot_b_spd[2], P->walk_shot_b_spd[0]);  /* 0x564/0x568/0x560 */
        goto out;
    }
    /* 0x30898-0x30968: plain walk */
    d = o->move_dir_code;
    ANIM_PAIR(0xB8 + d * 8);                                       /* rec_a = P[0xBC+d*8] */
    if (o->anim_frame >= LEN(g_anim_rec_a)) {                      /* 0x308F4: compares with LEN, not LEN-1 */
        o->anim_frame = 0;
        g_anim_frame_a = 0;  g_anim_frame_b = 0;                   /* 0x308F8-0x30904 */
    } else {
        g_anim_frame_a = g_anim_frame_b = o->anim_frame;           /* 0x30910-0x30924 */
        o->anim_frame += 1;
    }
    o->speed = BY_DIR(o, P->walk_spd[1] /*0x540*/, P->walk_spd[2] /*0x544*/, P->walk_spd[0] /*0x53C*/);  /* 0x3092C-0x30968 */
out:
    o->substate = 0;                                               /* 0x3096C */
}

/* ========================== action 17: 0x30980-0x30A54 act17_walk_stop ========================== */
void act17_walk_stop(struct robot *o)
{
    int d = o->move_dir_code;
    ANIM_PAIR(0xD8 + d * 8);                                       /* 0x30990-0x309E8: rec_a = P[0xDC+d*8] */
    if (o->anim_frame >= LEN(g_anim_rec_a) - 1) {                  /* 0x309F0 */
        o->action = 0;  o->shot_state = 1;  o->turn_anim = 0;      /* 0x309F8-0x30A04 */
        o->shot_counter = 0;  o->anim_frame = 0;
        g_anim_frame_b = g_anim_frame_a = LEN(g_anim_rec_a) - 1;   /* 0x30A18-0x30A20 */
        o->unk_1a8 = 2;                                            /* 0x30A28 */
    } else {
        g_anim_frame_b = g_anim_frame_a = o->anim_frame;           /* 0x30A30-0x30A44 */
        o->anim_frame += 1;
    }
    o->speed = 0;                                                  /* 0x30A4C */
    o->substate = 0;                                               /* 0x30A50 */
}

/* aerial shot selection, the same code in act22 (0x30ACC-0x30B28) and act23 (0x30C30-0x30C8C) */
static void air_shot_select(struct robot *o)
{
    if (o->rshot_t == 0xFF && (o->ready_r & 1))       { o->phase_17c = 0; o->phase_17e = 1; }
    else if (o->lshot_t == 0xFF && (o->ready_l & 1))  { o->phase_17c = 0; o->phase_17e = 2; }
    else if (o->both_t == 0xFF && (o->ready_c & 1))   { o->phase_17c = 0; o->phase_17e = 3; }
}

/* ========================== action 22: 0x30A60-0x30BA8 act22_jump_crouch ========================== */
void act22_jump_crouch(struct robot *o)
{
    o->shot_state = 0;                                             /* 0x30A68 */
    ANIM_PAIR(0x308);                                              /* 0x30A6C-0x30A88: rec_b = P[0x308], rec_a = P[0x30C] */
    if (o->anim_frame == 1)                                        /* 0x30A90 */
        sound_cmd(o->side ? P->snd_jump[1] /*0x494*/ : P->snd_jump[0] /*0x490*/);   /* 0x30A94-0x30AAC */
    g_anim_frame_a = g_anim_frame_b = o->anim_frame;               /* 0x30AB0-0x30AC4 */
    o->anim_frame += 1;
    air_shot_select(o);                                            /* 0x30ACC-0x30B28 */
    if (o->anim_frame >= LEN(g_anim_rec_a)) {                      /* 0x30B2C-0x30B4C (compares the incremented counter with LEN) */
        o->anim_frame = 0;
        o->action = 23;                                            /* 0x30B58 */
        o->weapon_req = 0;                                         /* 0x30B64 */
        if (o->hit_accum + P->p65c < P->p660)                      /* 0x30B68-0x30B80 */
            o->hit_accum += P->p65c;                               /* 0x30B90; why the jump adds to it: unknown */
    }
    o->vy = P->jump_vy;                                            /* 0x30B94-0x30BA0: param 0x614, every frame */
    o->speed = 0;                                                  /* 0x30BA4 */
}

/* ========================== action 23: 0x30BB0-0x30CDC act23_rise ========================== */
void act23_rise(struct robot *o)
{
    ANIM_PAIR(0x310);                                              /* 0x30BC0-0x30BF8 */
    g_anim_frame_a = g_anim_frame_b =
        (o->anim_frame >= LEN(g_anim_rec_a) - 1) ? LEN(g_anim_rec_a) - 1 : o->anim_frame;  /* 0x30C00-0x30C1C */
    o->anim_frame += 1;                                            /* 0x30C2C */
    air_shot_select(o);                                            /* 0x30C30-0x30C8C */
    o->y += o->vy;                                                 /* 0x30C90-0x30C9C (vy and gravity: pre-handler 0x37720, moves.md) */
    o->speed = BY_DIR(o, P->rise_spd[1] /*0x54C*/, P->rise_spd[2] /*0x550*/, P->rise_spd[0] /*0x548*/);  /* 0x30CA0-0x30CD8 */
    /* substate is not written here */
}

/* ========================== action 24: 0x30CF0-0x30E50 act24_fall ========================== */
void act24_fall(struct robot *o)
{
    /* 0x30CF0-0x30D60: aerial shot routine selected in 22/23 */
    if (o->phase_17e == 1 && P->fn_air_shot_1) { P->fn_air_shot_1(o); goto speed; }    /* param 0x3D8 */
    if (o->phase_17e == 2 && P->fn_air_shot_2) { P->fn_air_shot_2(o); goto speed; }    /* param 0x3DC */
    if (o->phase_17e == 3 && P->fn_air_shot_3) { P->fn_air_shot_3(o); goto speed; }    /* param 0x3E0 */

    ANIM_PAIR(0x318);                                              /* 0x30D64-0x30DA0 */
    g_anim_frame_a = g_anim_frame_b =
        (o->anim_frame >= LEN(g_anim_rec_a) - 1) ? LEN(g_anim_rec_a) - 1 : o->anim_frame;  /* 0x30DA4-0x30DC0 */
    o->anim_frame += 1;                                            /* 0x30DD8 */
    if (o->vy > -P->fall_vmax)                                     /* 0x30DDC-0x30DEC: param 0x61C */
        o->vy -= P->gravity;                                       /* 0x30DF0-0x30DFC: param 0x62C */
    o->y += o->vy;                                                 /* 0x30E00-0x30E0C */
    o->substate = 0;                                               /* 0x30E10 */
speed:
    o->speed = BY_DIR(o, P->rise_spd[1] /*0x54C*/, P->rise_spd[2] /*0x550*/, P->rise_spd[0] /*0x548*/);  /* 0x30E14-0x30E4C */
}

/* ========================== action 25: 0x30E60-0x30FFC act25_land ========================== */
void act25_land(struct robot *o)
{
    if (o->phase_17e == 0) ANIM_PAIR(0x320);                       /* 0x30E70-0x30E88 */
    else                   ANIM_PAIR(0x328);                       /* 0x30E8C-0x30EA4 */
    if (o->anim_frame == 0 || o->anim_frame == 2) o->unk_1af = 1;  /* 0x30EAC-0x30EC0 */

    if (o->anim_frame >= LEN(g_anim_rec_a) + 3) {                  /* 0x30EC4-0x30EE8: LEN + 3 */
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1;   /* 0x30EEC-0x30EFC */
        if (o->inward_t != 0 &&
            ((o->ready_r & 2) || (o->ready_l & 2) || (o->ready_c & 2))) {   /* 0x30F04-0x30F20 */
            o->action = 11;                                        /* 0x30F28 */
            o->shot_state = 0; o->sel_176 = 0; o->phase_17e = 0; o->anim_frame = 0;
            o->phase_17c = 0; o->shot_counter = 0; o->weapon_req = 0;            /* 0x30F2C-0x30F44 */
        } else {
            o->post_dash_lock = (o->phase_17e != 0 && o->machine == 7) ? 4 : 0;  /* 0x30F4C-0x30F68 */
            o->action = 0;  o->shot_state = 1;  o->turn_anim = 0;               /* 0x30F6C-0x30F78 */
            o->shot_counter = 0;  o->anim_frame = 0;
        }
    } else if (o->anim_frame >= LEN(g_anim_rec_a) - 1) {           /* 0x30F88-0x30FD4 */
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1;
        o->anim_frame += 1;
        o->unk_1a8 = 2;                                            /* 0x30FD0 */
    } else {
        g_anim_frame_a = g_anim_frame_b = o->anim_frame;           /* 0x30FD8-0x30FEC */
        o->anim_frame += 1;
    }
    o->substate = 0;                                               /* 0x30FF4 */
    o->speed = 0;                                                  /* 0x30FF8 */
}

/* dash shot request, the same code in act34 (0x31AF8-0x31B5C) and act31 (0x31518-0x31590):
   centre first, then right, then left, then the outward-lever timer */
/* ========================== action 34: 0x31A70-0x31C18 act34_dash_start ========================== */
void act34_dash_start(struct robot *o)
{
    int s = o->sel_176;
    o->shot_state = 0;                                             /* 0x31A80 */
    g_anim_rec_b = PW(0x180 + s * 24);                             /* 0x31A84-0x31AC0 */
    g_anim_rec_a = PW(0x184 + s * 24);
    o->speed = (s == 0) ? P->dash_spd[1] /*0x570*/ : (s == 1) ? P->dash_spd[2] /*0x574*/ : P->dash_spd[0] /*0x56C*/;  /* 0x31AD4-0x31AF4 */

    if (o->both_t == 0xFF && (o->ready_c & 1))       o->sel_174 = 3;   /* 0x31AF8-0x31B10 */
    else if (o->rshot_t == 0xFF && (o->ready_r & 1)) o->sel_174 = 1;   /* 0x31B14-0x31B2C */
    else if (o->lshot_t == 0xFF && (o->ready_l & 1)) o->sel_174 = 2;   /* 0x31B30-0x31B48 */
    else if (o->outward_t == 0xFF)                   o->sel_174 = 16;  /* 0x31B4C-0x31B5C */

    if (o->anim_frame >= LEN(g_anim_rec_a) - 1) {                  /* 0x31B60-0x31B84 */
        o->action = 31;                                            /* 0x31B90 */
        o->shot_state = 0;  o->anim_frame = 0;
        o->phase_17e = 1;                                          /* 0x31BA0: the dash starts in phase 1 */
        o->unk_1A0 = 0;                                            /* 0x31BA4 */
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1;   /* 0x31BAC-0x31BB4 */
        o->unk_1a8 = 1;  o->unk_1a9 = 1;                           /* 0x31BBC-0x31BC0 */
        if (o->hit_accum + P->p658 < P->p660)                      /* 0x31BC4-0x31BE4 */
            o->hit_accum += P->p658;                               /* 0x31BF4; why: unknown */
    } else {
        g_anim_frame_a = g_anim_frame_b = o->anim_frame;           /* 0x31BFC-0x31C10 */
        o->anim_frame += 1;
    }
}

/* ========================== action 31: 0x31290-0x31848 act31_dash ==========================
   phase_17e: 0..4 (entered at 1 from act34). sel_174: shot request (1 R, 2 L, 3 C, 16 outward levers).
   sel_176: dash variant (selects anims, speeds and locks; what each value means: unknown). */
void act31_dash(struct robot *o)
{
    /* 0x31290-0x31414: dash shot routines (per machine), then the post-dash lock */
    if (o->phase_17e > 0 && o->sel_174 == 1 && P->fn_dash_shot_r) {             /* 0x312A0-0x312B8 */
        P->fn_dash_shot_r(o);                                                     /* param 0x3CC */
        if (o->action == 0)                                                       /* 0x312C8 */
            o->post_dash_lock = o->sel_176 == 0 ? P->dash_lock[1] /*0x5EC*/ : o->sel_176 == 1 ? P->dash_lock[2] /*0x5F0*/ : P->dash_lock[0] /*0x5E8*/;
        goto speed;
    }
    if (o->phase_17e > 0 && o->sel_174 == 2 && P->fn_dash_shot_l) {             /* 0x31318-0x31338 */
        P->fn_dash_shot_l(o);                                                     /* param 0x3D0 */
        if (o->action == 0)
            o->post_dash_lock = o->sel_176 == 0 ? P->dash_lock[4] /*0x5F8*/ : o->sel_176 == 1 ? P->dash_lock[5] /*0x5FC*/ : P->dash_lock[3] /*0x5F4*/;
        goto speed;
    }
    if (o->phase_17e > 0 && o->sel_174 == 3 && P->fn_dash_shot_c) {             /* 0x31398-0x313B8 */
        P->fn_dash_shot_c(o);                                                     /* param 0x3D4 */
        if (o->action == 0)
            o->post_dash_lock = o->sel_176 == 0 ? P->dash_lock[7] /*0x604*/ : o->sel_176 == 1 ? P->dash_lock[8] /*0x608*/ : P->dash_lock[6] /*0x600*/;
        goto speed;
    }

    o->shot_state = 0;                                             /* 0x31418 */
    switch (o->phase_17e) {                                        /* 0x3141C-0x314E0; anim index sel_176 * 32 */
    case 0:          g_anim_rec_b = PW(0xF8  + o->sel_176 * 32); g_anim_rec_a = PW(0xFC  + o->sel_176 * 32); break;
    case 1: case 2:
    case 3:          g_anim_rec_b = PW(0x100 + o->sel_176 * 32); g_anim_rec_a = PW(0x104 + o->sel_176 * 32); break;
    case 4:          g_anim_rec_b = PW(0x108 + o->sel_176 * 32); g_anim_rec_a = PW(0x10C + o->sel_176 * 32); break;
    default:         break;                                        /* no change */
    }
    g_anim_frame_a = g_anim_frame_b = o->anim_frame;               /* 0x314E8-0x3150C */
    o->anim_frame += 1;

    if (o->phase_17e <= 3) {                                       /* 0x31514 (3<<16 compare) */
        if (o->both_t == 0xFF && (o->ready_c & 1))       o->sel_174 = 3;        /* 0x31518-0x3152C */
        else if (o->rshot_t == 0xFF && (o->ready_r & 1)) o->sel_174 = 1;        /* 0x31534-0x31548 */
        else if (o->lshot_t == 0xFF && (o->ready_l & 1)) {                      /* 0x31550-0x3157C */
            o->sel_174 = 2;
            if (o->phase_17e > 0) o->anim_frame = 0;               /* 0x31578: left only */
        }
        else if (o->outward_t == 0xFF)                   o->sel_174 = 16;       /* 0x31580-0x31590 */
    }

    /* 0x31594-0x31700: end of the current phase's animation */
    if (g_anim_frame_a < LEN(g_anim_rec_a) - 1) goto speed;        /* 0x315B4 */
    g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1;       /* 0x315CC-0x315D8 */
    if (o->phase_17e <= 2) {                                       /* 0x315E0 (2<<16 compare) */
        if (o->sel_174 == 16) goto to35;                           /* 0x315E8 */
        goto next_phase;
    }
    if (o->phase_17e == 3) {                                       /* 0x315F4 */
        if (o->stick_heading != (s16)0x8000) {                     /* 0x3160C */
            u32 h = (u16)o->stick_heading; int b;                  /* 0x31610-0x31678 */
            if      (((h + 0xEFFF) & 0xFFFF) <= 0x0FFF) b = 2;
            else if (((h + 0xDFFF) & 0xFFFF) <= 0x3FFE) b = 1;
            else if (((h + 0xA000) & 0xFFFF) <= 0x0FFF) b = 3;
            else                                        b = 0;
            if (o->move_dir_code == b) {                           /* 0x3167C: lever still in the dash direction */
                o->action = 33;                                    /* 0x31684 (33 = 2 + 31) */
                o->shot_state = 1;  o->shot_counter = 0;           /* 0x3168C-0x31690 */
                o->anim_frame = 0;                                 /* 0x31700 */
                goto speed;
            }
        }
        if (o->sel_174 == 16) goto to35;                           /* 0x31698 */
        goto next_phase;
    }
    if (o->phase_17e == 4) {                                       /* 0x316C4-0x316F0: dash over */
        o->action = 0;  o->shot_state = 1;  o->turn_anim = 0;
        o->shot_counter = 0;  o->anim_frame = 0;  o->speed = 0;
        o->unk_1a8 = 2;
        goto speed;                                                /* speed is then overwritten below */
    }
next_phase:
    o->phase_17e += 1;                                             /* 0x316F4-0x316FC */
    o->anim_frame = 0;                                             /* 0x31700 */
    goto speed;
to35:
    o->action = 35;                                                /* 0x316A0-0x316BC (35 = 4 + 31): act35_dash_jump */
    o->shot_state = 0;  o->weapon_req = 0;  o->yaw_ofs_186 = 0;
    o->shot_counter = 0;  o->anim_frame = 0;  o->phase_17e = 0;

speed:  /* 0x31704-0x31848: notes.md dash speed table; columns by sel_176 (0, 1, other) */
    switch (o->sel_174) {
    case 1:  o->speed = o->sel_176 == 0 ? P->dash_spd[4]  /*0x57C*/ : o->sel_176 == 1 ? P->dash_spd[5]  /*0x580*/ : P->dash_spd[3]  /*0x578*/; break;
    case 2:  o->speed = o->sel_176 == 0 ? P->dash_spd[7]  /*0x588*/ : o->sel_176 == 1 ? P->dash_spd[8]  /*0x58C*/ : P->dash_spd[6]  /*0x584*/; break;
    case 3:  o->speed = o->sel_176 == 0 ? P->dash_spd[10] /*0x594*/ : o->sel_176 == 1 ? P->dash_spd[11] /*0x598*/ : P->dash_spd[9]  /*0x590*/; break;
    default: o->speed = o->sel_176 == 0 ? P->dash_spd[1]  /*0x570*/ : o->sel_176 == 1 ? P->dash_spd[2]  /*0x574*/ : P->dash_spd[0]  /*0x56C*/; break;
    }
    /* The wall branch of the integration can also end the dash (31 -> 32, robot_move.c 0x36B20). */
}

/* ========================== action 32: 0x31850-0x31964 act32_dash_end ========================== */
void act32_dash_end(struct robot *o)
{
    g_anim_rec_b = PW(0x108 + o->sel_176 * 32);                    /* 0x31860-0x318B8 (phase-4 anims of act31) */
    g_anim_rec_a = PW(0x10C + o->sel_176 * 32);
    if (o->anim_frame >= LEN(g_anim_rec_a) - 1) {                  /* 0x318C0 */
        o->action = 0;  o->shot_state = 1;  o->turn_anim = 0;      /* 0x318C8-0x318D4 */
        o->shot_counter = 0;  o->anim_frame = 0;
        o->speed = 0;                                              /* 0x318E0 (overwritten at 0x31940..0x31960) */
        g_anim_frame_a = g_anim_frame_b = LEN(g_anim_rec_a) - 1;   /* 0x318EC-0x318F4 */
        o->unk_1a8 = 2;                                            /* 0x318FC */
    } else {
        o->unk_1af = 4;                                            /* 0x31908 */
        g_anim_frame_b = g_anim_frame_a = o->anim_frame;           /* 0x3190C-0x31920 */
        o->anim_frame += 1;
    }
    o->speed = (o->sel_176 == 0) ? P->dash_spd[1] /*0x570*/ : (o->sel_176 == 1) ? P->dash_spd[2] /*0x574*/ : P->dash_spd[0] /*0x56C*/;  /* 0x31928-0x31960 */
}
