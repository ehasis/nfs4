/* seg006: AI driver helpers (aidrv_*): profile table lookups, signal node pools/queues, rival pressure. */
#include "nfs4.h"
#include <string.h>
#include <math.h>

/* 32-byte AI driver profile record, table at 0x5abc80 (index = RacerSetup.ai_profile); the table is in the data block,
   with the i686 layout: the name through DPTR (spec R09b) */
typedef struct AiProfile {
    DFIELD(char *, name); /* +0x00 */
    int f04;         /* +0x04: nonzero terminates the group scan */
    int level;       /* +0x08: group / skill level */
    int f0c;
    int kind;        /* +0x10: personality 0..5 */
    int f14;
    int asset_a;     /* +0x18: index into table 0x5abc40 */
    int asset_b;     /* +0x1c: index into table 0x5abc60 */
} AiProfile;
#define AI_PROFILES ((AiProfile *)NFS4_BLK(g_ai_profiles))

/* 12-byte node of the signal/queue pools; the pools (g_pool_a_nodes, g_pool_b_nodes) are in the data block, with the
   i686 layout: the pointers through DPTR / PSLOT_DATA (spec R09b) */
typedef struct AiNode {
    int a;           /* signal queue: time; owner queue: kind */
    int b;           /* signal queue: kind (1 on, 2 off); owner queue: subject */
    DFIELD(struct AiNode *, next);
} AiNode;
#define NODE_NEXT(n) DPTR(AiNode *, (n)->next)

/* owner queue: b holds the subject car (layout slot, symbols/ptr64/slots.tsv): a word of the data block */
#define NODE_SUBJECT(n) (*(void **)PSLOT_DATA(&(n)->b))
/* Car+0x680: head of the car's owner queue (layout slot) */
#define CAR_QUEUE(c) (*(AiNode **)PSLOT(Car, c, 0x680))

/* per-car 0x18-byte record at 0x5cc58c */
typedef struct AiCarParams {
    float f0;        /* 0x5cc58c */
    int f4;          /* 0x5cc590 */
    int limit;       /* 0x5cc594 */
    int timer;       /* 0x5cc598 */
    int f10;         /* 0x5cc59c */
    DFIELD(AiNode *, signals); /* 0x5cc5a0 (in the data block: DPTR) */
} AiCarParams;



/* inline copy of the game's LCG step used by the signal code: returns 0..3 */
static unsigned int ai_rand4(void)
{
    g_rand_prod = g_lcg_state * g_rand_mult;
    g_lcg_state = g_rand_prod & 0xffff;
    return (((g_rand_prod & 0xffff00) >> 8) * 20 >> 16) & 3;
}

/* indices (from 15 up, until a record with f04 != 0) of profiles in `group` whose name differs from exclude_name; returns count */
/* 0x409f60 */
int aidrv_list_group_members(int *out, int group, char *exclude_name)
{
    int count = 0;
    int i;

    for (i = 15; AI_PROFILES[i].f04 == 0; i++) {
        if (AI_PROFILES[i].level == group && nfs4_stricmp(DPTR(char *, AI_PROFILES[i].name), exclude_name) != 0) {
            out[count] = i;
            count++;
        }
    }
    return count;
}

/* detaches the first `count` nodes of free list A and returns the head; 0 if the list is too short */
/* 0x409fe0 */
void *aidrv_pop_signal_nodes(int count)
{
    AiNode *head = (*(AiNode * *)&g_pool_a_head);
    AiNode *p = head;
    int n = count;

    for (;;) {
        if (n < 2) {
            (*(AiNode * *)&g_pool_a_head) = NODE_NEXT(p);
            NODE_NEXT(p) = NULL;
            return head;
        }
        p = NODE_NEXT(p);
        n--;
        if (p == NULL)
            return NULL;
    }
}

/* appends a node (kind, subject) taken from pool B to the list at owner+0x680 */
/* 0x40a040 */
void aidrv_queue_push(void *subject, int kind, Car *owner)
{
    AiNode *node = (*(AiNode * *)&g_pool_b_head);
    AiNode *p = CAR_QUEUE(owner);
    AiNode *rest;

    if (p == NULL) {
        CAR_QUEUE(owner) = node;
    } else {
        while (NODE_NEXT(p) != NULL)
            p = NODE_NEXT(p);
        NODE_NEXT(p) = node;
    }
    rest = NODE_NEXT(node);
    node->a = kind;
    NODE_SUBJECT(node) = subject;
    NODE_NEXT(node) = NULL;
    (*(AiNode * *)&g_pool_b_head) = rest;
}

