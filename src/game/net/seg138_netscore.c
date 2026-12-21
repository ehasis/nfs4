/* seg138: RaceNet online scores (NPS generic high-score requests, stats bookkeeping). */
#include "nfs4.h"
#include <string.h>

/* score-request block handed to p_NPSGet/PutGenericHighScoreData (0x8f0 bytes) */
typedef struct {
    char  name[64];       /* "NFS High Stakes" */
    short one;            /* 1 */
    short pad0;
    int   persona;
    short count;          /* number of fields */
    short pad1[2];
    short ids[33];        /* field ids (1-based) */
    int   vals[536];      /* field values */
} NetScoreReq;

typedef int (__cdecl *nps_req_fn)(NetScoreReq *req, void *callback, int user);
typedef int (__cdecl *nps_rank_fn)(int persona, const char *game, int a, int b, int *out, int c, int d);


#define CB_HIGHSCORE ((void *)(uintptr_t)netscore_highscore_callback)
#define CB_NOP       ((void *)(uintptr_t)netscore_nop_callback)

/* fills the common header of a request: zeroed block, game name, one=1 */
static void req_init(NetScoreReq *r)
{
    memset(r, 0, sizeof(*r));
    strcpy(r->name, "NFS High Stakes");
    r->one = 1;
}

/* requests the 13 stat fields of a persona; hands the result to the callback right away if the call fails immediately */
/* 0x50fe20 */
void netscore_fetch_highscore_data(int *persona)
{
    NetScoreReq req;
    int res;
    short i;
    int id;

    res = 0;
    req_init(&req);
    if (*persona != 0) {
        req.persona = *persona;
        req.count = 13;
        id = 1;
        for (i = 0; i < 13; i++) {
            req.ids[i] = (short)id;
            id++;
        }
        res = ((nps_req_fn)p_NPSGetGenericHighScoreData)(&req, CB_HIGHSCORE, 0);
        if (res != 0)
            netscore_highscore_callback(res, &req, 0);
    }
}

/* asks the server for the persona's ranking; DAT_00852e70 = rank or 0 on error */
/* 0x50ff10 */
void netscore_fetch_ranking(int persona)
{
    int rank = 0;
    int res;

    res = ((nps_rank_fn)p_NPSGetGenericFieldRanking)(persona, "NFS High Stakes", 10, 1, &rank, 0, 0);
    if (res == 0)
        DAT_00852e70 = rank;
    else
        DAT_00852e70 = 0;
}

/* after a race (kind 0 = win-count style, 2 = points style): bumps the per-mode counters and uploads them */
/* 0x50ff60 */
void netscore_report_race_result(int kind, short points)
{
    NetScoreReq req;
    int res;

    if (DAT_00852e34 == 0)
        return;
    req_init(&req);
    req.persona = g_pid;
    if (kind == 0) {
        if ((*(unsigned int *)&g_trackmode) == 0) {
            req.ids[0] = 5;
            DAT_00852e4c++;
            req.vals[0] = DAT_00852e4c;
        } else if ((*(unsigned int *)&g_trackmode) == 1) {
            req.ids[0] = 8;
            DAT_00852e58++;
            req.vals[0] = DAT_00852e58;
        } else if ((*(unsigned int *)&g_trackmode) == 2) {
            req.ids[0] = 2;
            DAT_00852e40++;
            req.vals[0] = DAT_00852e40;
        } else
            return;
        req.count = 3;
        req.ids[1] = 11;
        DAT_00852e64++;
        req.vals[1] = DAT_00852e64;
        DAT_00852e6c = netscore_calc_ratio(&DAT_00852e34);
        req.ids[2] = 13;
        req.vals[2] = DAT_00852e6c;
    } else {
        if (kind != 2)
            return;
        req.count = 6;
        if ((*(unsigned int *)&g_trackmode) == 0) {
            req.ids[0] = 6;
            DAT_00852e50++;
            req.vals[0] = DAT_00852e50;
            DAT_00852e48 += points;
            req.ids[1] = 4;
            req.vals[1] = DAT_00852e48;
            req.ids[2] = 5;
            req.vals[2] = (DAT_00852e50 > DAT_00852e4c) ? DAT_00852e50 : DAT_00852e4c;
        } else if ((*(unsigned int *)&g_trackmode) == 1) {
            req.ids[0] = 9;
            DAT_00852e5c++;
            req.vals[0] = DAT_00852e5c;
            DAT_00852e54 += points;
            req.ids[1] = 7;
            req.vals[1] = DAT_00852e54;
            req.ids[2] = 8;
            req.vals[2] = (DAT_00852e5c > DAT_00852e58) ? DAT_00852e5c : DAT_00852e58;
        } else if ((*(unsigned int *)&g_trackmode) == 2) {
            req.ids[0] = 3;
            DAT_00852e44++;
            req.vals[0] = DAT_00852e44;
            DAT_00852e3c += points;
            req.ids[1] = 1;
            req.vals[1] = DAT_00852e3c;
            req.ids[2] = 2;
            req.vals[2] = (DAT_00852e44 > DAT_00852e40) ? DAT_00852e44 : DAT_00852e40;
        } else
            return;
        req.ids[3] = 12;
        DAT_00852e68++;
        req.vals[3] = DAT_00852e68;
        DAT_00852e60 = DAT_00852e48 + DAT_00852e54 + DAT_00852e3c;
        req.ids[4] = 10;
        req.vals[4] = DAT_00852e60;
        DAT_00852e6c = netscore_calc_ratio(&DAT_00852e34);
        req.ids[5] = 13;
        req.vals[5] = DAT_00852e6c;
    }
    persona_update_entry_stats(0, g_pid, (unsigned int *)&DAT_00852e34);
    res = ((nps_req_fn)p_NPSPutGenericHighScoreData)(&req, CB_NOP, 0);
    (void)res;
}

