/* seg033: car picture capture (cardump_*): debug feature that dumps rotating car frames to c:\NN\NNNN.tga. */
#include "nfs4.h"
#include <stdio.h>
#include "plat_io.h"


/* save the current frame as c:\<car>\<base+counter>.tga */
/* 0x441c40 */
void cardump_save_frame_tga(int car_id, int base)
{
    char path[300];

    sprintf(path, "c:\\%02d\\%04d.tga", car_id, base + DAT_00661984);
    DAT_00661984 = DAT_00661984 + 1;
    gfx_set_surface_a();
    tga_save_file(path);
    gfx_reset_surface();
}

/* same for traffic cars: c:\T<id>\<base+counter>.tga */
/* 0x441ca0 */
void cardump_save_traffic_frame_tga(int id, int base)
{
    char path[300];

    sprintf(path, "c:\\T%02d\\%04d.tga", id, base + DAT_00661984);
    DAT_00661984 = DAT_00661984 + 1;
    gfx_set_surface_a();
    tga_save_file(path);
    gfx_reset_surface();
}

/* capture state machine of the P1 car: 3 passes of 32 frames (bases 100, 200, 300), one step per call */
/* 0x441d20 */
void cardump_run_car_capture(void)
{
    char path[300];
    int *id;

    if (g_edit_align != 0) {
        switch (g_cfg_661980) {
        case 0:
            if (DAT_005c3b08 != 0 && DAT_005c3ae9 != 0) {
                g_cfg_661980 = 1;
                DAT_00661978 = 0.0f;
                g_flag_5b04e0 = 1;
                DAT_00661988 = 0;
                DAT_00661984 = 0;
                g_flag_66197c = 0;
                id = cardb_get_id_ptr(g_cur_caridx);
                sprintf(path, "c:\\%02d", *id);
                nfs4_mkdir(path);
                return;
            }
            break;
        case 1:
            g_cfg_661980 = 2;
            return;
        case 2:
            g_cfg_661980 = 1;
            id = cardb_get_id_ptr(g_cur_caridx);
            cardump_save_frame_tga(*id, 100);
            DAT_00661978 = DAT_00661978 + g_step_car;
            DAT_00661988 = DAT_00661988 + 1;
            if (DAT_00661988 > 0x1f) {
                g_cfg_661980 = 3;
                return;
            }
            break;
        case 3:
            g_flag_5b04e0 = 0;
            DAT_00661988 = 0;
            DAT_00661984 = 0;
            g_cfg_661980 = 4;
            DAT_00661978 = 0.0f;
            return;
        case 4:
            g_cfg_661980 = 5;
            return;
        case 5:
            g_cfg_661980 = 4;
            id = cardb_get_id_ptr(g_cur_caridx);
            cardump_save_frame_tga(*id, 200);
            DAT_00661978 = DAT_00661978 + g_step_car;
            DAT_00661988 = DAT_00661988 + 1;
            if (DAT_00661988 > 0x1f) {
                g_flag_5b04e0 = 1;
                DAT_00661978 = 0.0f;
                g_cfg_661980 = 6;
                return;
            }
            break;
        case 6:
            g_flag_5b04e0 = 0;
            g_flag_66197c = 1;
            DAT_00661988 = 0;
            DAT_00661984 = 0;
            g_cfg_661980 = 7;
            DAT_00661978 = 0.0f;
            return;
        case 7:
            g_cfg_661980 = 8;
            return;
        case 8:
            g_cfg_661980 = 7;
            id = cardb_get_id_ptr(g_cur_caridx);
            cardump_save_frame_tga(*id, 300);
            DAT_00661978 = DAT_00661978 + g_step_car;
            DAT_00661988 = DAT_00661988 + 1;
            if (DAT_00661988 > 0x1f) {
                g_flag_5b04e0 = 1;
                DAT_00661978 = 0.0f;
                g_cfg_661980 = 0;
            }
        }
    }
}

/* capture state machine of a traffic car: one pass of 32 frames (base 100) */
/* 0x441fa0 */
void cardump_run_traffic_capture(void)
{
    char path[300];

    if (g_edit_align != 0) {
        if (g_cfg_661980 == 0) {
            if (DAT_005c3b08 != 0) {
                if (DAT_005c3ae9 != 0) {
                    g_cfg_661980 = 1;
                    g_flag_5b04e0 = 1;
                    DAT_00661978 = 0.0f;
                    DAT_00661988 = 0;
                    DAT_00661984 = 0;
                    g_flag_66197c = 0;
                    sprintf(path, "c:\\T%02x", g_track);
                    nfs4_mkdir(path);
                    return;
                }
                return;
            }
        } else {
            if (g_cfg_661980 < 2) {
                g_cfg_661980 = 2;
                return;
            }
            if (g_cfg_661980 != 2)
                return;
            g_cfg_661980 = 1;
            cardump_save_traffic_frame_tga(g_track, 100);
            DAT_00661978 = DAT_00661978 + g_step_traffic;
            DAT_00661988 = DAT_00661988 + 1;
            if (DAT_00661988 > 0x1f) {
                g_cfg_661980 = 0;
                return;
            }
        }
    }
}