/* pops the head of the list at owner+0x680 back to pool B; returns 1, or 0 with zeroed outputs when empty */
/* 0x40a0c0 */
int aidrv_queue_pop(Car *owner, int *kind_out, void **subject_out)
{
    AiNode *node = CAR_QUEUE(owner);

    if (node != NULL) {
        *kind_out = node->a;
        *subject_out = NODE_SUBJECT(node);
        CAR_QUEUE(owner) = NODE_NEXT(node);
        NODE_NEXT(node) = (*(AiNode * *)&g_pool_b_head);
        (*(AiNode * *)&g_pool_b_head) = node;
        return 1;
    }
    *kind_out = 0;
    *subject_out = 0;
    return 0;
}

/* profile level (+8) clamped to [g_level_min, g_level_max] */
/* 0x40a140 */
int aidrv_get_profile_level_clamped(Car *car)
{
    int v = AI_PROFILES[car->setup->ai_profile].level;

    if (v < g_level_min)
        return g_level_min;
    if (v > g_level_max)
        return g_level_max;
    return v;
}

/* builds the two free lists of 32 nodes (A: time/kind cleared, B: only time cleared); returns 31 */
/* 0x40a1a0 */
int aidrv_init_node_pools(int unused)
{
    int i;

    for (i = 0; i < 0x20; i++) {
        (((AiNode *)&g_pool_a_nodes))[i].a = 0;
        (((AiNode *)&g_pool_a_nodes))[i].b = 0;
        if (i < 0x1f)
            NODE_NEXT(&(((AiNode *)&g_pool_a_nodes))[i]) = &(((AiNode *)&g_pool_a_nodes))[i + 1];
        else
            NODE_NEXT(&(((AiNode *)&g_pool_a_nodes))[i]) = NULL;
        unused = i;
    }
    (*(AiNode * *)&g_pool_a_head) = &(((AiNode *)&g_pool_a_nodes))[0];
    for (i = 0; i < 0x20; i++) {
        (((AiNode *)&g_pool_b_nodes))[i].a = 0;
        if (i < 0x1f)
            NODE_NEXT(&(((AiNode *)&g_pool_b_nodes))[i]) = &(((AiNode *)&g_pool_b_nodes))[i + 1];
        else
            NODE_NEXT(&(((AiNode *)&g_pool_b_nodes))[i]) = NULL;
        unused = i;
    }
    (*(AiNode * *)&g_pool_b_head) = &(((AiNode *)&g_pool_b_nodes))[0];
    return unused;
}

/* 0x40a2c0 */
void aidrv_init_node_pools_entry(int unused)
{
    aidrv_init_node_pools(unused);
}

/* fills the per-car AI parameter record from the profile personality (non-human cars only) */
/* 0x40a2f0 */
void aidrv_init_car_params(Car *car)
{
    int limit, timer, level;
    AiCarParams *p = &(((AiCarParams *)&g_ai_car_params))[car->car_id];

    DPTR(AiNode *, p->signals) = NULL;
    if ((car->flags & 4) == 0) {
        *(unsigned int *)&p->f0 = 0x3f70a3d7;   /* 0.94f */
        p->f4 = 0;
        p->limit = 15;
        p->timer = 0x3c;
        switch (AI_PROFILES[car->setup->ai_profile].kind) {
        case 0:
            limit = 0x6e; timer = 0x40; level = 5;
            break;
        case 1:
            limit = 100; timer = 0x60; level = 4;
            break;
        default:
            limit = 0x3c; timer = 0x60; level = 3;
            break;
        case 3:
            limit = 0x14; timer = 0x80; level = 1;
            break;
        case 4:
            limit = 0xf; timer = 0x80; level = 1;
            break;
        case 5:
            limit = 10; timer = 0xc0; level = 1;
            break;
        }
        p->limit = limit;
        p->timer = timer;
        if (g_opt_d10 == 2)
            level--;
        p->f10 = level;
    }
}