/* every 0x1e00 ticks asks the server for the stats (npsq cmd 0x19); returns nonzero when the record differs from the globals */
/* 0x510270 */
unsigned int netscore_poll_and_compare_stats(void *rec)
{
    unsigned int now;
    unsigned char *r = rec;

    if (DAT_00852e34 == 0)
        return 0;
    now = (*(unsigned int *)&g_ticks);
    if (DAT_00828fc8 + 0x1e00 <= now) {
        DAT_00828fc8 = now;
        (*(unsigned int *)&g_payload) = g_pid;
        npsq_post_command(0x19, (unsigned int *)((unsigned int *)&g_payload), 0);
    }
    if (DAT_00852e70 == *(int *)(r + 0x28) && *(unsigned char *)(r + 0x24) == (unsigned int)DAT_00852e6c
        && DAT_00852e48 == *(int *)(r + 0x34) && DAT_00852e3c == *(int *)(r + 0x30)
        && *(int *)(r + 0x2c) == DAT_00852e54)
        return *(int *)(r + 0x2c) ^ DAT_00852e54;
    return 1;
}

/* copies the stat globals into the record and stores the win percentage at +0x25 */
/* 0x510350 */
void netscore_store_stats_to_record(void *rec)
{
    unsigned char *r = rec;
    int played, won;

    *(int *)(r + 0x28) = DAT_00852e70;
    r[0x24] = (unsigned char)DAT_00852e6c;
    *(int *)(r + 0x34) = DAT_00852e48;
    *(int *)(r + 0x30) = DAT_00852e3c;
    *(int *)(r + 0x2c) = DAT_00852e54;
    played = (int)(DAT_00852e58 + (DAT_00852e4c + DAT_00852e40));
    won = (int)(DAT_00852e5c + (DAT_00852e50 + DAT_00852e44));
    if (played == 0)
        r[0x25] = 100;
    else
        r[0x25] = (unsigned char)((won * 100) / played);
}

/* uploads a 13-field request with every value zero */
/* 0x510400 */
void netscore_reset_highscore_data(int persona)
{
    NetScoreReq req;
    int res;
    short i;
    int id;

    req_init(&req);
    req.persona = persona;
    req.count = 13;
    id = 1;
    for (i = 0; i < req.count; i++) {
        req.ids[i] = (short)id;
        req.vals[i] = 0;
        id++;
    }
    res = ((nps_req_fn)p_NPSPutGenericHighScoreData)(&req, CB_NOP, 0);
    (void)res;
}

/* completion callback of the get request: on success decodes the fields; status -0x24 also posts npsq cmd 0x1b */
/* 0x5104d0 */
void netscore_highscore_callback(int status, void *req, int unused)
{
    unsigned int stats[16];

    (void)unused;

    memset(stats, 0, sizeof(stats));
    if (status == 0) {
        netscore_copy_fields_to_array(req, stats);
        persona_update_entry_stats(0, *(int *)((char *)req + 0x44), stats);
    } else if (status == -0x24) {
        persona_update_entry_stats(0, *(int *)((char *)req + 0x44), stats);
        (*(unsigned int *)&g_payload) = *(unsigned int *)((char *)req + 0x44);
        npsq_post_command(0x1b, (unsigned int *)((unsigned int *)&g_payload), 0);
    } else {
        persona_update_entry_stats(status, *(int *)((char *)req + 0x44), stats);
    }
}

/* completion callback of the put requests: does nothing */
/* 0x510560 */
void netscore_nop_callback(void)
{
}

/* resp: count at +0x48, field ids (u16) at +0x4e, values at +0x90; out[1 + id] = value */
/* 0x510570 */
void netscore_copy_fields_to_array(void *resp, void *out)
{
    char *rp = resp;
    char *op = out;
    int i;

    for (i = 0; *(short *)(rp + 0x48) > i; i++)
        *(int *)(op + *(short *)(rp + 0x4e + i * 2) * 4 + 4) = *(int *)(rp + 0x90 + i * 4);
}

/* (stats[+8] + stats[+0x20]) / (stats[+0xc] + stats[+0x24]), 0 when the denominator is below 1 */
/* 0x5105d0 */
int netscore_calc_ratio(void *stats)
{
    char *sp = stats;
    int den = *(int *)(sp + 0xc) + *(int *)(sp + 0x24);
    int num = *(int *)(sp + 8) + *(int *)(sp + 0x20);

    if (den < 1)
        return 0;
    return num / den;
}
