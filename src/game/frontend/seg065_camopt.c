/* seg065: camera options screen (camopt_*). */
#include "nfs4.h"


/* menu callback of the "duplicate cameras" message: OK removes the duplicate slots (zeroing them) */
/* 0x4713d0 */
int camopt_camopt_confirm_cb(int button, unsigned char *handled)
{
    *handled = 0;
    if (button == 3) {
        *handled = 1;
        return 0;
    }
    if (button != 1)
        return 0;
    *handled = 1;
    if (ui_get_selected_button() != 0)
        return 0;
    if (g_cam_slot1 == g_cam_slot0)
        g_cam_slot1 = 0;
    if (g_cam_slot0 == g_cam_slot2)
        g_cam_slot2 = g_cam_slot0 ^ g_cam_slot2;
    if (g_cam_slot3 == g_cam_slot0)
        g_cam_slot3 = 0;
    if (g_cam_slot2 == g_cam_slot1)
        g_cam_slot2 = 0;
    if (g_cam_slot1 == g_cam_slot3)
        g_cam_slot3 = g_cam_slot1 ^ g_cam_slot3;
    if (g_cam_slot3 == g_cam_slot2)
        g_cam_slot3 = 0;
    return 3;
}

/* escape handler: two equal nonzero camera slots show a message menu (returns 2), else 3 */
/* 0x4714c0 */
int camopt_camopt_check_duplicates(void)
{
    if ((g_cam_slot0 != 0 && g_cam_slot0 == g_cam_slot1) ||
        (g_cam_slot0 != 0 && g_cam_slot0 == g_cam_slot2) ||
        (g_cam_slot0 != 0 && g_cam_slot0 == g_cam_slot3) ||
        (g_cam_slot1 != 0 && g_cam_slot1 == g_cam_slot2) ||
        (g_cam_slot1 != 0 && g_cam_slot1 == g_cam_slot3) ||
        (g_cam_slot2 != 0 && g_cam_slot2 == g_cam_slot3)) {
        DAT_00689e74 = text_get(0x3fd);
        DAT_00689e6c = text_get(0x32e);
        DAT_00689e70 = text_get(0x2fd);
        ui_show_menu(1, &DAT_00689e74, 2, &DAT_00689e6c, 0, 1, 0, camopt_camopt_confirm_cb);
        return 2;
    }
    return 3;
}

/* 0x4715b0 */
int camopt_nop_ret0_b(void)
{
    return 0;
}

/* save the camera slots, bind the escape handler and the cam buttons (non-alt mode) */
/* 0x4715d0 */
int camopt_camopt_screen_init(MenuScreen *screen)
{
    MenuEntry *e;
    MenuScreen *scr = screen;

    g_bak_slot0 = g_cam_slot0;
    g_bak_slot1 = g_cam_slot1;
    g_bak_slot2 = g_cam_slot2;
    g_bak_slot3 = g_cam_slot3;
    e = ui_find_entry_by_name(scr, "escape");
    if (e != NULL)
        *(void **)PSLOT(MenuEntry, e, 0x84) = (void *)camopt_camopt_check_duplicates;
    e = ui_find_entry_by_name(scr, "assists");
    if (e != NULL)
        *(char **)PSLOT(MenuEntry, e, 0x58) = text_get(0x3be);
    if (g_fe_alt_render_mode == 0) {
        e = ui_find_entry_by_name(scr, "cam1");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera1;
        e = ui_find_entry_by_name(scr, "cam2");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera2;
        e = ui_find_entry_by_name(scr, "cam3");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera3;
        e = ui_find_entry_by_name(scr, "cam4");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera4;
        e = ui_find_entry_by_name(scr, "cam1c");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera1;
        e = ui_find_entry_by_name(scr, "cam2c");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera2;
        e = ui_find_entry_by_name(scr, "cam3c");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera3;
        e = ui_find_entry_by_name(scr, "cam4c");
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)vidwall_select_camera4;
    }
    return 0;
}

/* if all four slots are empty, select camera 1 */
/* 0x471760 */
int camopt_camopt_ensure_default(void)
{
    if (g_cam_slot0 == 0 && g_cam_slot1 == 0 && g_cam_slot2 == 0 && g_cam_slot3 == 0) {
        g_cam_slot0 = 1;
        if (g_fe_alt_render_mode == 0)
            vidwall_select_camera1(0);
    }
    return 0;
}

/* menu selection: CANCEL_CAMERA_OPTIONS restores the saved slots, else apply the camera setup */
/* 0x4717c0 */
int camopt_camopt_on_menu_select(MenuScreen *menu)
{
    int idx;
    MenuEntry *ent;

    /* the original sums two shorts read at menu+0x1a and menu+0x18 */
    idx = *(short *)((char *)menu + 0x1a) + *(short *)((char *)menu + 0x18);
    ent = (MenuEntry *)((char *)((char *)&g_menu_entries) + idx * PSIZE(MenuEntry));
    if (*(int *)ent == 6 && ui_str_list_contains(*(char **)PSLOT(MenuEntry, ent, 0x18), "CANCEL_CAMERA_OPTIONS") != 0) {
        g_cam_slot0 = g_bak_slot0;
        g_cam_slot1 = g_bak_slot1;
        g_cam_slot2 = g_bak_slot2;
        g_cam_slot3 = g_bak_slot3;
        return 0;
    }
    game_init_option_lookup_values();
    camera_build_mode_cycle();
    camera_remember_mode(0, g_mode_next);
    camera_remember_mode(1, g_mode_next);
    if (g_fe_alt_render_mode != 0) {
        camera_set_mode(0, g_mode_next);
        if (g_conntype == 1)
            camera_set_mode(1, g_mode_next);
    }
    return 0;
}