/* profile name; the argument is really a RacerSetup pointer (ai_profile at +0x6c) */
/* 0x40a4c0 */
char *aidrv_get_profile_name(void *index)
{
    return DPTR(char *, AI_PROFILES[*(int *)((char *)index + 0x6c)].name);
}

/* 0x40a4e0 */
int aidrv_get_profile_field_14(void *index)
{
    return AI_PROFILES[*(int *)((char *)index + 0x6c)].f14;
}

/* 0x40a500 */
void aidrv_get_profile_assets(Car *car, int *out_a, int *out_b)
{
    *out_a = (&g_ai_assets_a)[AI_PROFILES[car->setup->ai_profile].asset_a];
    *out_b = (&g_ai_assets_b)[AI_PROFILES[car->setup->ai_profile].asset_b];
}

/* a human-flagged `other` that this AI racer keeps chasing builds up pressure count; at the limit a cooldown timer starts */
/* 0x40a560 */
void aidrv_update_rival_pressure(Car *car, Car *other)
{
    AiCarParams *p;

    if (g_mode_d14 == 0 && car->rival_pressure_timer < 1 && (other->flags & 4) != 0
        && (car->flags & 8) != 0 && (other->flags & 0x20) == 0) {
        if (aitrack_check_progress_threshold(car, 100) == 0) {
            car->rival_pressure_timer = 0;
            if (car->target != other) {
                car->target = other;
                car->rival_pressure_count = 0;
            }
            car->rival_pressure_count++;
            p = &(((AiCarParams *)&g_ai_car_params))[car->car_id];
            if (p->limit < car->rival_pressure_count) {
                car->rival_pressure_timer = p->timer;
                car->rival_pressure_count = 0;
            }
        }
    }
}

/* AI racers flash/queue siren-like signal patterns at the player or blocker cars */
/* 0x40a680 */
void aidrv_update_signal_to_blockers(Car *car)
{
    Car *racer0 = g_car_ptrs_setup_racers[0];
    Car *other;
    int node;
    unsigned int r;

    if (g_mode_d14 == 0 && g_trackmode == 0 && g_frame_tick > 0x480 && g_frame_tick < 0x4c0
        && g_car_ptrs_all[0]->input_flag_455 != 0
        && (node = g_car_ptrs_all[0]->track_pos.node, g_track_node_count - 3 < node)
        && node < g_track_node_count) {
        car->rival_pressure_timer = 50000;
        car->target = racer0;
    }
    if ((car->flags & 8) == 0)
        return;
    if (car->rival_pressure_timer > 0)
        car->rival_pressure_timer--;
    aitrack_end_timed_signal(car);
    if (g_ahead_mid != NULL && g_ahead_mid_dist <= 1) {
        CC_F32 double lim = car->abs_speed + DAT_00591277;
        if (fabs(car->target_speed) > lim && aitrack_check_progress_threshold(car, 0) == 0) {
            if ((car->ai_flags & 8) == 0)
                aitrack_start_timed_signal(car);
            if ((g_ahead_mid->flags & 4) != 0 && (g_frame_tick & 0xc0) == 0) {
                r = ai_rand4();
                switch (r) {
                case 0: aidrv_queue_signal_pattern(car, &DAT_00591257); break;   /* "EBEBE" */
                case 1: aidrv_queue_signal_pattern(car, &DAT_0059125d); break;   /* "CACAC" */
                case 2: aidrv_queue_signal_pattern(car, &DAT_00591263); break;
                default: aidrv_queue_signal_pattern(car, &DAT_00591267); break;
                }
            }
            return;
        }
    }
    other = g_blocker_car;
    if (other == NULL)
        return;
    if (DAT_005cce54 < -2)
        return;
    if ((other->flags & 1) == 0)
        return;
    if (other->siren_flag == 0)
        return;
    if ((g_frame_tick & 0xc0) != 0)
        return;
    r = ai_rand4();
    switch ((unsigned int)AI_PROFILES[car->setup->ai_profile].kind + r) {
    case 5:
        aidrv_queue_signal_pattern(car, &DAT_00591269);
        aidrv_update_rival_pressure(car, other);
        break;
    case 6:
        aidrv_queue_signal_pattern(car, &DAT_0059126d);
        aidrv_update_rival_pressure(car, other);
        break;
    case 7:
        aidrv_queue_signal_pattern(car, &DAT_0059126f);
        aidrv_update_rival_pressure(car, other);
        break;
    case 8:
        aidrv_queue_signal_pattern(car, &DAT_00591273);
        aidrv_update_rival_pressure(car, other);
        break;
    default:
        break;
    }
}

