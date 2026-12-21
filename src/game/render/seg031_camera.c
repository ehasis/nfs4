/* seg031: camera mode selection and cycling (camera_*). */
#include "nfs4.h"

/* camera object +8: the car it follows (layout slot, symbols/ptr64/slots.tsv); the camera objects live in the
   data block (0x65a9f0), so the pointer is in its mirror (spec R09b) */
#define CAM_CAR(o) (*(Car **)PSLOT_DATA((char *)(o) + 8))



/* mode id of an object or 0 */
static int cam_mode_of(int *obj)
{
    return obj != 0 ? *obj : 0;
}

/* current mode of a viewer: override if set, else active */
static int cam_cur_mode(int viewer)
{
    if ((&g_cam_obj_a)[viewer] != 0)
        return cam_mode_of((&g_cam_obj_a)[viewer]);
    return cam_mode_of((&g_cam_active)[viewer]);
}

/* sets the active camera of a viewer to the object for mode */
/* 0x43db90 */
void camera_set_mode(int viewer, int mode)
{
    int cur = cam_cur_mode(viewer);

    if (mode != 0x13 && cur != 0x13 && cur != mode)
        (&g_cam_dirty)[viewer] = 1;
    if (mode == 4 || mode == 3 || mode == 6 || mode == 5) {
        if (cur == 0x13) {
            camera_update_mode(mode, viewer);
        } else {
            (&g_cam_busy)[viewer * 2] = 1;
            camera_update_mode(mode, viewer);
            (&g_cam_busy)[viewer * 2] = 0;
        }
    }
    (&g_cam_active)[viewer] = (&g_cam_objs)[mode * 2 + viewer];
}

/* same as camera_set_mode but writes the override slot */
/* 0x43dc80 */
void camera_set_override_mode(int viewer, int mode)
{
    int cur = cam_cur_mode(viewer);
    int ovr = cam_mode_of((&g_cam_obj_a)[viewer]);

    if ((mode != 0 || ovr != 0) && mode != 0x13 && cur != 0x13 && cur != mode)
        (&g_cam_dirty)[viewer] = 1;
    if (mode == 4 || mode == 3 || mode == 6 || mode == 5) {
        (&g_cam_busy)[viewer * 2] = 1;
        camera_update_mode(mode, viewer);
        (&g_cam_busy)[viewer * 2] = 0;
    }
    (&g_cam_obj_a)[viewer] = (&g_cam_objs)[mode * 2 + viewer];
}

/* iterates the 4-entry enabled mode list (static index); returns next nonzero or 0 */
/* 0x43dd90 */
int camera_next_enabled_mode(int restart)
{
    int r = 0;

    if (restart != 0)
        g_mode_iter = 0;
    while (g_mode_iter < 4 && (&g_mode_enabled)[g_mode_iter] == 0)
        g_mode_iter++;
    if (g_mode_iter < 4) {
        r = (&g_mode_enabled)[g_mode_iter];
        g_mode_iter++;
    }
    return r;
}

/* builds the circular successor table of the enabled modes */
/* 0x43dde0 */
void camera_build_mode_cycle(void)
{
    int i, n;
    int cur = camera_next_enabled_mode(1);

    if (cur == 0)
        cur = 2;
    for (i = 0; i < 0x20; i++)
        (&g_mode_next)[i] = cur;
    while ((n = camera_next_enabled_mode(0)) != 0) {
        (&g_mode_next)[cur] = n;
        cur = n;
    }
}

/* 1 if mode appears in the successor table */
/* 0x43de60 */
int camera_mode_in_cycle(int mode)
{
    int i;
    int found = 0;

    for (i = 0; i < 0x20; i++) {
        if (mode == (&g_mode_next)[i])
            found = 1;
    }
    return found;
}

/* remembers mode for viewer if it is part of the cycle */
/* 0x43dea0 */
void camera_remember_mode(int viewer, int mode)
{
    if (camera_mode_in_cycle(mode) != 0)
        (&g_cycle_modes)[viewer] = mode;
}

/* mode id of the override camera, else of the active camera */
/* 0x43ded0 */
int camera_get_mode(unsigned int viewer)
{
    unsigned int v = (g_conntype == 1) ? (viewer & 1) : 0;

    return cam_cur_mode(v);
}

/* advances a viewer to the next camera mode of the cycle */
/* 0x43df50 */
void camera_cycle_next(unsigned int viewer)
{
    unsigned int v = (g_conntype == 1) ? (viewer & 1) : 0;
    int m;

    if ((&g_cam_active)[v] != 0 && *(&g_cam_active)[v] == 0x10)
        return;
    if (g_conntype > 1) {
        if (CAM_CAR((&g_cam_active)[v]) != g_car_ptrs_all[g_local_slot])
            return;
    } else {
        if (CAM_CAR((&g_cam_active)[v]) != (&DAT_00661d10p)[v])
            return;
    }
    if (g_conntype > 1 && (&g_cam_active)[v] != 0 && *(&g_cam_active)[v] == 0x11) {
        camera_set_mode(v, (&g_mode_next)[0]);
    } else if (g_conntype == 1 && (g_car_ptrs_setup_racers[v]->flags & 1) != 0
               && g_car_ptrs_setup_racers[v]->race_state == 3) {
        camera_set_mode(v, (&g_mode_after_finish)[cam_mode_of((&g_cam_active)[v])]);
    } else if ((&g_cam_active)[v] == 0 || *(&g_cam_active)[v] != 0x13) {
        m = (&g_mode_next)[cam_mode_of((&g_cam_active)[v])];
        camera_begin_transition(m, v);
        if ((&g_cam_active)[v] != 0 && *(&g_cam_active)[v] == 0x13) {
            camera_remember_mode(v, m);
            return;
        }
    }
    if ((&g_cam_active)[v] != 0 && *(&g_cam_active)[v] == 0x13)
        camera_set_mode(v, (&g_cam_active)[v][0x170 / 4]);
    if ((&g_cam_active)[v] != 0 && *(&g_cam_active)[v] > 6)
        camera_set_mode(v, (&g_mode_next)[0]);
    if ((&g_cam_active)[v] != 0 && *(&g_cam_active)[v] == 9)
        camera_pick_mode9_path_start(v);
    camera_remember_mode(v, cam_mode_of((&g_cam_active)[v]));
}