/* sets car->catchup_time = tick + scaled impact strength * factor depending on who was hit */
/* 0x40a9a0 */
void aidrv_update_catchup_time(Car *car)
{
    Car *racer = (Car *)car->impact_other;
    CC_F32 float dmg, f;
    int v;

    if (racer == NULL || *((char *)racer + 6) == 0)
        return;
    if ((racer->flags & 1) != 0 && (car->flags & 0x20) != 0 && *(int *)&car->impact_strength > 0x40000000)
        copbeh_consider_target(car, racer);
    aidrv_update_rival_pressure(car, racer);
    if ((car->flags & 2) == 0)
        return;
    if (g_damage_mode == 0 || g_damage_mode == 2)
        dmg = (car->damage_b[0] + car->damage_b[1] + car->damage_b[2] + car->damage_b[3]) * DAT_0059127f;
    else
        dmg = 0.0f;
    f = (dmg * DAT_00591283 + 1.0f) * car->impact_strength;
    if ((racer->flags & 0x20) != 0 && (racer->flags & 4) != 0) {
        v = cc_fistp(f * DAT_00591283) * 0x14;
    } else if ((racer->flags & 4) != 0) {
        car->catchup_time = g_frame_tick + cc_fistp(f * DAT_00591283) * 0x10;
        return;
    } else if ((car->flags & 0x20) != 0) {
        v = cc_fistp(f * DAT_00591283) * 5;
    } else {
        v = cc_fistp(f * DAT_00591283) * 0xe;
    }
    car->catchup_time = g_frame_tick + v;
}

/* maybe scales the target speed when the car was hit hard (or periodically for level 0); returns 1 if it did */
/* 0x40ab50 */
int aidrv_maybe_slow_for_player(Car *car)
{
    Car *c = car;
    int trig = 0;

    if (c->impact_other == 0)
        return 0;
    if (g_opt_d10 == 2 && *(int *)&c->impact_strength < 0x41700000)
        return 0;
    if (g_opt_d10 == 1 && *(int *)&c->impact_strength < 0x41200000)
        return 0;
    if ((double)c->impact_strength > DAT_00591287)
        trig = (int)c->impact_strength;
    if (aidrv_get_profile_level_clamped(c) == 0)
        trig |= ((g_frame_tick >> 5) & 7) == 0;
    if (trig != 0) {
        c->target_speed = c->target_speed * DAT_0059128f;
        return 1;
    }
    return 0;
}

/* appends an alternating on(2)/off(1) timed node chain spelling `pattern` to the car's signal list (only if it has none pending) */
/* 0x40ac30 */
void aidrv_queue_signal_pattern(Car *car, char *pattern)
{
    AiNode *last = NULL;
    AiNode *p;
    AiNode *head, *n;
    int time = g_frame_tick;
    int len, i;
    int idle = 1;

    p = DPTR(AiNode *, (((AiCarParams *)&g_ai_car_params))[car->car_id].signals);
    while (p != NULL && idle) {
        last = p;
        if (p->b == 1 || p->b == 2)
            idle = 0;
        p = NODE_NEXT(p);
    }
    if (!idle)
        return;
    len = strlen(pattern);
    head = aidrv_pop_signal_nodes(len);
    if (head == NULL)
        return;
    car->siren_flag = 1;
    n = head;
    for (i = 0; i < len; i++) {
        n->b = ((i & 1) == 0) ? 2 : 1;
        time = time + ((unsigned char)pattern[i] - 0x40) * 5;
        n->a = time;
        n = NODE_NEXT(n);
    }
    if (last == NULL)
        DPTR(AiNode *, (((AiCarParams *)&g_ai_car_params))[car->car_id].signals) = head;
    else
        NODE_NEXT(last) = head;
}

/* pops the first due node (time <= tick) of the car's signal list: kind 1 sets siren_flag, kind 2 clears it */
/* 0x40ad80 */
void aidrv_step_signal_queue(Car *car)
{
    AiNode *first = DPTR(AiNode *, (((AiCarParams *)&g_ai_car_params))[car->car_id].signals);
    AiNode *cur = first;
    AiNode *prev = first;
    unsigned int kind;

    for (;;) {
        if (cur == NULL)
            return;
        if (cur->a <= g_frame_tick)
            break;
        prev = cur;
        cur = NODE_NEXT(cur);
    }
    kind = cur->b;
    if (kind != 0) {
        if (kind < 2)
            car->siren_flag = 1;
        else if (kind == 2)
            car->siren_flag = 0;
    }
    if (prev == first)
        DPTR(AiNode *, (((AiCarParams *)&g_ai_car_params))[car->car_id].signals) = NODE_NEXT(cur);
    else
        NODE_NEXT(prev) = NODE_NEXT(cur);
    NODE_NEXT(cur) = (*(AiNode * *)&g_pool_a_head);
    (*(AiNode * *)&g_pool_a_head) = cur;
}

/* target point for chasing/ramming: beside a cop's approach point, else the best-scored nearby car (or ahead of us) */
/* 0x40ae70 */
void aidrv_get_offset_target_point(Car *car, float *out)
{
    CC_F32 float side;
    CC_F32 float tmp[3];
    float diff[3];
    CC_F32 float best[3];
    CC_F32 float len;
    int i, score, best_score;
    Car *o;

    if ((car->flags & 1) != 0 && car->approach_side_a != 0 && car->approach_side_b != 0) {
        if (*(int *)((char *)car->cop_group + 0x14) % 2 == 0) {
            side = (car->unk_938 == 0) ? -2.0f : 2.0f;
        } else {
            side = ((g_frame_tick & 0x20) == 0) ? 2.0f : -2.0f;
        }
        tmp[0] = car->orient[6] * DAT_00591297;
        tmp[1] = car->orient[7] * DAT_00591297;
        tmp[2] = car->orient[8] * DAT_00591297;
        out[0] = car->pos[0] + tmp[0];
        out[1] = car->pos[1] + tmp[1];
        out[2] = car->pos[2] + tmp[2];
        tmp[0] = car->orient[0] * side;
        tmp[1] = car->orient[1] * side;
        tmp[2] = car->orient[2] * side;
        out[0] = out[0] + tmp[0];
        out[1] = out[1] + tmp[1];
        out[2] = out[2] + tmp[2];
        return;
    }
    if (*(int *)&car->abs_speed > 0x40400000) {
        best[0] = car->pos[0] + car->vel[0];
        best[1] = car->pos[1] + car->vel[1];
        best[2] = car->pos[2] + car->vel[2];
    } else {
        best[0] = car->pos[0];
        best[1] = car->pos[1];
        best[2] = car->pos[2];
    }
    best_score = 0;
    for (i = 0; i < g_all_car_count; i++) {
        o = g_car_ptrs_all[i];
        if (o == car || o->active == 0)
            continue;
        diff[0] = o->pos[0] - car->pos[0];
        diff[1] = o->pos[1] - car->pos[1];
        diff[2] = o->pos[2] - car->pos[2];
        len = (float)vec3_length(diff);
        if (*(int *)&len > 0x42c80000)
            continue;
        if ((double)len * DAT_0059129f > vec3_dot(&car->orient[6], diff))
            continue;
        score = cc_fistp(DAT_005912a7 - len);
        if ((car->flags & 1) != 0 && (o->flags & 0x20) != 0) {
            score += 0x1e;
            if (car->cop_group != NULL && *(int *)car->cop_group == 2 && (o->cop_flags & 0x80) != 0) {
                score += 10;
                if (o == *(Car **)PSLOT_DATA((char *)car->cop_group + 0x64))
                    score += 10;
            }
        }
        if ((car->flags & 0x20) != 0 && (o->flags & 1) != 0)
            score += 0x28;
        if (!((double)o->up[1] >= DAT_0059129f))
            score += 0x28;
        if (o->crash_timer != 0)
            score += 0x28;
        if ((o->flags & 0x10) != 0)
            score -= 0x14;
        if (vec3_dot(car->vel, o->vel) > DAT_005912af)
            score -= 0x1e;
        if (score > best_score) {
            best_score = score;
            best[0] = o->pos[0];
            best[1] = o->pos[1];
            best[2] = o->pos[2];
        }
    }
    out[0] = best[0];
    out[1] = best[1];
    out[2] = best[2];
}
