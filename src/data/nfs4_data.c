/* nfs4_data.c: the data sections of nfs4.exe (.idata 0x58f000-0x591000, .data 0x591000-0x5cb000, .bss 0x5cb000-0xa1e400).
   Made by tools/gen_data.py gen from nfs4.exe and its base relocations; since spec R08a T05 a source file edited by
   hand (the generator went; tools/gen_data.py check compared the linked data with nfs4.exe until spec R09c, when the
   i686 build went: the tag i686-final).

   One packed struct, nfs4_data_org (src/include/data/nfs4_data_struct.h), with the original layout (its address
   is original 0x58f000, src/include/re.h NFS4_VA), aligned to 256 bytes (until spec R08c, with Open Watcom, in
   segment NFS4DATA, whose zero .bss tools/mkstatic.py left out of the file). Stage 3d-3b: the fields carry the
   names of symbols/static/datasyms.tsv, typed where
   the type of the name fits, and NFS4_AT below checks at compile time that each one is at its original
   address. Every 32-bit word that the base relocations of nfs4.exe mark is a field: a pointer into the block
   (NFS4D), to a recompiled function (the function itself, declared below with its convention; only its
   address is taken) or to original code that is not recompiled (an absolute number: only the dead tables of
   the old runtime); the RVAs of the import
   tables are NFS4RVA (the descriptors, at the start of the block, stay as data: the build imports only what its
   link imports, spec R03b T07).

   Spec A05: the block has no initializer, so the 4.3 MB of its .bss stay out of the file. The values of the
   initialized part (0x58f000-0x5cb000, 240 KB) are the constant nfs4_data_init, which nfs4_data_ptr_init()
   (nfs4_data_ptr.c, first thing in main) copies to the block. */

#include <stddef.h>
#define NFS4_DATA_NO_NAMES      /* the struct (nfs4_data_fields.h), without the names as macros */
#include "nfs4_data.h"

#define NFS4D(a)    ((void *)((char *)&nfs4_data_org + ((a) - 0x58f000UL)))
/* x86-64: an address cut to 32 bits is not a constant of an initializer. The RVAs of the original's import tables
   were read only by the import traps of the i686 build (sdl_win32.c, until spec R09c); nothing reads them now */
#define NFS4RVA(a)  0U
#define NFS4CD(a)   ((void *)((char *)&nfs4_cdata + ((a) - 0x589990UL)))

/* spec R09b (D21/D31, tools/data_ptr64.py): the initializer of a pointer field: the field is a
   marker (0) and the value goes to the mirror (nfs4_data_ptr.c) */
#define NFS4PI(x)       0
#define NFS4PIA(...)    {0}

void racesnd_ambient_track_10(void);                        /* 0x423630 */
void racesnd_ambient_track_11(void);                        /* 0x423830 */
void racesnd_ambient_track_12(void);                        /* 0x423af0 */
void racesnd_ambient_track_13(void);                        /* 0x423d30 */
void racesnd_ambient_track_14(void);                        /* 0x424160 */
void racesnd_ambient_track_15(void);                        /* 0x424620 */
void racesnd_ambient_track_16(void);                        /* 0x424750 */
void racesnd_ambient_track_17(void);                        /* 0x424a70 */
void racesnd_ambient_track_18(void);                        /* 0x424b40 */
void racesnd_ambient_track_01(void);                        /* 0x424da0 */
void racesnd_ambient_track_00(void);                        /* 0x4252b0 */
void racesnd_ambient_track_04(void);                        /* 0x425770 */
void racesnd_ambient_track_05(void);                        /* 0x425b60 */
void racesnd_ambient_track_02(void);                        /* 0x425e60 */
void racesnd_ambient_track_03(void);                        /* 0x426390 */
void racesnd_ambient_track_06(void);                        /* 0x4266b0 */
void racesnd_ambient_track_07(void);                        /* 0x426960 */
void racesnd_ambient_track_08(void);                        /* 0x426c70 */
void racesnd_ambient_track_09(void);                        /* 0x426fe0 */
void carsel_init_p1(void);                                  /* 0x442370 */
void carsel_update_color_p1(void);                          /* 0x442480 */
void carsel_sync_car_p1(void);                              /* 0x442650 */
void carsel_init_p2(void);                                  /* 0x442690 */
void carsel_update_color_p2(void);                          /* 0x442780 */
void carsel_sync_car_p2(void);                              /* 0x442920 */
void carsel_init_opponent_p1(void);                         /* 0x442c40 */
void carsel_init_opponent_p2(void);                         /* 0x442d10 */
void carsel_set_opponent_car(void);                         /* 0x442e10 */
void cartune_init_screen(void);                             /* 0x444190 */
void cartune_reset_mode(void);                              /* 0x4441f0 */
void carshow_pattern_chase_dot(void);                       /* 0x445e90 */
void carshow_pattern_mirror_chase(void);                    /* 0x445f10 */
void carshow_pattern_mirror_chase_dim(void);                /* 0x445fc0 */
void carshow_pattern_fade_down(void);                       /* 0x446040 */
void carshow_pattern_fade_up(void);                         /* 0x446120 */
void carshow_pattern_fade_up_blend(void);                   /* 0x446200 */
void carshow_pattern_sweep(void);                           /* 0x4462f0 */
void carshow_pattern_rotate_pair(void);                     /* 0x4463e0 */
void carshow_pattern_color_wipe(void);                      /* 0x4464c0 */
void carshow_pattern_pulse_blend(void);                     /* 0x446870 */
void chat_handle_incoming_packet(void);                     /* 0x44f220 */
void exc_dead_filter_453988(void);                          /* 0x453988 */
void exc_dead_filter_453d79(void);                          /* 0x453d79 */
void chatpnl_clear_input(void);                             /* 0x45ee00 */
void chatpnl_return_zero(void);                             /* 0x45ee30 */
void chatpnl_init_screen(void);                             /* 0x45ee50 */
void chatpnl_update(void);                                  /* 0x45f060 */
void chatpnl_exit_screen(void);                             /* 0x45f270 */
void crtier_set_tier_name_text(void);                       /* 0x462600 */
void crtier_refresh_tier_screen(void);                      /* 0x462630 */
void crtier_stub_return0(void);                             /* 0x462810 */
void crtier_sync_selection_and_refresh(void);               /* 0x462890 */
void crtier_select_current_event(void);                     /* 0x462900 */
void crtier_fill_prize_lists(void);                         /* 0x462970 */
void crtier_fill_event_list(void);                          /* 0x462ba0 */
void crtier_show_abandon_confirm(void);                     /* 0x462eb0 */
void crtier_show_enter_tier_prompt(void);                   /* 0x463290 */
void crtier_bind_widget_table(void);                        /* 0x463500 */
void crtier_init_screen(void);                              /* 0x463570 */
void crtier_stop_sound_free_banks(void);                    /* 0x463650 */
void crtier_update_toggle_button_text(void);                /* 0x463680 */
void cr_garag_show_sell_prompt(void);                       /* 0x463f30 */
void cr_garag_bind_widget_table(void);                      /* 0x4641d0 */
void cr_garag_init_screen(void);                            /* 0x4643a0 */
void cr_garag_select_current_car(void);                     /* 0x464410 */
void cr_garag_set_title_and_refresh(void);                  /* 0x464450 */
void crbuy_bind_widget_table(void);                         /* 0x464820 */
void crbuy_init_screen(void);                               /* 0x4648b0 */
void crbuy_sync_selected_car(void);                         /* 0x4649d0 */
void crbuy_refresh_car_info(void);                          /* 0x464a10 */
void crbuy_check_has_cars(void);                            /* 0x464b30 */
void crcirc_update_standings_view(void);                    /* 0x465110 */
void crcirc_bind_widget_table(void);                        /* 0x465180 */
void crcirc_init_screen(void);                              /* 0x4651a0 */
void crcirc_stub_return0(void);                             /* 0x4652a0 */
void crcirc_stub_return0_b(void);                           /* 0x4652c0 */
void crtsel_update_tier_locks(void);                        /* 0x4652e0 */
void crtsel_on_tier_chosen(void);                           /* 0x465380 */
void crtsel_bind_widget_table(void);                        /* 0x465530 */
void crtsel_init_screen(void);                              /* 0x465560 */
void crtsel_cleanup_screen(void);                           /* 0x465a80 */
void crtsel_update_final_button(void);                      /* 0x465ad0 */
void crupg_update_stat_bars(void);                          /* 0x4661c0 */
void crupg_show_buy_prompt(void);                           /* 0x466530 */
void crupg_bind_widget_table(void);                         /* 0x466700 */
void crupg_init_screen(void);                               /* 0x466730 */
void crupg_select_current_car(void);                        /* 0x4667b0 */
void crupg_set_title(void);                                 /* 0x4667e0 */
void ctrlin_joy_button_down(void);                          /* 0x466a70 */
void ctrlin_joy_pov_matches(void);                          /* 0x466ab0 */
void ctrlin_get_axis_value(void);                           /* 0x466b00 */
void ctrlin_key_down(void);                                 /* 0x466c00 */
void ctrlin_binding_active(void);                           /* 0x466c40 */
void ctrlin_stub_return0(void);                             /* 0x466d30 */
void uianim_draw(void);                                     /* 0x46f7a0 */
void uianim_nop_ret0_a(void);                               /* 0x46f8c0 */
void uianim_nop_ret0_b(void);                               /* 0x46f900 */
void uianim_rewind(void);                                   /* 0x46f910 */
void uianim_set_flag1(void);                                /* 0x46f940 */
void uianim_update(void);                                   /* 0x46f960 */
void uianim_ret_arg_a(void);                                /* 0x46fa60 */
void uianim_ret_arg_b(void);                                /* 0x46fa80 */
void uianim_nop_ret0_c(void);                               /* 0x46faa0 */
void audioopt_audio_cb_fix_slot_a(void);                    /* 0x46fb70 */
void audioopt_audio_cycle_slot_a(void);                     /* 0x46fba0 */
void audioopt_audio_cb_fix_slot_b(void);                    /* 0x46fbf0 */
void audioopt_audio_cycle_slot_b(void);                     /* 0x46fc20 */
void audioopt_audio_cb_fix_slot_c(void);                    /* 0x46fc70 */
void audioopt_audio_cycle_slot_c(void);                     /* 0x46fca0 */
void audioopt_audio_restore_slots(void);                    /* 0x46fcf0 */
void audioopt_audio_set_item_table_a(void);                 /* 0x46fd30 */
void audioopt_audio_store_slots(void);                      /* 0x46fd50 */
void audioopt_audio_cb_dedupe_slots(void);                  /* 0x46fd90 */
void audioopt_nop_ret0_a(void);                             /* 0x46fdb0 */
void audioopt_screen_layout_funtxt_a(void);                 /* 0x46fdd0 */
void audioopt_nop_ret0_c(void);                             /* 0x46ffe0 */
void audioopt_nop_ret0_d(void);                             /* 0x470000 */
void audioopt_screen_layout_funtxt_b(void);                 /* 0x470020 */
void audioopt_audio_restore_settings(void);                 /* 0x470230 */
void audioopt_audio_set_item_table_b(void);                 /* 0x4702b0 */
void audioopt_audio_cb_set_slider_cf0(void);                /* 0x4702d0 */
void audioopt_audio_cb_set_slider_cfc(void);                /* 0x470310 */
void audioopt_audio_cb_set_slider_d00(void);                /* 0x470350 */
void audioopt_audio_cb_set_slider_a(void);                  /* 0x4703a0 */
void audioopt_audio_cb_set_slider_b(void);                  /* 0x4703f0 */
void audioopt_audio_cb_get_slider_cf0(void);                /* 0x470430 */
void audioopt_audio_cb_get_slider_cfc(void);                /* 0x470470 */
void audioopt_audio_cb_get_slider_d00(void);                /* 0x4704a0 */
void audioopt_audio_cb_get_slider_d04(void);                /* 0x470500 */
void audioopt_audio_cb_get_slider_d08(void);                /* 0x470560 */
void audioopt_audio_cb_slider_focus_cf0(void);              /* 0x470650 */
void audioopt_audio_cb_slider_focus_cfc(void);              /* 0x4706e0 */
void audioopt_audio_cb_slider_focus_d00(void);              /* 0x470760 */
void audioopt_audio_cb_slider_focus_d04(void);              /* 0x470820 */
void audioopt_audio_cb_slider_focus_d08(void);              /* 0x4708e0 */
void audioopt_audio_screen_enter(void);                     /* 0x470ca0 */
void audioopt_audio_screen_exit(void);                      /* 0x470de0 */
void audioopt_audio_screen_update(void);                    /* 0x470ef0 */
void camopt_nop_ret0_b(void);                               /* 0x4715b0 */
void camopt_camopt_screen_init(void);                       /* 0x4715d0 */
void camopt_camopt_ensure_default(void);                    /* 0x471760 */
void camopt_camopt_on_menu_select(void);                    /* 0x4717c0 */
void career_parse_circuit_name(void);                       /* 0x475e90 */
void career_select_event_slot(void);                        /* 0x475ed0 */
void career_set_handler_table(void);                        /* 0x476190 */
void career_enter_event_results(void);                      /* 0x4761b0 */
void career_stub_ret0_a(void);                              /* 0x4762b0 */
void career_stub_ret0_b(void);                              /* 0x4762d0 */
void career_stub_identity(void);                            /* 0x4762f0 */
void cardb_identity_a(void);                                /* 0x476310 */
void cardb_identity_b(void);                                /* 0x476330 */
void cardb_identity_c(void);                                /* 0x476350 */
void cardb_nop_ret0_c(void);                                /* 0x476370 */
void career_stub_ret0_c(void);                              /* 0x476390 */
void career_stub_ret0_d(void);                              /* 0x4763c0 */
void career_stub_ret0_e(void);                              /* 0x476400 */
void career_stub_ret0_f(void);                              /* 0x476420 */
void career_call_5060d0_ret0(void);                         /* 0x477520 */
void ctrlcfg_draw_screen(void);                             /* 0x478780 */
void ctrlcfg_screen_input_handler(void);                    /* 0x479170 */
void ctrlcfg_init_layout(void);                             /* 0x479580 */
void ctrlcfg_stub_identity(void);                           /* 0x4795e0 */
void ctrlcfg_screen_init(void);                             /* 0x479600 */
void ctrlcfg_update_ok_button(void);                        /* 0x479950 */
void ctrlcfg_screen_enter(void);                            /* 0x4799a0 */
void ctrlcfg_screen_exit(void);                             /* 0x479aa0 */
void ctrlcfg_recv_settings_packet(void);                    /* 0x47a070 */
void colpick_draw(void);                                    /* 0x47b920 */
void colpick_input_handler(void);                           /* 0x47b9c0 */
void colpick_get_cursor_kind(void);                         /* 0x47beb0 */
void colpick_copy_rect_fields(void);                        /* 0x47bf30 */
void colpick_stub_identity(void);                           /* 0x47bf80 */
void colpick_init(void);                                    /* 0x47bfa0 */
void colpick_stub_empty(void);                              /* 0x47c1e0 */
void netmenu_set_flag_ptr(void);                            /* 0x47c1f0 */
void netmenu_setup_screen_update(void);                     /* 0x47d500 */
void netmenu_stub_ret0_a(void);                             /* 0x47d5b0 */
void netmenu_setup_screen_init(void);                       /* 0x47d5d0 */
void netmenu_stub_ret0_b(void);                             /* 0x47d6b0 */
void netmenu_stub_ret0_c(void);                             /* 0x47d6d0 */
void netmenu_stub_ret0_d(void);                             /* 0x47d6e0 */
void netmenu_connection_screen_init(void);                  /* 0x47d700 */
void netmenu_detect_connection_type(void);                  /* 0x47d910 */
void netmenu_stub_ret0_e(void);                             /* 0x47da00 */
void netmenu_join_screen_update(void);                      /* 0x47da20 */
void netmenu_join_screen_init(void);                        /* 0x47daa0 */
void netmenu_stub_ret0_f(void);                             /* 0x47db60 */
void ui_credits_update_photo(void);                         /* 0x47e9e0 */
void ui_credits_screen_init(void);                          /* 0x47ec30 */
void ui_allow_arrow_keys_cb(void);                          /* 0x47ed60 */
void ui_enable_entries_by_state(void);                      /* 0x47ef50 */
void ui_joy_screen_init(void);                              /* 0x47f990 */
void ui_joy_screen_restore_saved(void);                     /* 0x47fb20 */
void ui_save_screen_update(void);                           /* 0x4862c0 */
void ui_save_screen_init(void);                             /* 0x4863f0 */
void ui_return_zero(void);                                  /* 0x4864e0 */
void fesliders_restore_saved(void);                         /* 0x486be0 */
void fesliders_master_changed(void);                        /* 0x486c20 */
void fesliders_set_value1(void);                            /* 0x486ce0 */
void fesliders_set_value0(void);                            /* 0x486d10 */
void fesliders_set_value2(void);                            /* 0x486d40 */
void fesliders_set_value3_exclusive(void);                  /* 0x486d70 */
void fesliders_set_value4_exclusive(void);                  /* 0x486e00 */
void fesliders_refresh_master(void);                        /* 0x486eb0 */
void fesliders_refresh_value1(void);                        /* 0x486ef0 */
void fesliders_refresh_value0(void);                        /* 0x486f30 */
void fesliders_refresh_value2(void);                        /* 0x486f70 */
void fesliders_refresh_value3(void);                        /* 0x486fb0 */
void fesliders_refresh_value4(void);                        /* 0x486ff0 */
void fesliders_set_default_focus(void);                     /* 0x487030 */
void fesliders_screen_init(void);                           /* 0x487050 */
void fesliders_apply_master(void);                          /* 0x4870e0 */
void gfxopt_enable_if_mode_flag_clear(void);                /* 0x487500 */
void gfxopt_hide_if_mode_flag_clear(void);                  /* 0x487550 */
void gfxopt_show_if_setting_is_1(void);                     /* 0x4875a0 */
void gfxopt_disable_if_hw_flag(void);                       /* 0x4875d0 */
void gfxopt_disable_and_hide_if_hw_flag(void);              /* 0x487610 */
void gfxopt_disable_if_not_hw_flag(void);                   /* 0x487630 */
void gfxopt_disable_and_hide_if_not_hw_flag(void);          /* 0x487670 */
void gfxopt_restore_settings(void);                         /* 0x487690 */
void gfxopt_restore_settings_refresh_gamma(void);           /* 0x4876d0 */
void gfxopt_return_zero_a(void);                            /* 0x4879c0 */
void gfxopt_set_default_focus_a(void);                      /* 0x4879e0 */
void gfxopt_snapshot_settings(void);                        /* 0x487a00 */
void gfxopt_refresh_selected_size(void);                    /* 0x487a50 */
void gfxopt_update_option_buttons(void);                    /* 0x487aa0 */
void gfxopt_set_default_focus_b(void);                      /* 0x487b00 */
void gfxopt_gamma_slider_changed(void);                     /* 0x487b20 */
void gfxopt_screen_init(void);                              /* 0x487bc0 */
void gfxopt_return_zero_b(void);                            /* 0x487c30 */
void grid_draw(void);                                       /* 0x48a170 */
void grid_key_handler(void);                                /* 0x48acd0 */
void grid_update_screen_rect(void);                         /* 0x48aef0 */
void grid_load_style_images_cb(void);                       /* 0x48af20 */
void grid_init_defaults(void);                              /* 0x48af50 */
void grid_cb_return_zero(void);                             /* 0x48b050 */
void grid_clear_rows_cb(void);                              /* 0x48b090 */
void grid_free_cb(void);                                    /* 0x48b0c0 */
void grid_test_toggle_border(void);                         /* 0x48b1c0 */
void grid_test_toggle_row_lines(void);                      /* 0x48b1f0 */
void grid_test_toggle_scrollbar(void);                      /* 0x48b220 */
void grid_test_toggle_sortable(void);                       /* 0x48b270 */
void grid_test_cycle_select_mode(void);                     /* 0x48b2c0 */
void grid_test_toggle_header(void);                         /* 0x48b320 */
void grid_test_add_column(void);                            /* 0x48b360 */
void grid_test_relayout(void);                              /* 0x48b4d0 */
void grid_test_relayout_if_cols(void);                      /* 0x48b510 */
void grid_test_fill_rows(void);                             /* 0x48b550 */
void grid_cb_return_zero_b(void);                           /* 0x48b630 */
void grid_test_bind_instance(void);                         /* 0x48b650 */
void grid_cb_return_zero_c(void);                           /* 0x48b680 */
void grid_test_set_flag_on_entries(void);                   /* 0x48b6a0 */
void grid_cb_return_zero_d(void);                           /* 0x48b700 */
void hudopt_screen_init(void);                              /* 0x48b720 */
void hudopt_cancel_handler(void);                           /* 0x48bf10 */
void hudopt_layout_images(void);                            /* 0x48c220 */
void hudopt_p1_screen_init(void);                           /* 0x48d1a0 */
void hudopt_p1_apply(void);                                 /* 0x48d5c0 */
void hudopt_p2_screen_init(void);                           /* 0x48da70 */
void hudopt_p2_apply(void);                                 /* 0x48dd50 */
void trksel_update_label_text(void);                        /* 0x48e060 */
void trksel_enable_by_game_mode_a(void);                    /* 0x48e0a0 */
void trksel_disable_if_mode_1_2_4(void);                    /* 0x48e0f0 */
void trksel_update_description_speech(void);                /* 0x48e130 */
void trksel_set_screen_data(void);                          /* 0x48e290 */
void trksel_reset_description_state(void);                  /* 0x48e2b0 */
void trksel_screen_init(void);                              /* 0x48e3e0 */
void setupscr_enable_and_show_entry(void);                  /* 0x48f850 */
void setupscr_disable_if_mode_1_or_2(void);                 /* 0x48f870 */
void setupscr_disable_and_hide_if_mode_1_or_2(void);        /* 0x48f8a0 */
void setupscr_show_message_a(void);                         /* 0x48f8d0 */
void setupscr_show_message_b(void);                         /* 0x48f900 */
void setupscr_pre_update_a(void);                           /* 0x48f930 */
void setupscr_set_screen_data_a(void);                      /* 0x48fa00 */
void setupscr_update_screen_a(void);                        /* 0x48fb30 */
void setupscr_stub_return_0_a(void);                        /* 0x48fdf0 */
void setupscr_pre_update_b(void);                           /* 0x48fe10 */
void setupscr_set_screen_data_b(void);                      /* 0x48fe80 */
void setupscr_update_screen_b(void);                        /* 0x48fea0 */
void setupscr_stub_return_0_b(void);                        /* 0x4900e0 */
void menu_panel_refresh(void);                              /* 0x493ce0 */
void menu_panel_cleanup(void);                              /* 0x493d90 */
void menu_panel_init(void);                                 /* 0x493de0 */
void menu_panel_exit(void);                                 /* 0x493f60 */
void menu_panel_draw(void);                                 /* 0x493fb0 */
void menu_panel_key(void);                                  /* 0x4940b0 */
void menu_panel_layout(void);                               /* 0x4943e0 */
void menu_stub_return_0(void);                              /* 0x4945b0 */
void menu_panel_update(void);                               /* 0x4945e0 */
void fxpart_stub_return_arg_a(void);                        /* 0x494e30 */
void fxpart_clear_all_a(void);                              /* 0x494e50 */
void fxpart_stub_return_arg_b(void);                        /* 0x494e80 */
void fxpart_clear_all_b(void);                              /* 0x494ea0 */
void fxpart_screen_update_draw(void);                       /* 0x494ed0 */
void pause_screen_init(void);                               /* 0x4959e0 */
void pause_screen_init_save_replay(void);                   /* 0x495ff0 */
void pause_stub_return_0_496060(void);                      /* 0x496060 */
void pause_screen_init_flagged_entry(void);                 /* 0x496080 */
void pause_stub_return_0_4960c0(void);                      /* 0x4960c0 */
void pause_controls_screen_init(void);                      /* 0x496120 */
void pause_controls_screen_exit(void);                      /* 0x4961c0 */
void pause_graphics_screen_init(void);                      /* 0x496260 */
void pause_update_proj_tex_entry(void);                     /* 0x4963b0 */
void pause_graphics_cancel_cb(void);                        /* 0x496400 */
void pause_stub_return_0_4964b0(void);                      /* 0x4964b0 */
void pause_stub_return_0_4964d0(void);                      /* 0x4964d0 */
void barw_draw_bar(void);                                   /* 0x496d90 */
void barw_hit_test(void);                                   /* 0x497210 */
void barw_stub_return_0_497240(void);                       /* 0x497240 */
void barw_stub_return_0_497280(void);                       /* 0x497280 */
void barw_init_widget(void);                                /* 0x4972a0 */
void barw_set_default_size(void);                           /* 0x4972e0 */
void barw_tick_animation(void);                             /* 0x497380 */
void barw_identity_497400(void);                            /* 0x497400 */
void barw_identity_497420(void);                            /* 0x497420 */
void results_screen_update_cb(void);                        /* 0x499910 */
void results_screen_init(void);                             /* 0x499c20 */
void results_call_00526630(void);                           /* 0x49a470 */
void results_update_delete_button(void);                    /* 0x49aef0 */
void results_records_screen_init(void);                     /* 0x49be40 */
void results_save_records_cb(void);                         /* 0x49bfe0 */
void fe_repair_set_object_data(void);                       /* 0x49d4b0 */
void fe_repair_screen_reinit(void);                         /* 0x49d4d0 */
void fe_repair_screen_init(void);                           /* 0x49d520 */
void fe_repair_free_3d_state(void);                         /* 0x49d550 */
void fe_repair_update_animations(void);                     /* 0x49d5a0 */
void fe_set_entry_flag1_if_enabled(void);                   /* 0x4a06b0 */
void fe_show_network_dialog(void);                          /* 0x4a12b0 */
void fe_start_save_flow(void);                              /* 0x4a1380 */
void fe_open_slot_menu_mode0(void);                         /* 0x4a13c0 */
void fe_open_slot_menu_mode1(void);                         /* 0x4a1410 */
void fe_set_object_data_table(void);                        /* 0x4a1460 */
void fe_screen_init_reset_idle(void);                       /* 0x4a1480 */
void fe_screen_update_idle_demo(void);                      /* 0x4a14d0 */
void fe_screen_show_driver_list(void);                      /* 0x4a17d0 */
void fe_set_entry_draw_data(void);                          /* 0x4a1f30 */
void fe_showcase_screen_init(void);                         /* 0x4a1f50 */
void fe_showcase_screen_update(void);                       /* 0x4a2010 */
void fe_showcase_screen_exit(void);                         /* 0x4a20e0 */
void fe_slides_screen_init(void);                           /* 0x4a21c0 */
void fe_scroll_cutouts_update(void);                        /* 0x4a2530 */
void fe_screen_noop_a(void);                                /* 0x4a2650 */
void fe_compare2_screen_init(void);                         /* 0x4a2670 */
void fe_compare_screen_init(void);                          /* 0x4a26e0 */
void fe_compare_screen_update(void);                        /* 0x4a27f0 */
void fe_compare2_screen_update(void);                       /* 0x4a2860 */
void fe_screen_noop_b(void);                                /* 0x4a28d0 */
void fe_draw_compare_stat_bars(void);                       /* 0x4a2b70 */
void fe_return_arg_b(void);                                 /* 0x4a3080 */
void fe_load_compare_images(void);                          /* 0x4a30a0 */
void fe_zoom_slider_init(void);                             /* 0x4a3180 */
void fe_screen_noop_c(void);                                /* 0x4a31c0 */
void fe_screen_noop_d(void);                                /* 0x4a31e0 */
void fe_glam_screen_exit(void);                             /* 0x4a3330 */
void fe_glam_screen_init(void);                             /* 0x4a3360 */
void fe_textbox_draw(void);                                 /* 0x4a5aa0 */
void fe_textbox_input(void);                                /* 0x4a5ea0 */
void fe_textbox_init_scrollbar_rect(void);                  /* 0x4a6160 */
void fe_return_arg_d(void);                                 /* 0x4a61e0 */
void fe_lookup_icon_ids(void);                              /* 0x4a6200 */
void fe_return_arg_c(void);                                 /* 0x4a6260 */
void fe_free_buffer_if_set(void);                           /* 0x4a6280 */
void evdesc_start_intro_speech(void);                       /* 0x4a69f0 */
void evdesc_screen_init(void);                              /* 0x4a6a50 */
void evdesc_screen_exit(void);                              /* 0x4a6b00 */
void colorsel_draw(void);                                   /* 0x4a6f90 */
void colorsel_update(void);                                 /* 0x4a7470 */
void colorsel_return_arg_a(void);                           /* 0x4a75d0 */
void colorsel_init(void);                                   /* 0x4a75f0 */
void colorsel_input(void);                                  /* 0x4a7860 */
void colorsel_layout(void);                                 /* 0x4a7a60 */
void colorsel_return_arg_b(void);                           /* 0x4a7b00 */
void dpad_draw(void);                                       /* 0x4a7e10 */
void dpad_input(void);                                      /* 0x4a7f60 */
void dpad_get_cursor_mode(void);                            /* 0x4a8000 */
void dpad_layout(void);                                     /* 0x4a8020 */
void dpad_return_arg_a(void);                               /* 0x4a8080 */
void dpad_return_arg_b(void);                               /* 0x4a80a0 */
void dpad_load_images(void);                                /* 0x4a80c0 */
void uiedit_int_draw(void);                                 /* 0x4a8480 */
void uiedit_int_key(void);                                  /* 0x4a8690 */
void uiedit_int_layout(void);                               /* 0x4a88a0 */
void uiedit_int_init(void);                                 /* 0x4a8960 */
void uiedit_int_exit(void);                                 /* 0x4a8980 */
void uiedit_str_draw(void);                                 /* 0x4a89e0 */
void uiedit_str_key(void);                                  /* 0x4a8b40 */
void uiedit_str_layout(void);                               /* 0x4a8d50 */
void uiedit_str_init(void);                                 /* 0x4a8de0 */
void uiedit_str_exit(void);                                 /* 0x4a8e40 */
void uiedit_byte_draw(void);                                /* 0x4a8ec0 */
void uiedit_byte_key(void);                                 /* 0x4a9110 */
void uiedit_byte_layout(void);                              /* 0x4a92f0 */
void uiedit_byte_init(void);                                /* 0x4a93d0 */
void uiedit_byte_exit(void);                                /* 0x4a93f0 */
void uiedit_float_draw(void);                               /* 0x4a9450 */
void uiedit_float_key(void);                                /* 0x4a96d0 */
void uiedit_float_layout(void);                             /* 0x4a9890 */
void uiedit_float_init(void);                               /* 0x4a9960 */
void uiedit_float_exit(void);                               /* 0x4a9980 */
void uiedit_scaled_draw(void);                              /* 0x4a99e0 */
void uiedit_scaled_key(void);                               /* 0x4a9c90 */
void uiedit_scaled_layout(void);                            /* 0x4a9e90 */
void uiedit_scaled_init(void);                              /* 0x4a9f50 */
void uiedit_scaled_exit(void);                              /* 0x4a9f70 */
void fewid_set_assist_entries_flags(void);                  /* 0x4aa640 */
void fewid_panel_draw(void);                                /* 0x4aa970 */
void fewid_stub_ret0_4aabf0(void);                          /* 0x4aabf0 */
void fewid_stub_ret_arg_4aac20(void);                       /* 0x4aac20 */
void fewid_stub_ret_arg_4aac40(void);                       /* 0x4aac40 */
void fewid_label_draw(void);                                /* 0x4aac80 */
void fewid_label_layout(void);                              /* 0x4ab210 */
void fewid_stub_ret_arg_4ab260(void);                       /* 0x4ab260 */
void fewid_image_init_flags(void);                          /* 0x4ab280 */
void fewid_image_draw(void);                                /* 0x4ab2c0 */
void fewid_image_layout_50x50(void);                        /* 0x4ab420 */
void fewid_stub_ret_arg_4ab470(void);                       /* 0x4ab470 */
void fewid_image_load(void);                                /* 0x4ab490 */
void fewid_button_draw(void);                               /* 0x4ab8c0 */
void fewid_get_focus_code(void);                            /* 0x4aca30 */
void fewid_button_key(void);                                /* 0x4aca70 */
void fewid_button_layout(void);                             /* 0x4acc60 */
void fewid_button_update(void);                             /* 0x4ad2b0 */
void fewid_stub_ret_arg_4ad3c0(void);                       /* 0x4ad3c0 */
void fewid_button_init(void);                               /* 0x4ad3e0 */
void fewid_slide_panel_update(void);                        /* 0x4adad0 */
void fewid_dropdown_draw(void);                             /* 0x4adc30 */
void fewid_dropdown_edge_scroll(void);                      /* 0x4ae6b0 */
void fewid_stub_ret_arg_4ae760(void);                       /* 0x4ae760 */
void fewid_dropdown_init(void);                             /* 0x4ae780 */
void fewid_dropdown_key(void);                              /* 0x4ae8f0 */
void fewid_dropdown_layout(void);                           /* 0x4aee90 */
void fewid_checkbox_draw(void);                             /* 0x4af000 */
void fewid_checkbox_key(void);                              /* 0x4af130 */
void fewid_stub_ret_arg_4af190(void);                       /* 0x4af190 */
void fewid_checkbox_layout(void);                           /* 0x4af1b0 */
void fewid_caption_box_draw(void);                          /* 0x4af240 */
void fewid_stub_ret_arg_4af2f0(void);                       /* 0x4af2f0 */
void fewid_gamelist_init(void);                             /* 0x4af310 */
void fewid_stub_ret_arg_4af3d0(void);                       /* 0x4af3d0 */
void fewid_gamelist_free(void);                             /* 0x4af3f0 */
void fewid_gamelist_draw(void);                             /* 0x4af450 */
void fewid_stub_ret0_4af780(void);                          /* 0x4af780 */
void fewid_gamelist_click(void);                            /* 0x4af7a0 */
void fewid_gamelist_layout(void);                           /* 0x4afed0 */
void fewid_popuplist_draw(void);                            /* 0x4b0080 */
void fewid_popuplist_edge_scroll(void);                     /* 0x4b0d60 */
void fewid_snap_pos_if_flag80(void);                        /* 0x4b0e40 */
void fewid_popuplist_init(void);                            /* 0x4b0ea0 */
void fewid_popuplist_key(void);                             /* 0x4b10b0 */
void fewid_popuplist_layout(void);                          /* 0x4b1850 */
void carview_draw(void);                                    /* 0x4b2290 */
void carview_key(void);                                     /* 0x4b24b0 */
void carview_get_state_code(void);                          /* 0x4b25c0 */
void carview_layout(void);                                  /* 0x4b2600 */
void carview_stub_ret_arg_4b2650(void);                     /* 0x4b2650 */
void carview_stub_ret_arg_4b2670(void);                     /* 0x4b2670 */
void carview_init(void);                                    /* 0x4b2690 */
void txtlist_draw(void);                                    /* 0x4b2750 */
void txtlist_key(void);                                     /* 0x4b2e10 */
void txtlist_layout(void);                                  /* 0x4b2fa0 */
void txtlist_stub_ret_arg_4b3000(void);                     /* 0x4b3000 */
void txtlist_stub_ret_arg_4b3020(void);                     /* 0x4b3020 */
void txtlist_init(void);                                    /* 0x4b3040 */
void txtlist_free(void);                                    /* 0x4b3090 */
void car3d_load_3dobj_archive(void);                        /* 0x4b32c0 */
void car3d_create_light_textures(void);                     /* 0x4b3320 */
void car3d_free_3dobj_archive(void);                        /* 0x4b34e0 */
void car3d_clear_light_textures(void);                      /* 0x4b3520 */
void car3d_update(void);                                    /* 0x4b64f0 */
void car3d_return_zero(void);                               /* 0x4b6760 */
void car3d_get_load_mode(void);                             /* 0x4b67a0 */
void car3d_update_bounds(void);                             /* 0x4b6820 */
void car3d_return_arg(void);                                /* 0x4b68e0 */
void car3d_init_widget(void);                               /* 0x4b6900 */
void car3d_return_arg2(void);                               /* 0x4b6cf0 */
void car3d_close_widget(void);                              /* 0x4b6d10 */
void slider_draw(void);                                     /* 0x4bc880 */
void slider_update_layout(void);                            /* 0x4bc940 */
void slider_handle_key(void);                               /* 0x4bca90 */
void slider_update_bounds(void);                            /* 0x4bcaf0 */
void slider_return_arg(void);                               /* 0x4bcb30 */
void slider_stub_nop(void);                                 /* 0x4bcb50 */
void slider_snap_position(void);                            /* 0x4bcb70 */
void slider_init(void);                                     /* 0x4bcbb0 */
void standings_draw(void);                                  /* 0x4bd440 */
void standings_return_arg(void);                            /* 0x4be200 */
void standings_init(void);                                  /* 0x4be220 */
void standings_stub_nop(void);                              /* 0x4be3a0 */
void standings_layout(void);                                /* 0x4be3b0 */
void standings_handle_key(void);                            /* 0x4be620 */
void standings_return_zero_a(void);                         /* 0x4beb00 */
void standings_popup_draw(void);                            /* 0x4beb60 */
void standings_popup_return_arg(void);                      /* 0x4bf2e0 */
void standings_popup_load_images(void);                     /* 0x4bf300 */
void standings_popup_return_arg2(void);                     /* 0x4bf400 */
void standings_popup_layout(void);                          /* 0x4bf420 */
void standings_popup_handle_key(void);                      /* 0x4bf6a0 */
void standings_popup_return_zero2(void);                    /* 0x4bfaa0 */
void ctrlpreset_apply_device_a(void);                       /* 0x4e05d0 */
void ctrlpreset_apply_device_b(void);                       /* 0x4e06c0 */
void ctrlpreset_apply_device_c(void);                       /* 0x4e0790 */
void ctrlpreset_apply_device_d(void);                       /* 0x4e0890 */
void ctrlpreset_apply_device_e(void);                       /* 0x4e0980 */
void ctrlpreset_apply_device_f(void);                       /* 0x4e0a90 */
void ctrlpreset_apply_device_g(void);                       /* 0x4e0b90 */
void ctrlpreset_apply_device_h(void);                       /* 0x4e0c90 */
void ctrlpreset_apply_device_i(void);                       /* 0x4e0d30 */
void ctrlpreset_apply_device_j(void);                       /* 0x4e0e40 */
void ctrlpreset_apply_device_k(void);                       /* 0x4e0f40 */
void ctrlpreset_apply_device_l(void);                       /* 0x4e1030 */
void ctrlpreset_apply_device_m(void);                       /* 0x4e1130 */
void ctrlpreset_apply_device_n(void);                       /* 0x4e1250 */
void listbox_stub_noop_a(void);                             /* 0x4e5980 */
void listbox_stub_noop_b(void);                             /* 0x4e5990 */
void listbox_init(void);                                    /* 0x4e59a0 */
void listbox_stub_noop_c(void);                             /* 0x4e5b90 */
void listbox_draw(void);                                    /* 0x4e5ba0 */
void listbox_input_handler(void);                           /* 0x4e5de0 */
void listbox_update_bounds(void);                           /* 0x4e6320 */
void menucom_on_car_attrs_packet(void);                     /* 0x4eae90 */
void menucom_on_session_options_packet(void);               /* 0x4eaf00 */
void menucom_on_player_info_packet(void);                   /* 0x4eaf70 */
void menucom_on_car_header_host(void);                      /* 0x4eb050 */
void menucom_on_car_header_client(void);                    /* 0x4eb100 */
void menucom_on_car_chunk_host(void);                       /* 0x4eb1b0 */
void menucom_on_car_chunk_client(void);                     /* 0x4eb1e0 */
void net_store_pending_guid(void);                          /* 0x4f2270 */
void packet_on_session_info(void);                          /* 0x4fbdc0 */
void packet_on_ack(void);                                   /* 0x4fc260 */
void packet_on_connect_request(void);                       /* 0x4fc370 */
void packet_on_version_message(void);                       /* 0x4fc5b0 */
void packet_update_latency(void);                           /* 0x4fc620 */
void evpanel_cb_return_0(void);                             /* 0x505460 */
void evpanel_init_screen(void);                             /* 0x5055b0 */
void evpanel_reinit_screen(void);                           /* 0x505610 */
void evpanel_update_texts(void);                            /* 0x5056c0 */
void evpanel_fill_repair_list(void);                        /* 0x505820 */
void evpanel_fill_car_stat_rows(void);                      /* 0x505970 */
void evpanel_fill_car_info_list(void);                      /* 0x505a60 */
void evpanel_fill_event_list(void);                         /* 0x505c00 */
void evpanel_fill_trophy_list(void);                        /* 0x505d70 */
void evpanel_page_button_cb(void);                          /* 0x505f10 */
void pres3d_cb_return_0(void);                              /* 0x506380 */
void pres3d_init_screen(void);                              /* 0x5063a0 */
void pres3d_cb_return_0_b(void);                            /* 0x506450 */
void pres3d_finish_speech(void);                            /* 0x506470 */
void logon_screen_init(void);                               /* 0x5139c0 */
void logon_stub_return_0_a(void);                           /* 0x513ae0 */
void logon_stub_return_0_b(void);                           /* 0x513af0 */
void persona_screen_init(void);                             /* 0x513f70 */
void persona_screen_update(void);                           /* 0x514070 */
void persona_screen_free(void);                             /* 0x514150 */
void lobby_screen_setup(void);                              /* 0x514e50 */
void lobby_list_update_buttons(void);                       /* 0x514f50 */
void lobby_screen_free_buffer(void);                        /* 0x514fc0 */
void lobby_screen_init(void);                               /* 0x515450 */
void lobby_screen_update(void);                             /* 0x5155e0 */
void lobby_screen_free(void);                               /* 0x515660 */
void room_screen_init(void);                                /* 0x516170 */
void room_screen_update(void);                              /* 0x5162c0 */
void room_noop_ret0(void);                                  /* 0x516330 */
void npsq_cmd_login(void);                                  /* 0x517aa0 */
void npsq_cmd_logout(void);                                 /* 0x517b30 */
void npsq_cmd_enum_personas(void);                          /* 0x517ba0 */
void npsq_cmd_create_persona(void);                         /* 0x517c50 */
void npsq_cmd_select_persona(void);                         /* 0x517ce0 */
void npsq_cmd_delete_persona(void);                         /* 0x517d70 */
void npsq_cmd_logout_persona(void);                         /* 0x517db0 */
void npsq_cmd_connect_lobby(void);                          /* 0x517e10 */
void npsq_cmd_disconnect_lobby(void);                       /* 0x517f70 */
void npsq_cmd_connect_room_server(void);                    /* 0x517fe0 */
void npsq_cmd_update_room_list(void);                       /* 0x518060 */
void npsq_cmd_disconnect_room_server(void);                 /* 0x5180a0 */
void npsq_cmd_create_room(void);                            /* 0x518100 */
void npsq_cmd_join_room(void);                              /* 0x518240 */
void npsq_cmd_leave_room(void);                             /* 0x5182c0 */
void npsq_cmd_change_room_info(void);                       /* 0x518330 */
void npsq_cmd_update_room_user_list_a(void);                /* 0x5183b0 */
void npsq_cmd_update_room_user_list_b(void);                /* 0x5183f0 */
void npsq_cmd_room_ready_player(void);                      /* 0x518430 */
void npsq_cmd_change_user_info(void);                       /* 0x518480 */
void npsq_cmd_start_game_server(void);                      /* 0x518510 */
void npsq_cmd_connect_game_server(void);                    /* 0x518550 */
void npsq_cmd_disconnect_game_server(void);                 /* 0x518750 */
void npsq_cmd_forward_50fe20(void);                         /* 0x5187c0 */
void npsq_cmd_forward_50ff10(void);                         /* 0x5187e0 */
void npsq_cmd_forward_50ff60(void);                         /* 0x518800 */
void npsq_cmd_forward_510400(void);                         /* 0x518830 */
void npsq_cmd_enum_buddies(void);                           /* 0x518850 */
void npsq_cmd_add_buddy(void);                              /* 0x518900 */
void npsq_cmd_remove_buddy(void);                           /* 0x518990 */
void npsq_cmd_get_lobby_user_info(void);                    /* 0x5189f0 */
void npsq_cmd_measure_latency(void);                        /* 0x518a60 */
void npsq_cmd_abort_push(void);                             /* 0x518b10 */
void npsq_cmd_nop_a(void);                                  /* 0x518b30 */
void npsq_cmd_nop_b(void);                                  /* 0x518b40 */
void scrollbar_clear_callback(void);                        /* 0x51a9a0 */
void scrollbar_cb_nop_a(void);                              /* 0x51a9c0 */
void scrollbar_init(void);                                  /* 0x51a9d0 */
void scrollbar_cb_nop_b(void);                              /* 0x51ace0 */
void scrollbar_draw(void);                                  /* 0x51acf0 */
void scrollbar_key_handler(void);                           /* 0x51af50 */
void scrollbar_sync_rects(void);                            /* 0x51b1c0 */
void netstart_store_peer_info(void);                        /* 0x51b460 */
void netsetup_handle_pause_packet(void);                    /* 0x51d380 */
void netsetup_recv_setup_chunk(void);                       /* 0x51da00 */
void netsetup_recv_input(void);                             /* 0x51db80 */
void netsync_on_car_state_packet(void);                     /* 0x523ca0 */
void netsync_on_finish_packet(void);                        /* 0x523e90 */
void netsync_on_car_data_packet(void);                      /* 0x5240a0 */
void font_draw_dropdown_list(void);                         /* 0x52e5e0 */
void font_unused_return_zero(void);                         /* 0x52ec10 */
void font_unused_identity(void);                            /* 0x52ec20 */
void font_init_dropdown_list(void);                         /* 0x52ec40 */
void font_dropdown_handle_key(void);                        /* 0x52edb0 */
void font_layout_menu_buttons(void);                        /* 0x52f310 */
void vidwall_return_arg_a(void);                            /* 0x541900 */
void vidwall_init_screen(void);                             /* 0x541920 */
void vidwall_return_arg_b(void);                            /* 0x541d10 */
void vidwall_close_movies(void);                            /* 0x541d30 */
void vidwall_update(void);                                  /* 0x541d50 */
void rt_nop_stub(void);                                     /* 0x546bb0 */
void __stdcall win_msg_handler_find(int);                   /* 0x54dac0 */
void __stdcall win_msg_handler_set(int, int);               /* 0x54db30 */
void win_get_hwnd(void);                                    /* 0x54f8c0 */
void gfx_copy_row4_dword(void);                             /* 0x5519c0 */
void gfx_copy_row16_dword(void);                            /* 0x5519d0 */
void gfx_copy_rgb_a(void);                                  /* 0x5519e0 */
void gfx_copy_row32_dword(void);                            /* 0x551a00 */
void gfx_copy_row4_aligned(void);                           /* 0x551a10 */
void gfx_copy_row16_aligned(void);                          /* 0x551a20 */
void gfx_copy_rgb_b(void);                                  /* 0x551a30 */
void gfx_copy_row32_aligned(void);                          /* 0x551a50 */
void gfx_copy_row4_fpu(void);                               /* 0x551a60 */
void gfx_copy_row16_fpu(void);                              /* 0x551a70 */
void gfx_copy_rgb_c(void);                                  /* 0x551a80 */
void gfx_copy_row32_fpu(void);                              /* 0x551aa0 */
void gfx_copy_row4_mmx(void);                               /* 0x551ab0 */
void gfx_copy_row16_mmx(void);                              /* 0x551ac0 */
void gfx_copy_rgb_d(void);                                  /* 0x551ad0 */
void gfx_copy_row32_mmx(void);                              /* 0x551af0 */
void gfx_merge_4bpp_nonzero(void);                          /* 0x551bd0 */
void gfx_copy_8bpp_skip_ff(void);                           /* 0x551c40 */
void gfx_copy_16bpp_skip_zero(void);                        /* 0x551c60 */
void gfx_copy_24bpp_skip_zero(void);                        /* 0x551c90 */
void gfx_copy_32bpp_skip_alpha0(void);                      /* 0x551ce0 */
void kbd_get_char_pass(void);                               /* 0x551ff0 */
void sfsoft_create_font_obj(void);                          /* 0x555090 */
void sfsoft_set_font_palette(void);                         /* 0x5550b0 */
void sfsoft_free_font_obj(void);                            /* 0x555120 */
void sfsoft_set_surface(void);                              /* 0x555140 */
void sfsoft_draw_quads(void);                               /* 0x555150 */
void sfsoft_alloc(void);                                    /* 0x555210 */
void sfsoft_mem_free(void);                                 /* 0x555230 */
void blit_copy_half(void);                                  /* 0x555860 */
void blit_copy_8bpp(void);                                  /* 0x555870 */
void blit_copy_16bpp(void);                                 /* 0x555880 */
void blit_copy_24bpp(void);                                 /* 0x555890 */
void blit_copy_32bpp(void);                                 /* 0x5558b0 */
void netconn_add_registration(void);                        /* 0x5577b0 */
void netconn_remove_registration(void);                     /* 0x557870 */
void netconn_cb_557950(void);                               /* 0x557950 */
void netconn_provider_query_48(void);                       /* 0x557970 */
void netconn_provider_query_4c_scaled(void);                /* 0x557990 */
void netconn_receive_dispatch(void);                        /* 0x5579b0 */
void netconn_send_with_backoff(void);                       /* 0x557a60 */
void ipx_create_socket_object(void);                        /* 0x557b10 */
void ipx_get_field_38(void);                                /* 0x557c00 */
void ipx_start_advertise_for_conn(void);                    /* 0x557c10 */
void ipx_set_advert_name_and_broadcast(void);               /* 0x557c30 */
void ipx_cb_557c50(void);                                   /* 0x557c50 */
void ipx_parse_address(void);                               /* 0x557c60 */
void ipx_format_address(void);                              /* 0x557ce0 */
void ipx_address_equal(void);                               /* 0x557d50 */
void ipx_stop_advertise(void);                              /* 0x558470 */
void tcp_connect(void);                                     /* 0x558c40 */
void tcp_send_message(void);                                /* 0x558ff0 */
void tcp_send_queue_empty(void);                            /* 0x5590c0 */
void tcp_drv_ret1(void);                                    /* 0x5590d0 */
void tcp_drv_ret0(void);                                    /* 0x5590e0 */
void tcp_disconnect(void);                                  /* 0x5590f0 */
void tcp_open_session(void);                                /* 0x5591d0 */
void tcp_close_session(void);                               /* 0x559280 */
void tcp_netconn_open(void);                                /* 0x5592d0 */
void tcp_return_zero(void);                                 /* 0x5592f0 */
void tcp_startup(void);                                     /* 0x559300 */
void tcp_shutdown(void);                                    /* 0x559380 */
void tcp_listener_create(void);                             /* 0x5593b0 */
void tcp_listener_destroy(void);                            /* 0x559500 */
void tcp_get_listener_port(void);                           /* 0x559570 */
void tcp_resolve_host(void);                                /* 0x559580 */
void tcp_format_address(void);                              /* 0x559660 */
void tcp_address_equal(void);                               /* 0x5596d0 */
void tcp_get_local_address(void);                           /* 0x559700 */
void tcp_set_send_idle_callback(void);                      /* 0x559740 */
void vid_inc_counter(void);                                 /* 0x55af80 */
void thfont_update_texture(void);                           /* 0x55b4f0 */
void thfont_create_texture(void);                           /* 0x55b700 */
void thfont_mem_free(void);                                 /* 0x55b750 */
void thrash_bind_texture(void);                             /* 0x55b760 */
void thrash_draw_quadmesh_scaled(void);                     /* 0x55b780 */
void thrash_font_alloc(void);                               /* 0x55b820 */
void modem_connect(void);                                   /* 0x55f130 */
void modem_link_cancel(void);                               /* 0x55f2a0 */
void modem_link_rx_count(void);                             /* 0x55f2b0 */
void modem_link_poll(void);                                 /* 0x55f2c0 */
void modem_link_tx_free(void);                              /* 0x55f300 */
void modem_link_read(void);                                 /* 0x55f310 */
void modem_link_write(void);                                /* 0x55f340 */
void serial_link_connect(void);                             /* 0x55f430 */
void serial_link_close(void);                               /* 0x55f4c0 */
void serial_link_poll(void);                                /* 0x55f4e0 */
void serial_link_tx_free(void);                             /* 0x55f510 */
void serial_link_rx_count(void);                            /* 0x55f520 */
void serial_link_read(void);                                /* 0x55f530 */
void serial_link_write(void);                               /* 0x55f560 */
void fillspan_4bpp(void);                                   /* 0x560570 */
void fillspan_8bpp(void);                                   /* 0x560590 */
void fillspan_16bpp(void);                                  /* 0x5605a0 */
void fillspan_24bpp(void);                                  /* 0x5605d0 */
void fillspan_32bpp(void);                                  /* 0x560610 */
void rt_stub_ret0(void);                                    /* 0x561fdc */
void bcopy_copy_fpu_swapped(void);                          /* 0x564704 */
void bcopy_copy_mmx_swapped(void);                          /* 0x564868 */
void bcopy_copy_dword_swapped(void);                        /* 0x5649f0 */
void pix_row_565_to_1555(void);                             /* 0x568cb8 */
void pix_row_1555_to_565(void);                             /* 0x568d33 */
void pix_row_8_to_32_pal(void);                             /* 0x568dae */
void pix_row_8_to_16_pal(void);                             /* 0x568dd0 */
void pix_row_swap_rb_1555(void);                            /* 0x568ec4 */
void pix_row_4_to_16(void);                                 /* 0x568f35 */
void rt_copy_aligned_forward(void);                         /* 0x56afac */
void img_copy_row4(void);                                   /* 0x56b560 */
void img_copy_row8(void);                                   /* 0x56b570 */
void pix_row_pack_8_to_4(void);                             /* 0x56b580 */
void pix_row_unpack_4_to_8(void);                           /* 0x56b5e0 */
void pix_row_565_to_8(void);                                /* 0x56b630 */
void pix_row_8888_to_1555_keyed(void);                      /* 0x56b700 */
void pix_row_8888_to_1555(void);                            /* 0x56b760 */
void img_copy_row16(void);                                  /* 0x56b7c0 */
void pix_row_8888_to_565_keyed(void);                       /* 0x56b800 */
void pix_row_8888_to_565(void);                             /* 0x56b860 */
void pix_row_8888_to_4444(void);                            /* 0x56b8c0 */
void pix_row_1555_to_4444_keyed(void);                      /* 0x56b930 */
void pix_row_8_to_24_pal(void);                             /* 0x56ba10 */
void pix_row_565_to_24(void);                               /* 0x56ba60 */
void pix_row_copy_24(void);                                 /* 0x56bad0 */
void pix_row_32_to_24(void);                                /* 0x56baf0 */
void pix_row_1555_to_8888_keyed(void);                      /* 0x56bb50 */
void pix_row_565_to_8888_keyed(void);                       /* 0x56bbc0 */
void pix_row_4444_to_8888(void);                            /* 0x56bc40 */
void pix_row_24_to_8888(void);                              /* 0x56bdd0 */
void img_copy_row32(void);                                  /* 0x56be20 */
void sock_wsa_startup(void);                                /* 0x56fe70 */
void sock_wsa_cleanup(void);                                /* 0x56fec0 */
void sock_destroy(void);                                    /* 0x570120 */
void sock_get_local_addr(void);                             /* 0x570190 */
void sock_cb_queue_empty(void);                             /* 0x5701b0 */
void sock_cb_queue_count(void);                             /* 0x5701d0 */
void sock_queue_send(void);                                 /* 0x5701e0 */
void sock_dequeue_recv(void);                               /* 0x570260 */
void sock_flush_recv(void);                                 /* 0x570310 */
void sock_set_idle_callback(void);                          /* 0x570370 */
void sess_cb_ret1(void);                                    /* 0x570770 */
void sess_cb_ret0(void);                                    /* 0x570780 */
void sess_open(void);                                       /* 0x5715b0 */
void sess_close(void);                                      /* 0x571670 */
void sess_enumerate(void);                                  /* 0x571730 */
void sess_connect_request(void);                            /* 0x571810 */
void sess_query_host(void);                                 /* 0x571910 */
void sess_create_host(void);                                /* 0x5719b0 */
void sess_set_session_info(void);                           /* 0x571b00 */
void sess_stop_host(void);                                  /* 0x571b30 */
void sess_resume_host(void);                                /* 0x571b90 */
void sess_destroy_host(void);                               /* 0x571c50 */
void sess_join_host(void);                                  /* 0x571d80 */
void sess_remove_member(void);                              /* 0x572050 */
void sess_init_timeouts(void);                              /* 0x5720d0 */
void sess_dispatch_packet(void);                            /* 0x572180 */
void sess_send_raw(void);                                   /* 0x572230 */
void pktlink_open(void);                                    /* 0x576870 */
void pktlink_send(void);                                    /* 0x576a50 */
void pktlink_can_send(void);                                /* 0x576aa0 */
void pktlink_keepalive_tick(void);                          /* 0x576ad0 */
void pktlink_close(void);                                   /* 0x576b30 */
void pktrel_open(void);                                     /* 0x577360 */
void pktrel_send(void);                                     /* 0x5776b0 */
void pktrel_can_send(void);                                 /* 0x577770 */
void pktrel_keepalive_tick(void);                           /* 0x5777b0 */
void pktrel_close(void);                                    /* 0x577840 */
void pal_nop(void);                                         /* 0x577be0 */
void plat_call_timer_dispatch(void);                        /* 0x5804b0 */
void __stdcall plat_com_set_interface(int);                 /* 0x5804c0 */
void __stdcall plat_lock_toggle(int);                       /* 0x580510 */
void __stdcall plat_output_message(int, int);               /* 0x580560 */
void __stdcall plat_call_mode2_handler(int, int);           /* 0x5805a0 */

/* every named field at its original address, the pointers as 4-byte markers (spec R09a D12, R09b D21) */
#define NFS4_AT(f, a)  typedef char nfs4_at_##f[offsetof(struct nfs4_data_t, f) == (a) - 0x58f000UL ? 1 : -1];
typedef char nfs4_data_size[sizeof(struct nfs4_data_t) == 0x48f400UL ? 1 : -1];
NFS4_AT(IAT_GetDeviceCaps, 0x58f484)
NFS4_AT(IAT_GetStockObject, 0x58f488)
NFS4_AT(IAT_RegCloseKey, 0x58f490)
NFS4_AT(IAT_SetThreadExecutionState, 0x58f494)
NFS4_AT(IAT_RegOpenKeyExA, 0x58f498)
NFS4_AT(IAT_RegQueryValueExA, 0x58f49c)
NFS4_AT(IAT_RegSetValueExA, 0x58f4a0)
NFS4_AT(IAT_ShellExecuteA, 0x58f4a8)
NFS4_AT(IAT_DirectDrawCreate, 0x58f4b0)
NFS4_AT(IAT_DirectDrawEnumerateA, 0x58f4b4)
NFS4_AT(IAT_CloseHandle, 0x58f4bc)
NFS4_AT(IAT_CreateDirectoryA, 0x58f4c4)
NFS4_AT(IAT_CreateEventA, 0x58f4c8)
NFS4_AT(IAT_CreateFileA, 0x58f4cc)
NFS4_AT(IAT_CreateFileMappingA, 0x58f4d0)
NFS4_AT(IAT_CreateMutexA, 0x58f4d4)
NFS4_AT(IAT_CreateProcessA, 0x58f4d8)
NFS4_AT(IAT_CreateThread, 0x58f4dc)
NFS4_AT(IAT_DeleteCriticalSection, 0x58f4e4)
NFS4_AT(IAT_DeleteFileA, 0x58f4e8)
NFS4_AT(IAT_DuplicateHandle, 0x58f4ec)
NFS4_AT(IAT_EnterCriticalSection, 0x58f4f0)
NFS4_AT(IAT_EscapeCommFunction, 0x58f4f4)
NFS4_AT(IAT_ExitThread, 0x58f4fc)
NFS4_AT(IAT_FindClose, 0x58f500)
NFS4_AT(IAT_FindFirstFileA, 0x58f504)
NFS4_AT(IAT_FindNextFileA, 0x58f508)
NFS4_AT(IAT_FreeLibrary, 0x58f514)
NFS4_AT(IAT_GetCommModemStatus, 0x58f520)
NFS4_AT(IAT_GetCommState, 0x58f528)
NFS4_AT(DAT_0058f534, 0x58f534)
NFS4_AT(IAT_GetCurrentDirectoryA, 0x58f538)
NFS4_AT(IAT_GetCurrentProcess, 0x58f53c)
NFS4_AT(IAT_GetCurrentThreadId, 0x58f544)
NFS4_AT(IAT_GetCurrentThread, 0x58f548)
NFS4_AT(IAT_GetDiskFreeSpaceA, 0x58f54c)
NFS4_AT(IAT_GetFileAttributesA, 0x58f55c)
NFS4_AT(IAT_GetFileSize, 0x58f560)
NFS4_AT(IAT_GetFullPathNameA, 0x58f56c)
NFS4_AT(IAT_GetLastError, 0x58f570)
NFS4_AT(DAT_0058f574, 0x58f574)
NFS4_AT(IAT_GetModuleFileNameA, 0x58f580)
NFS4_AT(IAT_GetModuleHandleA, 0x58f588)
NFS4_AT(IAT_GetOverlappedResult, 0x58f590)
NFS4_AT(DAT_0058f594, 0x58f594)
NFS4_AT(IAT_GetProcAddress, 0x58f598)
NFS4_AT(IAT_GetStartupInfoA, 0x58f59c)
NFS4_AT(IAT_GetSystemInfo, 0x58f5a4)
NFS4_AT(IAT_GetThreadPriority, 0x58f5a8)
NFS4_AT(IAT_GetTickCount, 0x58f5ac)
NFS4_AT(IAT_GetPrivateProfileIntA, 0x58f5b4)
NFS4_AT(IAT_GetVersion, 0x58f5b8)
NFS4_AT(IAT_GetPrivateProfileSectionA, 0x58f5bc)
NFS4_AT(IAT_GlobalAlloc, 0x58f5c0)
NFS4_AT(IAT_GlobalFree, 0x58f5c4)
NFS4_AT(IAT_GlobalMemoryStatus, 0x58f5c8)
NFS4_AT(IAT_InitializeCriticalSection, 0x58f5cc)
NFS4_AT(IAT_LeaveCriticalSection, 0x58f5d0)
NFS4_AT(IAT_LoadLibraryA, 0x58f5d4)
NFS4_AT(IAT_MapViewOfFile, 0x58f5d8)
NFS4_AT(IAT_OpenMutexA, 0x58f5e4)
NFS4_AT(IAT_OutputDebugStringA, 0x58f5e8)
NFS4_AT(IAT_PulseEvent, 0x58f5ec)
NFS4_AT(IAT_PurgeComm, 0x58f5f0)
NFS4_AT(DAT_0058f5f8, 0x58f5f8)
NFS4_AT(IAT_ReadFile, 0x58f5fc)
NFS4_AT(IAT_ResetEvent, 0x58f604)
NFS4_AT(IAT_ResumeThread, 0x58f608)
NFS4_AT(DAT_0058f60c, 0x58f60c)
NFS4_AT(IAT_SetCommState, 0x58f610)
NFS4_AT(IAT_SetCommTimeouts, 0x58f614)
NFS4_AT(DAT_0058f61c, 0x58f61c)
NFS4_AT(IAT_SetCurrentDirectoryA, 0x58f620)
NFS4_AT(IAT_SetEndOfFile, 0x58f624)
NFS4_AT(IAT_SetEnvironmentVariableA, 0x58f628)
NFS4_AT(IAT_SetErrorMode, 0x58f630)
NFS4_AT(IAT_SetEvent, 0x58f634)
NFS4_AT(IAT_SetFilePointer, 0x58f63c)
NFS4_AT(IAT_SetLastError, 0x58f640)
NFS4_AT(IAT_SetThreadPriority, 0x58f648)
NFS4_AT(IAT_SleepEx, 0x58f654)
NFS4_AT(IAT_TerminateThread, 0x58f658)
NFS4_AT(IAT_UnhandledExceptionFilter, 0x58f66c)
NFS4_AT(IAT_UnmapViewOfFile, 0x58f670)
NFS4_AT(IAT_VirtualAlloc, 0x58f674)
NFS4_AT(IAT_VirtualFree, 0x58f678)
NFS4_AT(IAT_WaitForMultipleObjectsEx, 0x58f680)
NFS4_AT(DAT_0058f68c, 0x58f68c)
NFS4_AT(DAT_0058f690, 0x58f690)
NFS4_AT(IAT_WriteFile, 0x58f694)
NFS4_AT(IAT_mciSendStringA, 0x58f6a8)
NFS4_AT(IAT_mixerGetControlDetailsA, 0x58f6ac)
NFS4_AT(IAT_mixerGetLineControlsA, 0x58f6b0)
NFS4_AT(IAT_mixerGetLineInfoA, 0x58f6b4)
NFS4_AT(IAT_mixerGetNumDevs, 0x58f6b8)
NFS4_AT(IAT_mixerSetControlDetails, 0x58f6bc)
NFS4_AT(IAT_timeBeginPeriod, 0x58f6c0)
NFS4_AT(IAT_timeEndPeriod, 0x58f6c4)
NFS4_AT(IAT_timeGetDevCaps, 0x58f6c8)
NFS4_AT(IAT_timeKillEvent, 0x58f6cc)
NFS4_AT(IAT_timeSetEvent, 0x58f6d0)
NFS4_AT(IAT_gethostname, 0x58f6e8)
NFS4_AT(IAT_gethostbyname, 0x58f6ec)
NFS4_AT(IAT_inet_addr, 0x58f6f0)
NFS4_AT(IAT_ntohs, 0x58f6f4)
NFS4_AT(IAT_listen, 0x58f6f8)
NFS4_AT(IAT_shutdown, 0x58f6fc)
NFS4_AT(IAT_connect, 0x58f700)
NFS4_AT(IAT_accept, 0x58f704)
NFS4_AT(IAT___WSAFDIsSet, 0x58f708)
NFS4_AT(IAT_send, 0x58f70c)
NFS4_AT(IAT_WSAGetLastError, 0x58f710)
NFS4_AT(IAT_recv, 0x58f714)
NFS4_AT(IAT_ioctlsocket, 0x58f718)
NFS4_AT(IAT_recvfrom, 0x58f71c)
NFS4_AT(IAT_select, 0x58f720)
NFS4_AT(IAT_getsockname, 0x58f724)
NFS4_AT(IAT_bind, 0x58f728)
NFS4_AT(IAT_sendto, 0x58f72c)
NFS4_AT(IAT_htons, 0x58f730)
NFS4_AT(IAT_setsockopt, 0x58f734)
NFS4_AT(IAT_inet_ntoa, 0x58f738)
NFS4_AT(IAT_WSACleanup, 0x58f73c)
NFS4_AT(IAT_closesocket, 0x58f740)
NFS4_AT(IAT_socket, 0x58f744)
NFS4_AT(IAT_WSAStartup, 0x58f748)
NFS4_AT(IAT_AdjustWindowRect, 0x58f750)
NFS4_AT(IAT_BeginPaint, 0x58f754)
NFS4_AT(IAT_CallNextHookEx, 0x58f758)
NFS4_AT(IAT_CharUpperA, 0x58f75c)
NFS4_AT(IAT_ClientToScreen, 0x58f764)
NFS4_AT(IAT_CreateWindowExA, 0x58f768)
NFS4_AT(IAT_DefWindowProcA, 0x58f788)
NFS4_AT(IAT_DestroyWindow, 0x58f78c)
NFS4_AT(IAT_DispatchMessageA, 0x58f790)
NFS4_AT(IAT_EndPaint, 0x58f794)
NFS4_AT(IAT_FindWindowA, 0x58f798)
NFS4_AT(IAT_GetAsyncKeyState, 0x58f79c)
NFS4_AT(IAT_GetClientRect, 0x58f7a0)
NFS4_AT(IAT_GetDesktopWindow, 0x58f7a4)
NFS4_AT(IAT_GetKeyboardType, 0x58f7ac)
NFS4_AT(IAT_GetMessageA, 0x58f7b0)
NFS4_AT(IAT_GetSystemMetrics, 0x58f7b4)
NFS4_AT(IAT_GetWindowDC, 0x58f7b8)
NFS4_AT(IAT_GetWindowLongA, 0x58f7bc)
NFS4_AT(IAT_IsIconic, 0x58f7c0)
NFS4_AT(IAT_LoadCursorA, 0x58f7c4)
NFS4_AT(IAT_LoadIconA, 0x58f7c8)
NFS4_AT(IAT_MessageBoxA, 0x58f7cc)
NFS4_AT(IAT_PostMessageA, 0x58f7d0)
NFS4_AT(IAT_PostQuitMessage, 0x58f7d4)
NFS4_AT(IAT_RegisterClassA, 0x58f7dc)
NFS4_AT(IAT_SendNotifyMessageA, 0x58f7e0)
NFS4_AT(IAT_SetActiveWindow, 0x58f7e4)
NFS4_AT(IAT_SetCursor, 0x58f7e8)
NFS4_AT(IAT_SetCursorPos, 0x58f7ec)
NFS4_AT(IAT_SetForegroundWindow, 0x58f7f0)
NFS4_AT(IAT_SetWindowPos, 0x58f7f4)
NFS4_AT(IAT_SetWindowsHookExA, 0x58f7f8)
NFS4_AT(IAT_ShowCursor, 0x58f7fc)
NFS4_AT(IAT_ShowWindow, 0x58f800)
NFS4_AT(IAT_SwapMouseButton, 0x58f804)
NFS4_AT(IAT_SystemParametersInfoA, 0x58f808)
NFS4_AT(IAT_TranslateMessage, 0x58f80c)
NFS4_AT(IAT_UnhookWindowsHookEx, 0x58f810)
NFS4_AT(IAT_UnregisterClassA, 0x58f814)
NFS4_AT(IAT_DirectInputCreateA, 0x58f824)
NFS4_AT(g_heap_name, 0x591004)
NFS4_AT(DAT_00591057, 0x591057)
NFS4_AT(DAT_0059105f, 0x59105f)
NFS4_AT(DAT_00591067, 0x591067)
NFS4_AT(DAT_0059106f, 0x59106f)
NFS4_AT(DAT_00591077, 0x591077)
NFS4_AT(DAT_0059107f, 0x59107f)
NFS4_AT(DAT_00591087, 0x591087)
NFS4_AT(DAT_0059108f, 0x59108f)
NFS4_AT(DAT_00591097, 0x591097)
NFS4_AT(DAT_0059109f, 0x59109f)
NFS4_AT(DAT_005910a7, 0x5910a7)
NFS4_AT(DAT_005910af, 0x5910af)
NFS4_AT(DAT_005910b7, 0x5910b7)
NFS4_AT(DAT_005910bf, 0x5910bf)
NFS4_AT(DAT_005910c7, 0x5910c7)
NFS4_AT(DAT_005910cf, 0x5910cf)
NFS4_AT(DAT_005910d3, 0x5910d3)
NFS4_AT(DAT_005910d7, 0x5910d7)
NFS4_AT(DAT_005910df, 0x5910df)
NFS4_AT(DAT_005910e7, 0x5910e7)
NFS4_AT(DAT_005910ef, 0x5910ef)
NFS4_AT(DAT_005910f7, 0x5910f7)
NFS4_AT(DAT_005910ff, 0x5910ff)
NFS4_AT(DAT_00591107, 0x591107)
NFS4_AT(DAT_0059110f, 0x59110f)
NFS4_AT(DAT_00591117, 0x591117)
NFS4_AT(DAT_0059111f, 0x59111f)
NFS4_AT(DAT_00591127, 0x591127)
NFS4_AT(DAT_0059112f, 0x59112f)
NFS4_AT(DAT_00591137, 0x591137)
NFS4_AT(DAT_0059113f, 0x59113f)
NFS4_AT(DAT_00591147, 0x591147)
NFS4_AT(DAT_0059114f, 0x59114f)
NFS4_AT(DAT_00591157, 0x591157)
NFS4_AT(DAT_0059115f, 0x59115f)
NFS4_AT(DAT_00591167, 0x591167)
NFS4_AT(DAT_0059116f, 0x59116f)
NFS4_AT(DAT_00591177, 0x591177)
NFS4_AT(DAT_0059117f, 0x59117f)
NFS4_AT(DAT_00591187, 0x591187)
NFS4_AT(DAT_0059118f, 0x59118f)
NFS4_AT(DAT_00591197, 0x591197)
NFS4_AT(DAT_0059119b, 0x59119b)
NFS4_AT(DAT_0059119f, 0x59119f)
NFS4_AT(DAT_005911a7, 0x5911a7)
NFS4_AT(DAT_005911af, 0x5911af)
NFS4_AT(DAT_005911b7, 0x5911b7)
NFS4_AT(DAT_005911bf, 0x5911bf)
NFS4_AT(DAT_005911c7, 0x5911c7)
NFS4_AT(DAT_005911cf, 0x5911cf)
NFS4_AT(DAT_005911d7, 0x5911d7)
NFS4_AT(DAT_005911df, 0x5911df)
NFS4_AT(DAT_005911e7, 0x5911e7)
NFS4_AT(DAT_005911ef, 0x5911ef)
NFS4_AT(DAT_005911f7, 0x5911f7)
NFS4_AT(DAT_005911ff, 0x5911ff)
NFS4_AT(DAT_00591207, 0x591207)
NFS4_AT(DAT_0059120f, 0x59120f)
NFS4_AT(DAT_00591217, 0x591217)
NFS4_AT(DAT_0059121f, 0x59121f)
NFS4_AT(DAT_00591227, 0x591227)
NFS4_AT(g_k_flare_a, 0x59122f)
NFS4_AT(g_k_flare_b, 0x591237)
NFS4_AT(g_k_flare_c, 0x59123f)
NFS4_AT(g_k_prop_a, 0x591247)
NFS4_AT(g_k_prop_c, 0x59124f)
NFS4_AT(DAT_00591257, 0x591257)
NFS4_AT(DAT_0059125d, 0x59125d)
NFS4_AT(DAT_00591263, 0x591263)
NFS4_AT(DAT_00591267, 0x591267)
NFS4_AT(DAT_00591269, 0x591269)
NFS4_AT(DAT_0059126d, 0x59126d)
NFS4_AT(DAT_0059126f, 0x59126f)
NFS4_AT(DAT_00591273, 0x591273)
NFS4_AT(DAT_00591277, 0x591277)
NFS4_AT(DAT_0059127f, 0x59127f)
NFS4_AT(DAT_00591283, 0x591283)
NFS4_AT(DAT_00591287, 0x591287)
NFS4_AT(DAT_0059128f, 0x59128f)
NFS4_AT(DAT_00591297, 0x591297)
NFS4_AT(DAT_0059129f, 0x59129f)
NFS4_AT(DAT_005912a7, 0x5912a7)
NFS4_AT(DAT_005912af, 0x5912af)
NFS4_AT(DAT_005914a0, 0x5914a0)
NFS4_AT(DAT_005914a8, 0x5914a8)
NFS4_AT(DAT_005914b0, 0x5914b0)
NFS4_AT(DAT_005914b8, 0x5914b8)
NFS4_AT(DAT_005914c0, 0x5914c0)
NFS4_AT(DAT_005914c8, 0x5914c8)
NFS4_AT(DAT_005914d0, 0x5914d0)
NFS4_AT(DAT_005914d8, 0x5914d8)
NFS4_AT(DAT_005914e0, 0x5914e0)
NFS4_AT(DAT_005914e8, 0x5914e8)
NFS4_AT(DAT_005914f0, 0x5914f0)
NFS4_AT(DAT_005914f8, 0x5914f8)
NFS4_AT(DAT_00591500, 0x591500)
NFS4_AT(DAT_00591508, 0x591508)
NFS4_AT(DAT_00591510, 0x591510)
NFS4_AT(DAT_00591518, 0x591518)
NFS4_AT(DAT_00591520, 0x591520)
NFS4_AT(DAT_00591528, 0x591528)
NFS4_AT(DAT_00591530, 0x591530)
NFS4_AT(DAT_00591538, 0x591538)
NFS4_AT(DAT_00591540, 0x591540)
NFS4_AT(DAT_00591544, 0x591544)
NFS4_AT(DAT_00591548, 0x591548)
NFS4_AT(DAT_00591550, 0x591550)
NFS4_AT(DAT_00591558, 0x591558)
NFS4_AT(DAT_00591560, 0x591560)
NFS4_AT(DAT_00591568, 0x591568)
NFS4_AT(DAT_0059156c, 0x59156c)
NFS4_AT(DAT_00591570, 0x591570)
NFS4_AT(DAT_00591578, 0x591578)
NFS4_AT(DAT_00591580, 0x591580)
NFS4_AT(DAT_00591584, 0x591584)
NFS4_AT(DAT_00591588, 0x591588)
NFS4_AT(DAT_0059158c, 0x59158c)
NFS4_AT(DAT_00591590, 0x591590)
NFS4_AT(DAT_00591594, 0x591594)
NFS4_AT(DAT_00591598, 0x591598)
NFS4_AT(DAT_0059159c, 0x59159c)
NFS4_AT(DAT_005915a0, 0x5915a0)
NFS4_AT(DAT_005915a8, 0x5915a8)
NFS4_AT(DAT_005915b0, 0x5915b0)
NFS4_AT(DAT_005915b8, 0x5915b8)
NFS4_AT(DAT_005915bc, 0x5915bc)
NFS4_AT(DAT_005915c0, 0x5915c0)
NFS4_AT(DAT_005915c4, 0x5915c4)
NFS4_AT(DAT_005915c8, 0x5915c8)
NFS4_AT(DAT_005915d0, 0x5915d0)
NFS4_AT(DAT_005915d8, 0x5915d8)
NFS4_AT(DAT_005915e0, 0x5915e0)
NFS4_AT(DAT_005915e8, 0x5915e8)
NFS4_AT(DAT_005915f0, 0x5915f0)
NFS4_AT(DAT_005915f8, 0x5915f8)
NFS4_AT(DAT_005915fc, 0x5915fc)
NFS4_AT(DAT_00591600, 0x591600)
NFS4_AT(DAT_00591608, 0x591608)
NFS4_AT(DAT_00591610, 0x591610)
NFS4_AT(DAT_00591618, 0x591618)
NFS4_AT(DAT_00591620, 0x591620)
NFS4_AT(DAT_00591628, 0x591628)
NFS4_AT(DAT_00591630, 0x591630)
NFS4_AT(DAT_00591638, 0x591638)
NFS4_AT(DAT_00591640, 0x591640)
NFS4_AT(DAT_00591648, 0x591648)
NFS4_AT(DAT_00591658, 0x591658)
NFS4_AT(DAT_00591660, 0x591660)
NFS4_AT(DAT_00591664, 0x591664)
NFS4_AT(DAT_00591668, 0x591668)
NFS4_AT(DAT_0059166c, 0x59166c)
NFS4_AT(DAT_00591670, 0x591670)
NFS4_AT(DAT_00591678, 0x591678)
NFS4_AT(DAT_0059167c, 0x59167c)
NFS4_AT(DAT_00591680, 0x591680)
NFS4_AT(DAT_00591688, 0x591688)
NFS4_AT(DAT_00591690, 0x591690)
NFS4_AT(DAT_00591694, 0x591694)
NFS4_AT(DAT_005916a0, 0x5916a0)
NFS4_AT(DAT_005916a8, 0x5916a8)
NFS4_AT(DAT_005916b0, 0x5916b0)
NFS4_AT(DAT_005916b8, 0x5916b8)
NFS4_AT(DAT_005916bc, 0x5916bc)
NFS4_AT(DAT_005916c0, 0x5916c0)
NFS4_AT(DAT_005916c8, 0x5916c8)
NFS4_AT(DAT_005916d0, 0x5916d0)
NFS4_AT(DAT_005916d8, 0x5916d8)
NFS4_AT(DAT_005916e0, 0x5916e0)
NFS4_AT(DAT_005916e8, 0x5916e8)
NFS4_AT(DAT_005916f0, 0x5916f0)
NFS4_AT(DAT_005916f8, 0x5916f8)
NFS4_AT(DAT_00591700, 0x591700)
NFS4_AT(DAT_00591708, 0x591708)
NFS4_AT(DAT_00591710, 0x591710)
NFS4_AT(DAT_00591718, 0x591718)
NFS4_AT(DAT_00591720, 0x591720)
NFS4_AT(DAT_00591728, 0x591728)
NFS4_AT(DAT_00591730, 0x591730)
NFS4_AT(DAT_00591738, 0x591738)
NFS4_AT(DAT_00591740, 0x591740)
NFS4_AT(DAT_00591748, 0x591748)
NFS4_AT(DAT_00591750, 0x591750)
NFS4_AT(DAT_00591758, 0x591758)
NFS4_AT(DAT_00591760, 0x591760)
NFS4_AT(DAT_00591768, 0x591768)
NFS4_AT(DAT_00591770, 0x591770)
NFS4_AT(DAT_00591778, 0x591778)
NFS4_AT(DAT_00591780, 0x591780)
NFS4_AT(DAT_00591788, 0x591788)
NFS4_AT(DAT_00591790, 0x591790)
NFS4_AT(DAT_00591798, 0x591798)
NFS4_AT(DAT_005917a0, 0x5917a0)
NFS4_AT(DAT_005917a8, 0x5917a8)
NFS4_AT(DAT_005917b0, 0x5917b0)
NFS4_AT(DAT_005917b4, 0x5917b4)
NFS4_AT(DAT_005917b8, 0x5917b8)
NFS4_AT(DAT_005917bc, 0x5917bc)
NFS4_AT(DAT_005917c0, 0x5917c0)
NFS4_AT(DAT_005917c8, 0x5917c8)
NFS4_AT(DAT_005917d0, 0x5917d0)
NFS4_AT(DAT_005917d8, 0x5917d8)
NFS4_AT(DAT_005917e0, 0x5917e0)
NFS4_AT(DAT_005917e4, 0x5917e4)
NFS4_AT(DAT_005917e8, 0x5917e8)
NFS4_AT(DAT_005917f0, 0x5917f0)
NFS4_AT(DAT_005917f8, 0x5917f8)
NFS4_AT(DAT_005917fc, 0x5917fc)
NFS4_AT(DAT_00591800, 0x591800)
NFS4_AT(DAT_00591804, 0x591804)
NFS4_AT(DAT_00591808, 0x591808)
NFS4_AT(DAT_00591810, 0x591810)
NFS4_AT(DAT_00591818, 0x591818)
NFS4_AT(DAT_00591820, 0x591820)
NFS4_AT(DAT_00591828, 0x591828)
NFS4_AT(DAT_0059182c, 0x59182c)
NFS4_AT(DAT_00591830, 0x591830)
NFS4_AT(DAT_00591838, 0x591838)
NFS4_AT(DAT_00591840, 0x591840)
NFS4_AT(DAT_00591844, 0x591844)
NFS4_AT(DAT_00591848, 0x591848)
NFS4_AT(DAT_00591850, 0x591850)
NFS4_AT(DAT_00591858, 0x591858)
NFS4_AT(DAT_00591860, 0x591860)
NFS4_AT(DAT_00591868, 0x591868)
NFS4_AT(DAT_00591870, 0x591870)
NFS4_AT(DAT_00591878, 0x591878)
NFS4_AT(DAT_00591880, 0x591880)
NFS4_AT(DAT_00591888, 0x591888)
NFS4_AT(DAT_00591890, 0x591890)
NFS4_AT(DAT_00591898, 0x591898)
NFS4_AT(DAT_005918a0, 0x5918a0)
NFS4_AT(DAT_005918a8, 0x5918a8)
NFS4_AT(DAT_005918b0, 0x5918b0)
NFS4_AT(DAT_005918b8, 0x5918b8)
NFS4_AT(DAT_00591915, 0x591915)
NFS4_AT(DAT_00591916, 0x591916)
NFS4_AT(DAT_0059192f, 0x59192f)
NFS4_AT(DAT_00591930, 0x591930)
NFS4_AT(DAT_00591942, 0x591942)
NFS4_AT(DAT_00591970, 0x591970)
NFS4_AT(DAT_00591991, 0x591991)
NFS4_AT(DAT_005919a6, 0x5919a6)
NFS4_AT(DAT_005919bb, 0x5919bb)
NFS4_AT(DAT_005919d0, 0x5919d0)
NFS4_AT(DAT_00591a0d, 0x591a0d)
NFS4_AT(DAT_00591a22, 0x591a22)
NFS4_AT(DAT_00591a37, 0x591a37)
NFS4_AT(DAT_00591a4c, 0x591a4c)
NFS4_AT(DAT_00591a8c, 0x591a8c)
NFS4_AT(DAT_00591aa1, 0x591aa1)
NFS4_AT(DAT_00591ab6, 0x591ab6)
NFS4_AT(DAT_00591acb, 0x591acb)
NFS4_AT(DAT_00591b0a, 0x591b0a)
NFS4_AT(DAT_00591b1f, 0x591b1f)
NFS4_AT(DAT_00591b34, 0x591b34)
NFS4_AT(DAT_00591b49, 0x591b49)
NFS4_AT(DAT_00591b86, 0x591b86)
NFS4_AT(DAT_00591b9b, 0x591b9b)
NFS4_AT(DAT_00591bb0, 0x591bb0)
NFS4_AT(DAT_00591bc5, 0x591bc5)
NFS4_AT(DAT_00591c03, 0x591c03)
NFS4_AT(DAT_00591c18, 0x591c18)
NFS4_AT(DAT_00591c2d, 0x591c2d)
NFS4_AT(DAT_00591c42, 0x591c42)
NFS4_AT(DAT_00591c7f, 0x591c7f)
NFS4_AT(DAT_00591c94, 0x591c94)
NFS4_AT(DAT_00591ca9, 0x591ca9)
NFS4_AT(DAT_00591cbe, 0x591cbe)
NFS4_AT(DAT_00591cf9, 0x591cf9)
NFS4_AT(DAT_00591d0e, 0x591d0e)
NFS4_AT(DAT_00591d23, 0x591d23)
NFS4_AT(DAT_00591d38, 0x591d38)
NFS4_AT(DAT_00591d78, 0x591d78)
NFS4_AT(DAT_00591d80, 0x591d80)
NFS4_AT(DAT_00591d88, 0x591d88)
NFS4_AT(DAT_00591d90, 0x591d90)
NFS4_AT(DAT_00591d98, 0x591d98)
NFS4_AT(DAT_00591d9c, 0x591d9c)
NFS4_AT(DAT_00591da8, 0x591da8)
NFS4_AT(DAT_00591dac, 0x591dac)
NFS4_AT(g_k_scale_a1, 0x591df0)
NFS4_AT(g_k_scale_a2, 0x591df4)
NFS4_AT(g_k_lag_a, 0x591df8)
NFS4_AT(g_k_stop_b, 0x591dfc)
NFS4_AT(g_k_stop_b2, 0x591e00)
NFS4_AT(g_k_scale_b1, 0x591e04)
NFS4_AT(g_k_scale_b2, 0x591e08)
NFS4_AT(g_k_stop_c, 0x591e0c)
NFS4_AT(g_k_small, 0x591e10)
NFS4_AT(g_k_height, 0x591e14)
NFS4_AT(g_k_stopped, 0x591e18)
NFS4_AT(g_k_stuck, 0x591e1c)
NFS4_AT(g_k_state6, 0x591e20)
NFS4_AT(g_k_step, 0x591e24)
NFS4_AT(DAT_00591e28, 0x591e28)
NFS4_AT(DAT_00591e30, 0x591e30)
NFS4_AT(DAT_00591e38, 0x591e38)
NFS4_AT(DAT_00591e40, 0x591e40)
NFS4_AT(DAT_00591e48, 0x591e48)
NFS4_AT(DAT_00591e50, 0x591e50)
NFS4_AT(DAT_00591e58, 0x591e58)
NFS4_AT(DAT_00591e60, 0x591e60)
NFS4_AT(DAT_00591e68, 0x591e68)
NFS4_AT(DAT_00591e70, 0x591e70)
NFS4_AT(DAT_00591e74, 0x591e74)
NFS4_AT(DAT_00591e78, 0x591e78)
NFS4_AT(DAT_00591e80, 0x591e80)
NFS4_AT(DAT_00591e84, 0x591e84)
NFS4_AT(DAT_00591e88, 0x591e88)
NFS4_AT(DAT_00591e90, 0x591e90)
NFS4_AT(DAT_00591e98, 0x591e98)
NFS4_AT(DAT_00591e9c, 0x591e9c)
NFS4_AT(DAT_00591ea0, 0x591ea0)
NFS4_AT(DAT_00591ea8, 0x591ea8)
NFS4_AT(DAT_00591eb0, 0x591eb0)
NFS4_AT(DAT_00591eb8, 0x591eb8)
NFS4_AT(DAT_00591ec0, 0x591ec0)
NFS4_AT(DAT_00591ec8, 0x591ec8)
NFS4_AT(DAT_00591ed0, 0x591ed0)
NFS4_AT(DAT_00591ed8, 0x591ed8)
NFS4_AT(DAT_00591ee0, 0x591ee0)
NFS4_AT(DAT_00591ee8, 0x591ee8)
NFS4_AT(DAT_00591ef0, 0x591ef0)
NFS4_AT(DAT_00591ef8, 0x591ef8)
NFS4_AT(DAT_00591efc, 0x591efc)
NFS4_AT(DAT_00591f00, 0x591f00)
NFS4_AT(DAT_00591f08, 0x591f08)
NFS4_AT(DAT_00591f10, 0x591f10)
NFS4_AT(DAT_00591f18, 0x591f18)
NFS4_AT(DAT_00591f20, 0x591f20)
NFS4_AT(DAT_00591f28, 0x591f28)
NFS4_AT(DAT_00591f30, 0x591f30)
NFS4_AT(DAT_00591f38, 0x591f38)
NFS4_AT(DAT_00591f40, 0x591f40)
NFS4_AT(DAT_00591f44, 0x591f44)
NFS4_AT(DAT_00591f48, 0x591f48)
NFS4_AT(DAT_00591f50, 0x591f50)
NFS4_AT(DAT_00591f58, 0x591f58)
NFS4_AT(DAT_00591f60, 0x591f60)
NFS4_AT(DAT_00591f61, 0x591f61)
NFS4_AT(DAT_00591f62, 0x591f62)
NFS4_AT(DAT_00591f7f, 0x591f7f)
NFS4_AT(DAT_00591f89, 0x591f89)
NFS4_AT(DAT_00591f98, 0x591f98)
NFS4_AT(DAT_00591fa0, 0x591fa0)
NFS4_AT(DAT_00591fa4, 0x591fa4)
NFS4_AT(DAT_00591fa8, 0x591fa8)
NFS4_AT(DAT_00591fb0, 0x591fb0)
NFS4_AT(DAT_00591fb8, 0x591fb8)
NFS4_AT(DAT_00591fc0, 0x591fc0)
NFS4_AT(DAT_00591fc8, 0x591fc8)
NFS4_AT(DAT_00591fd0, 0x591fd0)
NFS4_AT(DAT_00591fd8, 0x591fd8)
NFS4_AT(DAT_00591fe0, 0x591fe0)
NFS4_AT(DAT_00591fe4, 0x591fe4)
NFS4_AT(DAT_00591fe8, 0x591fe8)
NFS4_AT(DAT_00591ff0, 0x591ff0)
NFS4_AT(DAT_00592010, 0x592010)
NFS4_AT(DAT_00592018, 0x592018)
NFS4_AT(DAT_00592020, 0x592020)
NFS4_AT(DAT_00592024, 0x592024)
NFS4_AT(DAT_00592028, 0x592028)
NFS4_AT(DAT_00592029, 0x592029)
NFS4_AT(DAT_00592036, 0x592036)
NFS4_AT(DAT_005920e8, 0x5920e8)
NFS4_AT(DAT_005920ed, 0x5920ed)
NFS4_AT(DAT_00592103, 0x592103)
NFS4_AT(DAT_0059220e, 0x59220e)
NFS4_AT(DAT_00592255, 0x592255)
NFS4_AT(DAT_00592256, 0x592256)
NFS4_AT(DAT_00592257, 0x592257)
NFS4_AT(DAT_00592258, 0x592258)
NFS4_AT(DAT_00592259, 0x592259)
NFS4_AT(DAT_0059225a, 0x59225a)
NFS4_AT(DAT_0059225b, 0x59225b)
NFS4_AT(DAT_00592288, 0x592288)
NFS4_AT(DAT_00592289, 0x592289)
NFS4_AT(DAT_005922bd, 0x5922bd)
NFS4_AT(DAT_005922c1, 0x5922c1)
NFS4_AT(DAT_005922c5, 0x5922c5)
NFS4_AT(DAT_005922c9, 0x5922c9)
NFS4_AT(DAT_005922d1, 0x5922d1)
NFS4_AT(DAT_005922d9, 0x5922d9)
NFS4_AT(DAT_005922dd, 0x5922dd)
NFS4_AT(DAT_005922e1, 0x5922e1)
NFS4_AT(DAT_005922e5, 0x5922e5)
NFS4_AT(DAT_005922e9, 0x5922e9)
NFS4_AT(DAT_005922ed, 0x5922ed)
NFS4_AT(DAT_005922f1, 0x5922f1)
NFS4_AT(DAT_0059243d, 0x59243d)
NFS4_AT(DAT_00592445, 0x592445)
NFS4_AT(DAT_0059244d, 0x59244d)
NFS4_AT(DAT_00592455, 0x592455)
NFS4_AT(DAT_0059245d, 0x59245d)
NFS4_AT(DAT_00592465, 0x592465)
NFS4_AT(DAT_0059246d, 0x59246d)
NFS4_AT(DAT_00592475, 0x592475)
NFS4_AT(DAT_0059247d, 0x59247d)
NFS4_AT(DAT_005924fd, 0x5924fd)
NFS4_AT(DAT_00592505, 0x592505)
NFS4_AT(DAT_0059250d, 0x59250d)
NFS4_AT(DAT_00592515, 0x592515)
NFS4_AT(DAT_0059251d, 0x59251d)
NFS4_AT(DAT_00592525, 0x592525)
NFS4_AT(DAT_0059252d, 0x59252d)
NFS4_AT(DAT_00592535, 0x592535)
NFS4_AT(DAT_0059253d, 0x59253d)
NFS4_AT(DAT_00592545, 0x592545)
NFS4_AT(DAT_005927a4, 0x5927a4)
NFS4_AT(DAT_005927ac, 0x5927ac)
NFS4_AT(DAT_005927b4, 0x5927b4)
NFS4_AT(DAT_005927b8, 0x5927b8)
NFS4_AT(DAT_005927bc, 0x5927bc)
NFS4_AT(DAT_005927c4, 0x5927c4)
NFS4_AT(DAT_005927cc, 0x5927cc)
NFS4_AT(DAT_005927d4, 0x5927d4)
NFS4_AT(DAT_005927dc, 0x5927dc)
NFS4_AT(DAT_005927e4, 0x5927e4)
NFS4_AT(DAT_005927ec, 0x5927ec)
NFS4_AT(DAT_005927f4, 0x5927f4)
NFS4_AT(DAT_005927fc, 0x5927fc)
NFS4_AT(DAT_00592804, 0x592804)
NFS4_AT(DAT_00592808, 0x592808)
NFS4_AT(DAT_0059280c, 0x59280c)
NFS4_AT(DAT_00592814, 0x592814)
NFS4_AT(DAT_0059281c, 0x59281c)
NFS4_AT(DAT_00592824, 0x592824)
NFS4_AT(DAT_0059282c, 0x59282c)
NFS4_AT(DAT_00592834, 0x592834)
NFS4_AT(DAT_0059283c, 0x59283c)
NFS4_AT(DAT_00592844, 0x592844)
NFS4_AT(DAT_00592848, 0x592848)
NFS4_AT(DAT_0059284d, 0x59284d)
NFS4_AT(g_tag_data, 0x59284e)
NFS4_AT(DAT_0059284f, 0x59284f)
NFS4_AT(g_tag_image, 0x592850)
NFS4_AT(DAT_00592851, 0x592851)
NFS4_AT(DAT_00592856, 0x592856)
NFS4_AT(DAT_00592859, 0x592859)
NFS4_AT(DAT_00592861, 0x592861)
NFS4_AT(DAT_00592865, 0x592865)
NFS4_AT(g_k_65536, 0x592869)
NFS4_AT(DAT_0059286d, 0x59286d)
NFS4_AT(DAT_0059288d, 0x59288d)
NFS4_AT(DAT_00592895, 0x592895)
NFS4_AT(DAT_0059289d, 0x59289d)
NFS4_AT(DAT_005928a5, 0x5928a5)
NFS4_AT(DAT_005928ad, 0x5928ad)
NFS4_AT(DAT_005928b5, 0x5928b5)
NFS4_AT(DAT_005928b9, 0x5928b9)
NFS4_AT(DAT_005928bd, 0x5928bd)
NFS4_AT(DAT_005928c1, 0x5928c1)
NFS4_AT(DAT_005928c5, 0x5928c5)
NFS4_AT(DAT_005928c9, 0x5928c9)
NFS4_AT(DAT_005928cd, 0x5928cd)
NFS4_AT(DAT_005928e3, 0x5928e3)
NFS4_AT(DAT_005928e4, 0x5928e4)
NFS4_AT(DAT_005928f2, 0x5928f2)
NFS4_AT(DAT_005928fd, 0x5928fd)
NFS4_AT(DAT_0059290b, 0x59290b)
NFS4_AT(DAT_00592910, 0x592910)
NFS4_AT(DAT_00592915, 0x592915)
NFS4_AT(DAT_0059291d, 0x59291d)
NFS4_AT(DAT_00592925, 0x592925)
NFS4_AT(DAT_0059292d, 0x59292d)
NFS4_AT(DAT_00592939, 0x592939)
NFS4_AT(DAT_00592945, 0x592945)
NFS4_AT(DAT_0059295b, 0x59295b)
NFS4_AT(DAT_00592971, 0x592971)
NFS4_AT(DAT_00592987, 0x592987)
NFS4_AT(DAT_00592996, 0x592996)
NFS4_AT(DAT_00592997, 0x592997)
NFS4_AT(DAT_005929ad, 0x5929ad)
NFS4_AT(DAT_005929c3, 0x5929c3)
NFS4_AT(DAT_005929d9, 0x5929d9)
NFS4_AT(DAT_005929fd, 0x5929fd)
NFS4_AT(DAT_00592a01, 0x592a01)
NFS4_AT(DAT_00592a05, 0x592a05)
NFS4_AT(DAT_00592a0d, 0x592a0d)
NFS4_AT(DAT_00592a15, 0x592a15)
NFS4_AT(DAT_00592a19, 0x592a19)
NFS4_AT(DAT_00592a1d, 0x592a1d)
NFS4_AT(DAT_00592a21, 0x592a21)
NFS4_AT(DAT_00592a25, 0x592a25)
NFS4_AT(DAT_00592a2d, 0x592a2d)
NFS4_AT(DAT_00592a35, 0x592a35)
NFS4_AT(DAT_00592a3d, 0x592a3d)
NFS4_AT(DAT_00592a45, 0x592a45)
NFS4_AT(DAT_00592a49, 0x592a49)
NFS4_AT(DAT_00592a4d, 0x592a4d)
NFS4_AT(DAT_00592a5a, 0x592a5a)
NFS4_AT(DAT_00592a5e, 0x592a5e)
NFS4_AT(DAT_00592a62, 0x592a62)
NFS4_AT(DAT_00592a66, 0x592a66)
NFS4_AT(DAT_00592a6a, 0x592a6a)
NFS4_AT(DAT_00592a6e, 0x592a6e)
NFS4_AT(DAT_00592a72, 0x592a72)
NFS4_AT(DAT_00592a7a, 0x592a7a)
NFS4_AT(DAT_00592a82, 0x592a82)
NFS4_AT(DAT_00592a86, 0x592a86)
NFS4_AT(DAT_00592a8a, 0x592a8a)
NFS4_AT(DAT_00592a8e, 0x592a8e)
NFS4_AT(DAT_00592a92, 0x592a92)
NFS4_AT(DAT_00592a96, 0x592a96)
NFS4_AT(DAT_00592a9a, 0x592a9a)
NFS4_AT(DAT_00592a9e, 0x592a9e)
NFS4_AT(DAT_00592aa2, 0x592aa2)
NFS4_AT(DAT_00592aa6, 0x592aa6)
NFS4_AT(DAT_00592aaa, 0x592aaa)
NFS4_AT(DAT_00592aae, 0x592aae)
NFS4_AT(DAT_00592ab2, 0x592ab2)
NFS4_AT(DAT_00592ab6, 0x592ab6)
NFS4_AT(DAT_00592aba, 0x592aba)
NFS4_AT(DAT_00592abe, 0x592abe)
NFS4_AT(DAT_00592ac2, 0x592ac2)
NFS4_AT(DAT_00592ac6, 0x592ac6)
NFS4_AT(DAT_00592aca, 0x592aca)
NFS4_AT(DAT_00592ace, 0x592ace)
NFS4_AT(DAT_00592ad2, 0x592ad2)
NFS4_AT(DAT_00592ad6, 0x592ad6)
NFS4_AT(DAT_00592ada, 0x592ada)
NFS4_AT(DAT_00592ae2, 0x592ae2)
NFS4_AT(DAT_00592ae6, 0x592ae6)
NFS4_AT(DAT_00592aea, 0x592aea)
NFS4_AT(DAT_00592aee, 0x592aee)
NFS4_AT(DAT_00592af2, 0x592af2)
NFS4_AT(DAT_00592af6, 0x592af6)
NFS4_AT(DAT_00592afa, 0x592afa)
NFS4_AT(DAT_00592b02, 0x592b02)
NFS4_AT(DAT_00592b0a, 0x592b0a)
NFS4_AT(DAT_00592b0e, 0x592b0e)
NFS4_AT(DAT_00592b12, 0x592b12)
NFS4_AT(g_step_car, 0x592b42)
NFS4_AT(g_step_traffic, 0x592b52)
NFS4_AT(DAT_00592fcc, 0x592fcc)
NFS4_AT(DAT_00592fcd, 0x592fcd)
NFS4_AT(DAT_00592fd3, 0x592fd3)
NFS4_AT(DAT_00592fd7, 0x592fd7)
NFS4_AT(DAT_00592fde, 0x592fde)
NFS4_AT(DAT_00592ff2, 0x592ff2)
NFS4_AT(DAT_0059300e, 0x59300e)
NFS4_AT(DAT_0059301d, 0x59301d)
NFS4_AT(DAT_00593025, 0x593025)
NFS4_AT(DAT_00593041, 0x593041)
NFS4_AT(DAT_00593055, 0x593055)
NFS4_AT(DAT_00593059, 0x593059)
NFS4_AT(DAT_0059305d, 0x59305d)
NFS4_AT(DAT_00593061, 0x593061)
NFS4_AT(DAT_00593065, 0x593065)
NFS4_AT(DAT_0059306d, 0x59306d)
NFS4_AT(DAT_00593075, 0x593075)
NFS4_AT(DAT_00593079, 0x593079)
NFS4_AT(DAT_0059307d, 0x59307d)
NFS4_AT(DAT_00593081, 0x593081)
NFS4_AT(DAT_00593085, 0x593085)
NFS4_AT(DAT_00593089, 0x593089)
NFS4_AT(DAT_0059308d, 0x59308d)
NFS4_AT(DAT_00593092, 0x593092)
NFS4_AT(DAT_00593097, 0x593097)
NFS4_AT(DAT_0059309c, 0x59309c)
NFS4_AT(DAT_005930a0, 0x5930a0)
NFS4_AT(DAT_005930a4, 0x5930a4)
NFS4_AT(DAT_005930a9, 0x5930a9)
NFS4_AT(DAT_005930ae, 0x5930ae)
NFS4_AT(DAT_005930b4, 0x5930b4)
NFS4_AT(DAT_005930ba, 0x5930ba)
NFS4_AT(DAT_005930c0, 0x5930c0)
NFS4_AT(DAT_005930c6, 0x5930c6)
NFS4_AT(DAT_005930ca, 0x5930ca)
NFS4_AT(DAT_005930ce, 0x5930ce)
NFS4_AT(DAT_005930d5, 0x5930d5)
NFS4_AT(DAT_005930dd, 0x5930dd)
NFS4_AT(DAT_005930e1, 0x5930e1)
NFS4_AT(DAT_005930e6, 0x5930e6)
NFS4_AT(DAT_005930eb, 0x5930eb)
NFS4_AT(DAT_005930f0, 0x5930f0)
NFS4_AT(DAT_005930f5, 0x5930f5)
NFS4_AT(DAT_005930fa, 0x5930fa)
NFS4_AT(DAT_005930ff, 0x5930ff)
NFS4_AT(DAT_00593105, 0x593105)
NFS4_AT(DAT_00593109, 0x593109)
NFS4_AT(DAT_0059310d, 0x59310d)
NFS4_AT(DAT_00593111, 0x593111)
NFS4_AT(DAT_00593115, 0x593115)
NFS4_AT(DAT_00593119, 0x593119)
NFS4_AT(DAT_0059311d, 0x59311d)
NFS4_AT(DAT_00593125, 0x593125)
NFS4_AT(DAT_0059312d, 0x59312d)
NFS4_AT(DAT_00593131, 0x593131)
NFS4_AT(DAT_00593135, 0x593135)
NFS4_AT(DAT_00593139, 0x593139)
NFS4_AT(DAT_0059313d, 0x59313d)
NFS4_AT(DAT_00593145, 0x593145)
NFS4_AT(DAT_00593149, 0x593149)
NFS4_AT(DAT_0059314d, 0x59314d)
NFS4_AT(DAT_00593155, 0x593155)
NFS4_AT(DAT_0059315d, 0x59315d)
NFS4_AT(DAT_00593165, 0x593165)
NFS4_AT(DAT_0059316d, 0x59316d)
NFS4_AT(DAT_00593175, 0x593175)
NFS4_AT(DAT_0059317d, 0x59317d)
NFS4_AT(DAT_00593181, 0x593181)
NFS4_AT(DAT_00593185, 0x593185)
NFS4_AT(DAT_0059318d, 0x59318d)
NFS4_AT(DAT_00593195, 0x593195)
NFS4_AT(DAT_0059319d, 0x59319d)
NFS4_AT(DAT_005931a5, 0x5931a5)
NFS4_AT(DAT_005931ad, 0x5931ad)
NFS4_AT(DAT_005931b5, 0x5931b5)
NFS4_AT(DAT_005931bd, 0x5931bd)
NFS4_AT(DAT_005931c5, 0x5931c5)
NFS4_AT(DAT_005931cd, 0x5931cd)
NFS4_AT(DAT_005931d5, 0x5931d5)
NFS4_AT(DAT_005931dd, 0x5931dd)
NFS4_AT(DAT_0059320d, 0x59320d)
NFS4_AT(DAT_00593215, 0x593215)
NFS4_AT(DAT_0059321d, 0x59321d)
NFS4_AT(DAT_00593221, 0x593221)
NFS4_AT(DAT_00593225, 0x593225)
NFS4_AT(DAT_0059322d, 0x59322d)
NFS4_AT(DAT_00593235, 0x593235)
NFS4_AT(DAT_0059323d, 0x59323d)
NFS4_AT(DAT_00593245, 0x593245)
NFS4_AT(DAT_0059324d, 0x59324d)
NFS4_AT(DAT_00593255, 0x593255)
NFS4_AT(DAT_0059325d, 0x59325d)
NFS4_AT(DAT_00593265, 0x593265)
NFS4_AT(DAT_0059326d, 0x59326d)
NFS4_AT(DAT_00593275, 0x593275)
NFS4_AT(DAT_00593279, 0x593279)
NFS4_AT(DAT_0059327d, 0x59327d)
NFS4_AT(DAT_00593281, 0x593281)
NFS4_AT(DAT_00593285, 0x593285)
NFS4_AT(DAT_0059328d, 0x59328d)
NFS4_AT(DAT_00593295, 0x593295)
NFS4_AT(DAT_0059329d, 0x59329d)
NFS4_AT(DAT_005932a5, 0x5932a5)
NFS4_AT(DAT_005932ad, 0x5932ad)
NFS4_AT(DAT_005932b5, 0x5932b5)
NFS4_AT(DAT_005932bd, 0x5932bd)
NFS4_AT(DAT_005932c1, 0x5932c1)
NFS4_AT(DAT_005932c5, 0x5932c5)
NFS4_AT(DAT_005932cd, 0x5932cd)
NFS4_AT(DAT_005932d5, 0x5932d5)
NFS4_AT(DAT_005932dd, 0x5932dd)
NFS4_AT(DAT_005932e5, 0x5932e5)
NFS4_AT(DAT_00593301, 0x593301)
NFS4_AT(DAT_00593305, 0x593305)
NFS4_AT(DAT_00593309, 0x593309)
NFS4_AT(DAT_0059330d, 0x59330d)
NFS4_AT(DAT_00593311, 0x593311)
NFS4_AT(DAT_00593315, 0x593315)
NFS4_AT(DAT_0059331d, 0x59331d)
NFS4_AT(DAT_00593325, 0x593325)
NFS4_AT(DAT_0059332d, 0x59332d)
NFS4_AT(DAT_00593335, 0x593335)
NFS4_AT(DAT_0059333d, 0x59333d)
NFS4_AT(DAT_00593345, 0x593345)
NFS4_AT(DAT_0059334d, 0x59334d)
NFS4_AT(DAT_00593355, 0x593355)
NFS4_AT(DAT_00593359, 0x593359)
NFS4_AT(DAT_0059335d, 0x59335d)
NFS4_AT(DAT_00593365, 0x593365)
NFS4_AT(DAT_0059336d, 0x59336d)
NFS4_AT(DAT_00593375, 0x593375)
NFS4_AT(DAT_0059337d, 0x59337d)
NFS4_AT(DAT_00593385, 0x593385)
NFS4_AT(DAT_00593389, 0x593389)
NFS4_AT(DAT_0059338d, 0x59338d)
NFS4_AT(DAT_00593391, 0x593391)
NFS4_AT(DAT_00593395, 0x593395)
NFS4_AT(DAT_0059339d, 0x59339d)
NFS4_AT(DAT_005933a5, 0x5933a5)
NFS4_AT(DAT_005933ad, 0x5933ad)
NFS4_AT(DAT_005933b5, 0x5933b5)
NFS4_AT(DAT_005933bd, 0x5933bd)
NFS4_AT(DAT_005933c5, 0x5933c5)
NFS4_AT(DAT_005933dd, 0x5933dd)
NFS4_AT(DAT_005933e4, 0x5933e4)
NFS4_AT(DAT_005933fa, 0x5933fa)
NFS4_AT(DAT_00593410, 0x593410)
NFS4_AT(DAT_00593426, 0x593426)
NFS4_AT(DAT_00593435, 0x593435)
NFS4_AT(DAT_0059344b, 0x59344b)
NFS4_AT(DAT_00593461, 0x593461)
NFS4_AT(DAT_00593477, 0x593477)
NFS4_AT(DAT_00593486, 0x593486)
NFS4_AT(DAT_00593491, 0x593491)
NFS4_AT(DAT_005934ce, 0x5934ce)
NFS4_AT(DAT_005934db, 0x5934db)
NFS4_AT(DAT_005934e3, 0x5934e3)
NFS4_AT(DAT_005934eb, 0x5934eb)
NFS4_AT(DAT_005934f3, 0x5934f3)
NFS4_AT(DAT_005934fb, 0x5934fb)
NFS4_AT(DAT_00593503, 0x593503)
NFS4_AT(DAT_0059350b, 0x59350b)
NFS4_AT(DAT_00593513, 0x593513)
NFS4_AT(DAT_0059351b, 0x59351b)
NFS4_AT(DAT_00593553, 0x593553)
NFS4_AT(DAT_0059355b, 0x59355b)
NFS4_AT(DAT_00593578, 0x593578)
NFS4_AT(DAT_0059357c, 0x59357c)
NFS4_AT(DAT_00593588, 0x593588)
NFS4_AT(DAT_005935a0, 0x5935a0)
NFS4_AT(DAT_005935c0, 0x5935c0)
NFS4_AT(DAT_005935d8, 0x5935d8)
NFS4_AT(DAT_005935f8, 0x5935f8)
NFS4_AT(DAT_00593618, 0x593618)
NFS4_AT(DAT_00593638, 0x593638)
NFS4_AT(DAT_00593658, 0x593658)
NFS4_AT(DAT_00593678, 0x593678)
NFS4_AT(DAT_00593690, 0x593690)
NFS4_AT(DAT_005936ac, 0x5936ac)
NFS4_AT(DAT_005936c4, 0x5936c4)
NFS4_AT(DAT_005936e4, 0x5936e4)
NFS4_AT(DAT_005936fc, 0x5936fc)
NFS4_AT(DAT_0059371c, 0x59371c)
NFS4_AT(DAT_00593734, 0x593734)
NFS4_AT(DAT_00593754, 0x593754)
NFS4_AT(DAT_00593778, 0x593778)
NFS4_AT(DAT_00593794, 0x593794)
NFS4_AT(DAT_005937ac, 0x5937ac)
NFS4_AT(DAT_005938c1, 0x5938c1)
NFS4_AT(DAT_005938c5, 0x5938c5)
NFS4_AT(DAT_005938c9, 0x5938c9)
NFS4_AT(DAT_005938cd, 0x5938cd)
NFS4_AT(DAT_005938d1, 0x5938d1)
NFS4_AT(DAT_005938d5, 0x5938d5)
NFS4_AT(DAT_005938dd, 0x5938dd)
NFS4_AT(DAT_005938e5, 0x5938e5)
NFS4_AT(DAT_005938ed, 0x5938ed)
NFS4_AT(DAT_005938f5, 0x5938f5)
NFS4_AT(DAT_005938f9, 0x5938f9)
NFS4_AT(DAT_005938fd, 0x5938fd)
NFS4_AT(DAT_00593901, 0x593901)
NFS4_AT(DAT_00593905, 0x593905)
NFS4_AT(DAT_0059390d, 0x59390d)
NFS4_AT(DAT_00593915, 0x593915)
NFS4_AT(DAT_0059391d, 0x59391d)
NFS4_AT(DAT_00593925, 0x593925)
NFS4_AT(DAT_00593929, 0x593929)
NFS4_AT(DAT_0059392d, 0x59392d)
NFS4_AT(DAT_00593931, 0x593931)
NFS4_AT(DAT_00593935, 0x593935)
NFS4_AT(DAT_0059393d, 0x59393d)
NFS4_AT(DAT_00593945, 0x593945)
NFS4_AT(DAT_00593949, 0x593949)
NFS4_AT(DAT_0059394d, 0x59394d)
NFS4_AT(DAT_00593955, 0x593955)
NFS4_AT(DAT_0059395d, 0x59395d)
NFS4_AT(DAT_00593965, 0x593965)
NFS4_AT(DAT_00593969, 0x593969)
NFS4_AT(DAT_0059396e, 0x59396e)
NFS4_AT(DAT_00593973, 0x593973)
NFS4_AT(DAT_00593978, 0x593978)
NFS4_AT(DAT_0059397d, 0x59397d)
NFS4_AT(DAT_00593982, 0x593982)
NFS4_AT(DAT_00593987, 0x593987)
NFS4_AT(DAT_0059398c, 0x59398c)
NFS4_AT(DAT_00593991, 0x593991)
NFS4_AT(DAT_00593996, 0x593996)
NFS4_AT(DAT_0059399b, 0x59399b)
NFS4_AT(DAT_005939a0, 0x5939a0)
NFS4_AT(DAT_005939a5, 0x5939a5)
NFS4_AT(DAT_005939aa, 0x5939aa)
NFS4_AT(DAT_005939af, 0x5939af)
NFS4_AT(DAT_005939b4, 0x5939b4)
NFS4_AT(DAT_005939b9, 0x5939b9)
NFS4_AT(DAT_005939be, 0x5939be)
NFS4_AT(DAT_005939c3, 0x5939c3)
NFS4_AT(DAT_005939c8, 0x5939c8)
NFS4_AT(DAT_005939cd, 0x5939cd)
NFS4_AT(DAT_00593a0a, 0x593a0a)
NFS4_AT(DAT_00593a0e, 0x593a0e)
NFS4_AT(DAT_00593a12, 0x593a12)
NFS4_AT(DAT_00593a16, 0x593a16)
NFS4_AT(DAT_00593a1a, 0x593a1a)
NFS4_AT(DAT_00593a1e, 0x593a1e)
NFS4_AT(DAT_00593a22, 0x593a22)
NFS4_AT(DAT_00593a26, 0x593a26)
NFS4_AT(DAT_00593a2a, 0x593a2a)
NFS4_AT(DAT_00593a2e, 0x593a2e)
NFS4_AT(DAT_00593a32, 0x593a32)
NFS4_AT(DAT_00593a36, 0x593a36)
NFS4_AT(DAT_00593a3a, 0x593a3a)
NFS4_AT(DAT_00593a3e, 0x593a3e)
NFS4_AT(DAT_00593a42, 0x593a42)
NFS4_AT(DAT_00593a46, 0x593a46)
NFS4_AT(DAT_00593a4a, 0x593a4a)
NFS4_AT(DAT_00593a4e, 0x593a4e)
NFS4_AT(DAT_00593a52, 0x593a52)
NFS4_AT(DAT_00593a56, 0x593a56)
NFS4_AT(DAT_00593a5a, 0x593a5a)
NFS4_AT(DAT_00593a5e, 0x593a5e)
NFS4_AT(DAT_00593a62, 0x593a62)
NFS4_AT(DAT_00593a66, 0x593a66)
NFS4_AT(DAT_00593a6a, 0x593a6a)
NFS4_AT(DAT_00593a6e, 0x593a6e)
NFS4_AT(DAT_00593a72, 0x593a72)
NFS4_AT(DAT_00593a76, 0x593a76)
NFS4_AT(DAT_00593a7a, 0x593a7a)
NFS4_AT(DAT_00593a7e, 0x593a7e)
NFS4_AT(DAT_00593a82, 0x593a82)
NFS4_AT(DAT_00593a86, 0x593a86)
NFS4_AT(DAT_00593a8a, 0x593a8a)
NFS4_AT(DAT_00593a8e, 0x593a8e)
NFS4_AT(DAT_00593a92, 0x593a92)
NFS4_AT(DAT_00593a96, 0x593a96)
NFS4_AT(DAT_00593a9a, 0x593a9a)
NFS4_AT(DAT_00593a9e, 0x593a9e)
NFS4_AT(DAT_00593aa2, 0x593aa2)
NFS4_AT(DAT_00593aa6, 0x593aa6)
NFS4_AT(DAT_00593add, 0x593add)
NFS4_AT(DAT_00593ae1, 0x593ae1)
NFS4_AT(DAT_00593b03, 0x593b03)
NFS4_AT(DAT_00593b0b, 0x593b0b)
NFS4_AT(DAT_00593b0c, 0x593b0c)
NFS4_AT(DAT_00593b14, 0x593b14)
NFS4_AT(DAT_00593b15, 0x593b15)
NFS4_AT(DAT_00593b1f, 0x593b1f)
NFS4_AT(DAT_00593b33, 0x593b33)
NFS4_AT(DAT_00593b47, 0x593b47)
NFS4_AT(DAT_00593b5b, 0x593b5b)
NFS4_AT(DAT_00593b6d, 0x593b6d)
NFS4_AT(DAT_00593b75, 0x593b75)
NFS4_AT(DAT_00593b7d, 0x593b7d)
NFS4_AT(DAT_00593b85, 0x593b85)
NFS4_AT(DAT_00593b8d, 0x593b8d)
NFS4_AT(DAT_00593b92, 0x593b92)
NFS4_AT(DAT_00593b97, 0x593b97)
NFS4_AT(DAT_00593b9c, 0x593b9c)
NFS4_AT(DAT_00593ba3, 0x593ba3)
NFS4_AT(DAT_00593baa, 0x593baa)
NFS4_AT(DAT_00593bb5, 0x593bb5)
NFS4_AT(DAT_00593bbd, 0x593bbd)
NFS4_AT(DAT_00593bc5, 0x593bc5)
NFS4_AT(DAT_00593bcd, 0x593bcd)
NFS4_AT(DAT_00593bd5, 0x593bd5)
NFS4_AT(DAT_00593bdd, 0x593bdd)
NFS4_AT(DAT_00593be5, 0x593be5)
NFS4_AT(DAT_00593bed, 0x593bed)
NFS4_AT(DAT_00593bf5, 0x593bf5)
NFS4_AT(DAT_00593bfd, 0x593bfd)
NFS4_AT(DAT_00593c05, 0x593c05)
NFS4_AT(DAT_00593c0d, 0x593c0d)
NFS4_AT(DAT_00593c15, 0x593c15)
NFS4_AT(DAT_00593c1d, 0x593c1d)
NFS4_AT(DAT_00593c25, 0x593c25)
NFS4_AT(DAT_00593c4e, 0x593c4e)
NFS4_AT(DAT_00593ccc, 0x593ccc)
NFS4_AT(DAT_00593ce6, 0x593ce6)
NFS4_AT(DAT_00593d00, 0x593d00)
NFS4_AT(DAT_00593d1a, 0x593d1a)
NFS4_AT(DAT_00593ecb, 0x593ecb)
NFS4_AT(DAT_0059415c, 0x59415c)
NFS4_AT(DAT_0059416c, 0x59416c)
NFS4_AT(g_k_depth_far, 0x594187)
NFS4_AT(g_k_depth_near, 0x59418f)
NFS4_AT(g_k_half, 0x594197)
NFS4_AT(g_k_cursor_size, 0x59419f)
NFS4_AT(DAT_005941a3, 0x5941a3)
NFS4_AT(DAT_005941aa, 0x5941aa)
NFS4_AT(DAT_005941af, 0x5941af)
NFS4_AT(DAT_005941b8, 0x5941b8)
NFS4_AT(DAT_005941c1, 0x5941c1)
NFS4_AT(DAT_005941ca, 0x5941ca)
NFS4_AT(DAT_005941d3, 0x5941d3)
NFS4_AT(DAT_005941dd, 0x5941dd)
NFS4_AT(DAT_005941e6, 0x5941e6)
NFS4_AT(DAT_005941ef, 0x5941ef)
NFS4_AT(DAT_005941f8, 0x5941f8)
NFS4_AT(DAT_00594202, 0x594202)
NFS4_AT(DAT_0059420b, 0x59420b)
NFS4_AT(DAT_00594214, 0x594214)
NFS4_AT(DAT_0059421d, 0x59421d)
NFS4_AT(DAT_00594226, 0x594226)
NFS4_AT(DAT_00594230, 0x594230)
NFS4_AT(DAT_00594239, 0x594239)
NFS4_AT(DAT_00594242, 0x594242)
NFS4_AT(DAT_0059424b, 0x59424b)
NFS4_AT(DAT_005942b4, 0x5942b4)
NFS4_AT(DAT_005942bc, 0x5942bc)
NFS4_AT(DAT_005942c4, 0x5942c4)
NFS4_AT(DAT_005942cc, 0x5942cc)
NFS4_AT(DAT_005942d4, 0x5942d4)
NFS4_AT(DAT_005942dc, 0x5942dc)
NFS4_AT(DAT_005942e4, 0x5942e4)
NFS4_AT(DAT_005942ec, 0x5942ec)
NFS4_AT(DAT_005942f4, 0x5942f4)
NFS4_AT(DAT_005942fc, 0x5942fc)
NFS4_AT(DAT_0059432a, 0x59432a)
NFS4_AT(DAT_00594340, 0x594340)
NFS4_AT(DAT_00594356, 0x594356)
NFS4_AT(DAT_0059436c, 0x59436c)
NFS4_AT(DAT_00594382, 0x594382)
NFS4_AT(DAT_00594396, 0x594396)
NFS4_AT(DAT_005943aa, 0x5943aa)
NFS4_AT(DAT_005943be, 0x5943be)
NFS4_AT(DAT_005944d3, 0x5944d3)
NFS4_AT(DAT_005944d8, 0x5944d8)
NFS4_AT(DAT_005944dc, 0x5944dc)
NFS4_AT(DAT_005944e0, 0x5944e0)
NFS4_AT(DAT_005944e4, 0x5944e4)
NFS4_AT(g_str_empty_a, 0x5944ea)
NFS4_AT(g_str_empty_b, 0x5944eb)
NFS4_AT(DAT_005944f3, 0x5944f3)
NFS4_AT(g_mem_tag_rec, 0x59451f)
NFS4_AT(g_mem_tag_data, 0x594520)
NFS4_AT(DAT_00594521, 0x594521)
NFS4_AT(DAT_00594682, 0x594682)
NFS4_AT(DAT_00594686, 0x594686)
NFS4_AT(DAT_005946a6, 0x5946a6)
NFS4_AT(DAT_005946ae, 0x5946ae)
NFS4_AT(DAT_005946b6, 0x5946b6)
NFS4_AT(DAT_0059470c, 0x59470c)
NFS4_AT(DAT_0059470e, 0x59470e)
NFS4_AT(DAT_00594710, 0x594710)
NFS4_AT(DAT_00594712, 0x594712)
NFS4_AT(DAT_00594714, 0x594714)
NFS4_AT(DAT_0059471a, 0x59471a)
NFS4_AT(DAT_00594720, 0x594720)
NFS4_AT(DAT_00594726, 0x594726)
NFS4_AT(DAT_0059472c, 0x59472c)
NFS4_AT(DAT_00594732, 0x594732)
NFS4_AT(DAT_00594736, 0x594736)
NFS4_AT(DAT_00594743, 0x594743)
NFS4_AT(DAT_00594749, 0x594749)
NFS4_AT(DAT_0059474e, 0x59474e)
NFS4_AT(DAT_00594753, 0x594753)
NFS4_AT(DAT_0059475f, 0x59475f)
NFS4_AT(DAT_00594764, 0x594764)
NFS4_AT(DAT_00594769, 0x594769)
NFS4_AT(DAT_0059476e, 0x59476e)
NFS4_AT(DAT_00594773, 0x594773)
NFS4_AT(DAT_00594778, 0x594778)
NFS4_AT(DAT_0059477d, 0x59477d)
NFS4_AT(DAT_00594782, 0x594782)
NFS4_AT(DAT_00594787, 0x594787)
NFS4_AT(DAT_0059478c, 0x59478c)
NFS4_AT(DAT_00594792, 0x594792)
NFS4_AT(DAT_00594797, 0x594797)
NFS4_AT(DAT_0059479e, 0x59479e)
NFS4_AT(DAT_005947ae, 0x5947ae)
NFS4_AT(DAT_005947bd, 0x5947bd)
NFS4_AT(DAT_005947cd, 0x5947cd)
NFS4_AT(DAT_005947d3, 0x5947d3)
NFS4_AT(DAT_005947e6, 0x5947e6)
NFS4_AT(DAT_005947f7, 0x5947f7)
NFS4_AT(DAT_0059484e, 0x59484e)
NFS4_AT(DAT_00594853, 0x594853)
NFS4_AT(DAT_00594858, 0x594858)
NFS4_AT(DAT_0059485d, 0x59485d)
NFS4_AT(DAT_00594862, 0x594862)
NFS4_AT(DAT_00594867, 0x594867)
NFS4_AT(DAT_0059486c, 0x59486c)
NFS4_AT(DAT_0059486d, 0x59486d)
NFS4_AT(DAT_0059489a, 0x59489a)
NFS4_AT(DAT_0059492f, 0x59492f)
NFS4_AT(DAT_00594a26, 0x594a26)
NFS4_AT(DAT_00594a29, 0x594a29)
NFS4_AT(DAT_00594a34, 0x594a34)
NFS4_AT(DAT_00594a39, 0x594a39)
NFS4_AT(DAT_00594a3e, 0x594a3e)
NFS4_AT(DAT_00594a49, 0x594a49)
NFS4_AT(DAT_00594a64, 0x594a64)
NFS4_AT(DAT_00594a68, 0x594a68)
NFS4_AT(DAT_00594a73, 0x594a73)
NFS4_AT(DAT_00594a7b, 0x594a7b)
NFS4_AT(DAT_00594a8b, 0x594a8b)
NFS4_AT(DAT_00594a93, 0x594a93)
NFS4_AT(DAT_00594a9a, 0x594a9a)
NFS4_AT(DAT_00594aa7, 0x594aa7)
NFS4_AT(DAT_00594ab3, 0x594ab3)
NFS4_AT(DAT_00594ab9, 0x594ab9)
NFS4_AT(DAT_00594ac4, 0x594ac4)
NFS4_AT(DAT_00594aca, 0x594aca)
NFS4_AT(DAT_00594ad5, 0x594ad5)
NFS4_AT(DAT_00594ae0, 0x594ae0)
NFS4_AT(DAT_00594ae5, 0x594ae5)
NFS4_AT(DAT_00594af0, 0x594af0)
NFS4_AT(DAT_00594af5, 0x594af5)
NFS4_AT(DAT_00594afb, 0x594afb)
NFS4_AT(DAT_00595150, 0x595150)
NFS4_AT(DAT_00595157, 0x595157)
NFS4_AT(DAT_00595f92, 0x595f92)
NFS4_AT(DAT_00595f96, 0x595f96)
NFS4_AT(DAT_00595f9a, 0x595f9a)
NFS4_AT(DAT_00595f9e, 0x595f9e)
NFS4_AT(DAT_00595fa2, 0x595fa2)
NFS4_AT(DAT_00595fae, 0x595fae)
NFS4_AT(DAT_00595fba, 0x595fba)
NFS4_AT(DAT_00595fc6, 0x595fc6)
NFS4_AT(DAT_00595fd2, 0x595fd2)
NFS4_AT(DAT_00595fe1, 0x595fe1)
NFS4_AT(DAT_00595ff0, 0x595ff0)
NFS4_AT(DAT_00595fff, 0x595fff)
NFS4_AT(DAT_0059600c, 0x59600c)
NFS4_AT(DAT_00596019, 0x596019)
NFS4_AT(g_k_023, 0x596023)
NFS4_AT(g_k_027, 0x596027)
NFS4_AT(K_02b, 0x59602b)
NFS4_AT(K_02f, 0x59602f)
NFS4_AT(g_k_033, 0x596033)
NFS4_AT(g_k_037, 0x596037)
NFS4_AT(DAT_0059603b, 0x59603b)
NFS4_AT(g_k_043, 0x596043)
NFS4_AT(g_k_047, 0x596047)
NFS4_AT(K_04b, 0x59604b)
NFS4_AT(K_04f, 0x59604f)
NFS4_AT(g_k_053, 0x596053)
NFS4_AT(g_k_057, 0x596057)
NFS4_AT(DAT_0059605b, 0x59605b)
NFS4_AT(K_05f, 0x59605f)
NFS4_AT(g_k_063, 0x596063)
NFS4_AT(DAT_0059606b, 0x59606b)
NFS4_AT(DAT_00596073, 0x596073)
NFS4_AT(DAT_0059607b, 0x59607b)
NFS4_AT(DAT_00596083, 0x596083)
NFS4_AT(DAT_00596087, 0x596087)
NFS4_AT(DAT_00596089, 0x596089)
NFS4_AT(DAT_0059608b, 0x59608b)
NFS4_AT(DAT_00596093, 0x596093)
NFS4_AT(DAT_0059609b, 0x59609b)
NFS4_AT(DAT_0059609f, 0x59609f)
NFS4_AT(DAT_005960a3, 0x5960a3)
NFS4_AT(DAT_005960a7, 0x5960a7)
NFS4_AT(DAT_005960ab, 0x5960ab)
NFS4_AT(DAT_005960b3, 0x5960b3)
NFS4_AT(DAT_005960bb, 0x5960bb)
NFS4_AT(DAT_005960c3, 0x5960c3)
NFS4_AT(DAT_005960c7, 0x5960c7)
NFS4_AT(DAT_005960cb, 0x5960cb)
NFS4_AT(g_k_0cf, 0x5960cf)
NFS4_AT(g_k_0d3, 0x5960d3)
NFS4_AT(g_k_0d7, 0x5960d7)
NFS4_AT(g_k_0db, 0x5960db)
NFS4_AT(g_k_0df, 0x5960df)
NFS4_AT(g_k_0e3, 0x5960e3)
NFS4_AT(g_k_0e7, 0x5960e7)
NFS4_AT(g_k_0eb, 0x5960eb)
NFS4_AT(g_k_0ef, 0x5960ef)
NFS4_AT(DAT_005960f3, 0x5960f3)
NFS4_AT(DAT_005960f5, 0x5960f5)
NFS4_AT(DAT_005960fb, 0x5960fb)
NFS4_AT(DAT_0059610b, 0x59610b)
NFS4_AT(DAT_0059610f, 0x59610f)
NFS4_AT(DAT_00596113, 0x596113)
NFS4_AT(DAT_00596117, 0x596117)
NFS4_AT(DAT_0059611b, 0x59611b)
NFS4_AT(DAT_0059611f, 0x59611f)
NFS4_AT(DAT_00596123, 0x596123)
NFS4_AT(DAT_00596127, 0x596127)
NFS4_AT(DAT_0059612b, 0x59612b)
NFS4_AT(DAT_0059612f, 0x59612f)
NFS4_AT(DAT_00596133, 0x596133)
NFS4_AT(DAT_00596137, 0x596137)
NFS4_AT(DAT_0059613b, 0x59613b)
NFS4_AT(DAT_0059613f, 0x59613f)
NFS4_AT(DAT_00596143, 0x596143)
NFS4_AT(DAT_00596147, 0x596147)
NFS4_AT(DAT_0059614b, 0x59614b)
NFS4_AT(DAT_0059614f, 0x59614f)
NFS4_AT(DAT_00596153, 0x596153)
NFS4_AT(DAT_00596158, 0x596158)
NFS4_AT(DAT_0059615d, 0x59615d)
NFS4_AT(DAT_00596162, 0x596162)
NFS4_AT(DAT_00596167, 0x596167)
NFS4_AT(DAT_0059616c, 0x59616c)
NFS4_AT(DAT_00596171, 0x596171)
NFS4_AT(DAT_00596176, 0x596176)
NFS4_AT(DAT_0059617b, 0x59617b)
NFS4_AT(DAT_00596180, 0x596180)
NFS4_AT(DAT_00596185, 0x596185)
NFS4_AT(DAT_0059618a, 0x59618a)
NFS4_AT(DAT_0059618f, 0x59618f)
NFS4_AT(DAT_00596194, 0x596194)
NFS4_AT(DAT_00596199, 0x596199)
NFS4_AT(DAT_0059619e, 0x59619e)
NFS4_AT(DAT_005961a3, 0x5961a3)
NFS4_AT(DAT_0059620e, 0x59620e)
NFS4_AT(DAT_0059620f, 0x59620f)
NFS4_AT(DAT_0059622d, 0x59622d)
NFS4_AT(DAT_0059624e, 0x59624e)
NFS4_AT(DAT_0059624f, 0x59624f)
NFS4_AT(DAT_0059626e, 0x59626e)
NFS4_AT(DAT_0059628d, 0x59628d)
NFS4_AT(DAT_0059629f, 0x59629f)
NFS4_AT(DAT_005962b1, 0x5962b1)
NFS4_AT(DAT_005962b5, 0x5962b5)
NFS4_AT(DAT_005962b9, 0x5962b9)
NFS4_AT(DAT_005962bd, 0x5962bd)
NFS4_AT(DAT_005962cd, 0x5962cd)
NFS4_AT(DAT_005962d1, 0x5962d1)
NFS4_AT(DAT_005962d5, 0x5962d5)
NFS4_AT(DAT_005962d9, 0x5962d9)
NFS4_AT(DAT_005962f5, 0x5962f5)
NFS4_AT(DAT_005962f9, 0x5962f9)
NFS4_AT(DAT_005962fd, 0x5962fd)
NFS4_AT(DAT_00596301, 0x596301)
NFS4_AT(DAT_00596305, 0x596305)
NFS4_AT(DAT_00596315, 0x596315)
NFS4_AT(DAT_0059631f, 0x59631f)
NFS4_AT(DAT_0059632f, 0x59632f)
NFS4_AT(DAT_0059633b, 0x59633b)
NFS4_AT(DAT_00596343, 0x596343)
NFS4_AT(DAT_00596347, 0x596347)
NFS4_AT(DAT_00596357, 0x596357)
NFS4_AT(g_flag_fmt, 0x596378)
NFS4_AT(g_k_master_scale, 0x5963d4)
NFS4_AT(g_k_anchor_mul, 0x5963d8)
NFS4_AT(g_k_anchor_add, 0x5963dc)
NFS4_AT(g_k_set1, 0x5963e0)
NFS4_AT(g_k_set0, 0x5963e4)
NFS4_AT(g_k_set2, 0x5963e8)
NFS4_AT(g_k_set3, 0x5963ec)
NFS4_AT(g_k_set4, 0x5963f0)
NFS4_AT(g_k_ref_m, 0x5963f4)
NFS4_AT(g_k_ref1, 0x5963f8)
NFS4_AT(g_k_ref0, 0x5963fc)
NFS4_AT(g_k_ref2, 0x596400)
NFS4_AT(g_k_ref3, 0x596404)
NFS4_AT(g_k_ref4, 0x596408)
NFS4_AT(DAT_00596478, 0x596478)
NFS4_AT(DAT_0059647d, 0x59647d)
NFS4_AT(DAT_00596493, 0x596493)
NFS4_AT(DAT_005964a9, 0x5964a9)
NFS4_AT(DAT_005964bf, 0x5964bf)
NFS4_AT(DAT_005964fa, 0x5964fa)
NFS4_AT(DAT_00596512, 0x596512)
NFS4_AT(DAT_00596641, 0x596641)
NFS4_AT(DAT_00596642, 0x596642)
NFS4_AT(DAT_00596643, 0x596643)
NFS4_AT(DAT_00596644, 0x596644)
NFS4_AT(DAT_00596645, 0x596645)
NFS4_AT(DAT_00596646, 0x596646)
NFS4_AT(DAT_00596647, 0x596647)
NFS4_AT(DAT_00596648, 0x596648)
NFS4_AT(DAT_0059664a, 0x59664a)
NFS4_AT(DAT_0059664c, 0x59664c)
NFS4_AT(DAT_0059664d, 0x59664d)
NFS4_AT(DAT_0059665a, 0x59665a)
NFS4_AT(DAT_00596665, 0x596665)
NFS4_AT(DAT_00596672, 0x596672)
NFS4_AT(DAT_0059667f, 0x59667f)
NFS4_AT(DAT_00596b98, 0x596b98)
NFS4_AT(DAT_00596b9c, 0x596b9c)
NFS4_AT(DAT_00596bb0, 0x596bb0)
NFS4_AT(DAT_00596c54, 0x596c54)
NFS4_AT(DAT_00596c58, 0x596c58)
NFS4_AT(DAT_00596c6c, 0x596c6c)
NFS4_AT(DAT_00596e81, 0x596e81)
NFS4_AT(DAT_00597027, 0x597027)
NFS4_AT(DAT_0059716b, 0x59716b)
NFS4_AT(g_tick_scale, 0x597356)
NFS4_AT(g_tick_scale2, 0x59735a)
NFS4_AT(g_fx_dt, 0x597410)
NFS4_AT(g_fx_ratio_scale, 0x597418)
NFS4_AT(DAT_0059746b, 0x59746b)
NFS4_AT(DAT_0059746f, 0x59746f)
NFS4_AT(DAT_00597473, 0x597473)
NFS4_AT(DAT_00597477, 0x597477)
NFS4_AT(DAT_0059747b, 0x59747b)
NFS4_AT(DAT_0059748e, 0x59748e)
NFS4_AT(DAT_005975c2, 0x5975c2)
NFS4_AT(DAT_005975c7, 0x5975c7)
NFS4_AT(DAT_005975cc, 0x5975cc)
NFS4_AT(DAT_005975e2, 0x5975e2)
NFS4_AT(DAT_005975e7, 0x5975e7)
NFS4_AT(DAT_005975ec, 0x5975ec)
NFS4_AT(DAT_005975f1, 0x5975f1)
NFS4_AT(DAT_005975fa, 0x5975fa)
NFS4_AT(g_cf_m7, 0x597608)
NFS4_AT(g_cf_p7, 0x59760c)
NFS4_AT(g_cf_p6, 0x597610)
NFS4_AT(g_cf_m6, 0x597614)
NFS4_AT(g_cf_m2, 0x597618)
NFS4_AT(g_cf_m7b, 0x59761c)
NFS4_AT(g_cf_m10, 0x597620)
NFS4_AT(g_cf_m14, 0x597624)
NFS4_AT(g_cf_m2b, 0x597628)
NFS4_AT(DAT_0059762c, 0x59762c)
NFS4_AT(DAT_0059763c, 0x59763c)
NFS4_AT(DAT_00597644, 0x597644)
NFS4_AT(DAT_00597650, 0x597650)
NFS4_AT(DAT_00597854, 0x597854)
NFS4_AT(DAT_0059785c, 0x59785c)
NFS4_AT(DAT_00597864, 0x597864)
NFS4_AT(DAT_0059786c, 0x59786c)
NFS4_AT(DAT_00597874, 0x597874)
NFS4_AT(DAT_00597879, 0x597879)
NFS4_AT(DAT_0059787e, 0x59787e)
NFS4_AT(DAT_00597883, 0x597883)
NFS4_AT(DAT_0059788f, 0x59788f)
NFS4_AT(DAT_0059789a, 0x59789a)
NFS4_AT(DAT_005978a6, 0x5978a6)
NFS4_AT(DAT_005978b4, 0x5978b4)
NFS4_AT(DAT_005978c6, 0x5978c6)
NFS4_AT(DAT_005978d6, 0x5978d6)
NFS4_AT(DAT_005978e3, 0x5978e3)
NFS4_AT(DAT_005978f0, 0x5978f0)
NFS4_AT(DAT_0059792d, 0x59792d)
NFS4_AT(DAT_00597935, 0x597935)
NFS4_AT(DAT_00597939, 0x597939)
NFS4_AT(DAT_0059793d, 0x59793d)
NFS4_AT(DAT_00597945, 0x597945)
NFS4_AT(DAT_0059794d, 0x59794d)
NFS4_AT(DAT_00597950, 0x597950)
NFS4_AT(DAT_00597955, 0x597955)
NFS4_AT(DAT_0059795d, 0x59795d)
NFS4_AT(DAT_00597965, 0x597965)
NFS4_AT(DAT_00597969, 0x597969)
NFS4_AT(DAT_0059796d, 0x59796d)
NFS4_AT(DAT_00597975, 0x597975)
NFS4_AT(DAT_0059797d, 0x59797d)
NFS4_AT(DAT_00597985, 0x597985)
NFS4_AT(DAT_00597989, 0x597989)
NFS4_AT(DAT_0059798d, 0x59798d)
NFS4_AT(DAT_00597995, 0x597995)
NFS4_AT(DAT_00597999, 0x597999)
NFS4_AT(DAT_0059799d, 0x59799d)
NFS4_AT(DAT_005979a1, 0x5979a1)
NFS4_AT(DAT_005979a5, 0x5979a5)
NFS4_AT(DAT_005979aa, 0x5979aa)
NFS4_AT(DAT_005979ae, 0x5979ae)
NFS4_AT(DAT_005979b7, 0x5979b7)
NFS4_AT(DAT_005979c0, 0x5979c0)
NFS4_AT(DAT_005979c9, 0x5979c9)
NFS4_AT(DAT_005979d2, 0x5979d2)
NFS4_AT(DAT_005979d5, 0x5979d5)
NFS4_AT(DAT_005979d8, 0x5979d8)
NFS4_AT(DAT_005979df, 0x5979df)
NFS4_AT(DAT_005979e8, 0x5979e8)
NFS4_AT(DAT_005979f0, 0x5979f0)
NFS4_AT(DAT_005979fc, 0x5979fc)
NFS4_AT(DAT_00597a04, 0x597a04)
NFS4_AT(DAT_00597a0c, 0x597a0c)
NFS4_AT(DAT_00597a1a, 0x597a1a)
NFS4_AT(DAT_00597a24, 0x597a24)
NFS4_AT(DAT_00597a2d, 0x597a2d)
NFS4_AT(DAT_00597a35, 0x597a35)
NFS4_AT(DAT_00597a3d, 0x597a3d)
NFS4_AT(DAT_00597a45, 0x597a45)
NFS4_AT(DAT_00597a4d, 0x597a4d)
NFS4_AT(DAT_00597a55, 0x597a55)
NFS4_AT(DAT_00597a5d, 0x597a5d)
NFS4_AT(DAT_00597a65, 0x597a65)
NFS4_AT(DAT_00597a6d, 0x597a6d)
NFS4_AT(DAT_00597a75, 0x597a75)
NFS4_AT(DAT_00597a7d, 0x597a7d)
NFS4_AT(DAT_00597a87, 0x597a87)
NFS4_AT(DAT_00597a89, 0x597a89)
NFS4_AT(DAT_00597a8c, 0x597a8c)
NFS4_AT(DAT_00597aa9, 0x597aa9)
NFS4_AT(DAT_00597ab1, 0x597ab1)
NFS4_AT(DAT_00597bfb, 0x597bfb)
NFS4_AT(DAT_00597c00, 0x597c00)
NFS4_AT(DAT_00597c0d, 0x597c0d)
NFS4_AT(DAT_00597c12, 0x597c12)
NFS4_AT(DAT_00597c17, 0x597c17)
NFS4_AT(DAT_00597c1c, 0x597c1c)
NFS4_AT(DAT_00597c27, 0x597c27)
NFS4_AT(DAT_00597c2c, 0x597c2c)
NFS4_AT(DAT_00597c31, 0x597c31)
NFS4_AT(DAT_00597c36, 0x597c36)
NFS4_AT(DAT_00597c65, 0x597c65)
NFS4_AT(DAT_00597c7e, 0x597c7e)
NFS4_AT(DAT_00597c83, 0x597c83)
NFS4_AT(DAT_00597c88, 0x597c88)
NFS4_AT(DAT_00597c8d, 0x597c8d)
NFS4_AT(DAT_00597c92, 0x597c92)
NFS4_AT(DAT_00597c97, 0x597c97)
NFS4_AT(DAT_00597c9c, 0x597c9c)
NFS4_AT(DAT_00597ca4, 0x597ca4)
NFS4_AT(DAT_00597cad, 0x597cad)
NFS4_AT(DAT_00597cba, 0x597cba)
NFS4_AT(DAT_00597cd0, 0x597cd0)
NFS4_AT(DAT_00597ced, 0x597ced)
NFS4_AT(DAT_00597cf5, 0x597cf5)
NFS4_AT(DAT_00597cfd, 0x597cfd)
NFS4_AT(DAT_00597d01, 0x597d01)
NFS4_AT(DAT_00597d05, 0x597d05)
NFS4_AT(DAT_00597d0d, 0x597d0d)
NFS4_AT(DAT_00597d23, 0x597d23)
NFS4_AT(DAT_00597d28, 0x597d28)
NFS4_AT(DAT_00597d2d, 0x597d2d)
NFS4_AT(DAT_00597d32, 0x597d32)
NFS4_AT(DAT_00597d6b, 0x597d6b)
NFS4_AT(DAT_00597d6f, 0x597d6f)
NFS4_AT(DAT_00597d78, 0x597d78)
NFS4_AT(DAT_00597d83, 0x597d83)
NFS4_AT(DAT_00597d87, 0x597d87)
NFS4_AT(DAT_00597d93, 0x597d93)
NFS4_AT(DAT_00597d98, 0x597d98)
NFS4_AT(DAT_00597d9d, 0x597d9d)
NFS4_AT(DAT_00597da2, 0x597da2)
NFS4_AT(g_fade_k0, 0x597da7)
NFS4_AT(g_fade_k1, 0x597dab)
NFS4_AT(g_fade_k2, 0x597daf)
NFS4_AT(g_fade_k3, 0x597db3)
NFS4_AT(g_fade_k4, 0x597db7)
NFS4_AT(g_fade_k5, 0x597dbb)
NFS4_AT(g_fade_k6, 0x597dbf)
NFS4_AT(DAT_0059804a, 0x59804a)
NFS4_AT(g_fixed_scale, 0x59810b)
NFS4_AT(g_fixed_scale2, 0x59812b)
NFS4_AT(g_fixed_unscale, 0x598133)
NFS4_AT(DAT_0059814f, 0x59814f)
NFS4_AT(DAT_005982af, 0x5982af)
NFS4_AT(DAT_005982b4, 0x5982b4)
NFS4_AT(DAT_00598330, 0x598330)
NFS4_AT(DAT_005986ff, 0x5986ff)
NFS4_AT(DAT_00598703, 0x598703)
NFS4_AT(DAT_0059870b, 0x59870b)
NFS4_AT(DAT_00598713, 0x598713)
NFS4_AT(DAT_0059871b, 0x59871b)
NFS4_AT(DAT_00598723, 0x598723)
NFS4_AT(DAT_00598727, 0x598727)
NFS4_AT(DAT_0059872a, 0x59872a)
NFS4_AT(DAT_0059872f, 0x59872f)
NFS4_AT(DAT_0059873e, 0x59873e)
NFS4_AT(DAT_00598743, 0x598743)
NFS4_AT(DAT_00598748, 0x598748)
NFS4_AT(DAT_0059874d, 0x59874d)
NFS4_AT(DAT_00598752, 0x598752)
NFS4_AT(DAT_00598772, 0x598772)
NFS4_AT(DAT_00598776, 0x598776)
NFS4_AT(DAT_0059877a, 0x59877a)
NFS4_AT(DAT_00598782, 0x598782)
NFS4_AT(DAT_0059878a, 0x59878a)
NFS4_AT(DAT_00598792, 0x598792)
NFS4_AT(DAT_0059879a, 0x59879a)
NFS4_AT(DAT_005987a2, 0x5987a2)
NFS4_AT(DAT_005987a6, 0x5987a6)
NFS4_AT(DAT_005987aa, 0x5987aa)
NFS4_AT(DAT_005987ea, 0x5987ea)
NFS4_AT(DAT_005987f2, 0x5987f2)
NFS4_AT(DAT_005987fa, 0x5987fa)
NFS4_AT(DAT_00598802, 0x598802)
NFS4_AT(DAT_0059880a, 0x59880a)
NFS4_AT(DAT_00598812, 0x598812)
NFS4_AT(DAT_0059881a, 0x59881a)
NFS4_AT(DAT_0059885a, 0x59885a)
NFS4_AT(DAT_0059885e, 0x59885e)
NFS4_AT(DAT_00598862, 0x598862)
NFS4_AT(DAT_0059886a, 0x59886a)
NFS4_AT(DAT_00598872, 0x598872)
NFS4_AT(DAT_0059887a, 0x59887a)
NFS4_AT(DAT_0059887e, 0x59887e)
NFS4_AT(DAT_00598882, 0x598882)
NFS4_AT(DAT_00598886, 0x598886)
NFS4_AT(DAT_0059888a, 0x59888a)
NFS4_AT(DAT_0059888e, 0x59888e)
NFS4_AT(DAT_00598892, 0x598892)
NFS4_AT(DAT_0059889a, 0x59889a)
NFS4_AT(DAT_0059889e, 0x59889e)
NFS4_AT(DAT_005988a2, 0x5988a2)
NFS4_AT(DAT_005988a6, 0x5988a6)
NFS4_AT(DAT_005988aa, 0x5988aa)
NFS4_AT(DAT_005988b2, 0x5988b2)
NFS4_AT(DAT_005988b6, 0x5988b6)
NFS4_AT(DAT_005988ba, 0x5988ba)
NFS4_AT(DAT_005988be, 0x5988be)
NFS4_AT(DAT_005988c2, 0x5988c2)
NFS4_AT(DAT_005988c6, 0x5988c6)
NFS4_AT(DAT_005988cb, 0x5988cb)
NFS4_AT(DAT_005988d0, 0x5988d0)
NFS4_AT(DAT_005988d4, 0x5988d4)
NFS4_AT(DAT_005988d8, 0x5988d8)
NFS4_AT(DAT_005988de, 0x5988de)
NFS4_AT(DAT_005988e4, 0x5988e4)
NFS4_AT(DAT_005988ea, 0x5988ea)
NFS4_AT(DAT_005988f0, 0x5988f0)
NFS4_AT(DAT_005988f4, 0x5988f4)
NFS4_AT(DAT_005988fa, 0x5988fa)
NFS4_AT(DAT_00598900, 0x598900)
NFS4_AT(DAT_00598906, 0x598906)
NFS4_AT(DAT_0059890c, 0x59890c)
NFS4_AT(DAT_00598912, 0x598912)
NFS4_AT(DAT_0059891a, 0x59891a)
NFS4_AT(DAT_00598922, 0x598922)
NFS4_AT(DAT_0059892a, 0x59892a)
NFS4_AT(DAT_00598932, 0x598932)
NFS4_AT(DAT_0059893a, 0x59893a)
NFS4_AT(DAT_00598942, 0x598942)
NFS4_AT(DAT_0059894a, 0x59894a)
NFS4_AT(DAT_0059894e, 0x59894e)
NFS4_AT(DAT_00598952, 0x598952)
NFS4_AT(DAT_0059895a, 0x59895a)
NFS4_AT(DAT_00598962, 0x598962)
NFS4_AT(DAT_0059896a, 0x59896a)
NFS4_AT(DAT_0059898d, 0x59898d)
NFS4_AT(DAT_00598990, 0x598990)
NFS4_AT(DAT_00598995, 0x598995)
NFS4_AT(DAT_00598998, 0x598998)
NFS4_AT(DAT_0059899d, 0x59899d)
NFS4_AT(DAT_005989a2, 0x5989a2)
NFS4_AT(DAT_005989b0, 0x5989b0)
NFS4_AT(DAT_005989c0, 0x5989c0)
NFS4_AT(DAT_005989c1, 0x5989c1)
NFS4_AT(DAT_005989c2, 0x5989c2)
NFS4_AT(DAT_005989c3, 0x5989c3)
NFS4_AT(DAT_005989c8, 0x5989c8)
NFS4_AT(DAT_005989ca, 0x5989ca)
NFS4_AT(DAT_00598a57, 0x598a57)
NFS4_AT(DAT_00598a5f, 0x598a5f)
NFS4_AT(DAT_00598a67, 0x598a67)
NFS4_AT(DAT_00598a6b, 0x598a6b)
NFS4_AT(DAT_00598a6f, 0x598a6f)
NFS4_AT(DAT_00598a73, 0x598a73)
NFS4_AT(DAT_00598a77, 0x598a77)
NFS4_AT(DAT_00598a83, 0x598a83)
NFS4_AT(DAT_00598a87, 0x598a87)
NFS4_AT(DAT_00598a8b, 0x598a8b)
NFS4_AT(DAT_00598a8f, 0x598a8f)
NFS4_AT(DAT_00598a93, 0x598a93)
NFS4_AT(DAT_00598aab, 0x598aab)
NFS4_AT(DAT_00598aaf, 0x598aaf)
NFS4_AT(DAT_00598ab3, 0x598ab3)
NFS4_AT(DAT_00598acb, 0x598acb)
NFS4_AT(DAT_00598acf, 0x598acf)
NFS4_AT(DAT_00598ad3, 0x598ad3)
NFS4_AT(DAT_00598bf8, 0x598bf8)
NFS4_AT(DAT_00598bfc, 0x598bfc)
NFS4_AT(DAT_00598c00, 0x598c00)
NFS4_AT(DAT_00598c08, 0x598c08)
NFS4_AT(DAT_00598c10, 0x598c10)
NFS4_AT(DAT_00598c14, 0x598c14)
NFS4_AT(DAT_00598c18, 0x598c18)
NFS4_AT(DAT_00598c20, 0x598c20)
NFS4_AT(DAT_00598c24, 0x598c24)
NFS4_AT(DAT_00598c28, 0x598c28)
NFS4_AT(DAT_00598c2c, 0x598c2c)
NFS4_AT(DAT_00598c30, 0x598c30)
NFS4_AT(DAT_00598c34, 0x598c34)
NFS4_AT(DAT_00598c38, 0x598c38)
NFS4_AT(DAT_00598c3c, 0x598c3c)
NFS4_AT(DAT_00598c40, 0x598c40)
NFS4_AT(DAT_00598c44, 0x598c44)
NFS4_AT(DAT_00598c48, 0x598c48)
NFS4_AT(DAT_00598c50, 0x598c50)
NFS4_AT(DAT_00598c58, 0x598c58)
NFS4_AT(DAT_00598c60, 0x598c60)
NFS4_AT(DAT_00598c68, 0x598c68)
NFS4_AT(DAT_00598c6c, 0x598c6c)
NFS4_AT(DAT_00598c6d, 0x598c6d)
NFS4_AT(DAT_00598c88, 0x598c88)
NFS4_AT(DAT_00598c98, 0x598c98)
NFS4_AT(DAT_00598c9d, 0x598c9d)
NFS4_AT(DAT_00598ca6, 0x598ca6)
NFS4_AT(DAT_00598cac, 0x598cac)
NFS4_AT(DAT_00598cb8, 0x598cb8)
NFS4_AT(DAT_00598cbc, 0x598cbc)
NFS4_AT(DAT_00598cc0, 0x598cc0)
NFS4_AT(DAT_00598cc4, 0x598cc4)
NFS4_AT(DAT_00598ccc, 0x598ccc)
NFS4_AT(DAT_00598cd0, 0x598cd0)
NFS4_AT(DAT_00598cd4, 0x598cd4)
NFS4_AT(DAT_00598cdc, 0x598cdc)
NFS4_AT(DAT_00598cf4, 0x598cf4)
NFS4_AT(DAT_00598cfc, 0x598cfc)
NFS4_AT(DAT_00598d04, 0x598d04)
NFS4_AT(DAT_00598d0c, 0x598d0c)
NFS4_AT(DAT_00598d14, 0x598d14)
NFS4_AT(g_k_node_fix, 0x598df5)
NFS4_AT(g_k_delta_fix, 0x598df9)
NFS4_AT(g_k_mat_fix, 0x598e09)
NFS4_AT(g_k_fix_to_f, 0x598e0d)
NFS4_AT(g_k_vel_scale, 0x598e11)
NFS4_AT(DAT_005994c3, 0x5994c3)
NFS4_AT(DAT_005994f3, 0x5994f3)
NFS4_AT(DAT_005994f7, 0x5994f7)
NFS4_AT(DAT_005994fb, 0x5994fb)
NFS4_AT(DAT_00599503, 0x599503)
NFS4_AT(DAT_0059954f, 0x59954f)
NFS4_AT(DAT_00599553, 0x599553)
NFS4_AT(DAT_00599557, 0x599557)
NFS4_AT(DAT_0059955b, 0x59955b)
NFS4_AT(DAT_0059955f, 0x59955f)
NFS4_AT(DAT_00599563, 0x599563)
NFS4_AT(DAT_0059956b, 0x59956b)
NFS4_AT(DAT_00599573, 0x599573)
NFS4_AT(DAT_0059957b, 0x59957b)
NFS4_AT(DAT_00599583, 0x599583)
NFS4_AT(DAT_0059958b, 0x59958b)
NFS4_AT(DAT_00599593, 0x599593)
NFS4_AT(DAT_0059959b, 0x59959b)
NFS4_AT(DAT_005995a3, 0x5995a3)
NFS4_AT(DAT_005995a7, 0x5995a7)
NFS4_AT(DAT_005995ab, 0x5995ab)
NFS4_AT(DAT_005995b3, 0x5995b3)
NFS4_AT(DAT_005995bb, 0x5995bb)
NFS4_AT(DAT_005995bf, 0x5995bf)
NFS4_AT(DAT_005995c3, 0x5995c3)
NFS4_AT(DAT_005995c7, 0x5995c7)
NFS4_AT(DAT_005995cb, 0x5995cb)
NFS4_AT(DAT_005995cf, 0x5995cf)
NFS4_AT(DAT_005995d3, 0x5995d3)
NFS4_AT(DAT_005995f3, 0x5995f3)
NFS4_AT(DAT_005995f7, 0x5995f7)
NFS4_AT(DAT_005995fb, 0x5995fb)
NFS4_AT(DAT_00599603, 0x599603)
NFS4_AT(DAT_0059960b, 0x59960b)
NFS4_AT(DAT_00599613, 0x599613)
NFS4_AT(DAT_0059961b, 0x59961b)
NFS4_AT(DAT_00599623, 0x599623)
NFS4_AT(DAT_0059962b, 0x59962b)
NFS4_AT(DAT_00599633, 0x599633)
NFS4_AT(DAT_0059963b, 0x59963b)
NFS4_AT(DAT_0059963f, 0x59963f)
NFS4_AT(DAT_00599643, 0x599643)
NFS4_AT(DAT_0059964b, 0x59964b)
NFS4_AT(DAT_00599653, 0x599653)
NFS4_AT(DAT_00599657, 0x599657)
NFS4_AT(DAT_0059965b, 0x59965b)
NFS4_AT(DAT_0059965f, 0x59965f)
NFS4_AT(DAT_00599663, 0x599663)
NFS4_AT(DAT_00599667, 0x599667)
NFS4_AT(DAT_0059966b, 0x59966b)
NFS4_AT(DAT_00599673, 0x599673)
NFS4_AT(DAT_0059967b, 0x59967b)
NFS4_AT(DAT_0059967f, 0x59967f)
NFS4_AT(DAT_00599683, 0x599683)
NFS4_AT(DAT_00599687, 0x599687)
NFS4_AT(DAT_0059968b, 0x59968b)
NFS4_AT(DAT_00599693, 0x599693)
NFS4_AT(DAT_0059969b, 0x59969b)
NFS4_AT(DAT_005996a3, 0x5996a3)
NFS4_AT(DAT_005996ab, 0x5996ab)
NFS4_AT(DAT_005996af, 0x5996af)
NFS4_AT(DAT_00599713, 0x599713)
NFS4_AT(DAT_00599787, 0x599787)
NFS4_AT(DAT_0059978b, 0x59978b)
NFS4_AT(DAT_00599793, 0x599793)
NFS4_AT(DAT_0059979b, 0x59979b)
NFS4_AT(DAT_0059979f, 0x59979f)
NFS4_AT(DAT_005997a3, 0x5997a3)
NFS4_AT(DAT_005997a7, 0x5997a7)
NFS4_AT(DAT_005997ab, 0x5997ab)
NFS4_AT(DAT_005997af, 0x5997af)
NFS4_AT(DAT_005997b3, 0x5997b3)
NFS4_AT(DAT_005997b7, 0x5997b7)
NFS4_AT(g_k_edge, 0x5997bb)
NFS4_AT(DAT_005997e8, 0x5997e8)
NFS4_AT(g_k_light_scale, 0x599847)
NFS4_AT(g_k_env_scale, 0x59984f)
NFS4_AT(DAT_00599863, 0x599863)
NFS4_AT(DAT_00599865, 0x599865)
NFS4_AT(DAT_00599867, 0x599867)
NFS4_AT(DAT_00599869, 0x599869)
NFS4_AT(DAT_0059986b, 0x59986b)
NFS4_AT(DAT_0059986d, 0x59986d)
NFS4_AT(DAT_0059986f, 0x59986f)
NFS4_AT(DAT_00599871, 0x599871)
NFS4_AT(DAT_00599877, 0x599877)
NFS4_AT(DAT_0059988a, 0x59988a)
NFS4_AT(DAT_0059989f, 0x59989f)
NFS4_AT(DAT_005998a3, 0x5998a3)
NFS4_AT(DAT_005998a7, 0x5998a7)
NFS4_AT(DAT_005998ab, 0x5998ab)
NFS4_AT(DAT_005998af, 0x5998af)
NFS4_AT(DAT_005998b3, 0x5998b3)
NFS4_AT(DAT_005998b7, 0x5998b7)
NFS4_AT(DAT_005998bb, 0x5998bb)
NFS4_AT(DAT_005998bf, 0x5998bf)
NFS4_AT(DAT_005998c3, 0x5998c3)
NFS4_AT(DAT_005998c7, 0x5998c7)
NFS4_AT(DAT_005998cb, 0x5998cb)
NFS4_AT(DAT_005998cf, 0x5998cf)
NFS4_AT(DAT_005998d3, 0x5998d3)
NFS4_AT(DAT_005998d7, 0x5998d7)
NFS4_AT(DAT_005998db, 0x5998db)
NFS4_AT(DAT_005998df, 0x5998df)
NFS4_AT(DAT_005998e3, 0x5998e3)
NFS4_AT(DAT_005998e7, 0x5998e7)
NFS4_AT(DAT_005998eb, 0x5998eb)
NFS4_AT(DAT_005998ef, 0x5998ef)
NFS4_AT(DAT_005998f3, 0x5998f3)
NFS4_AT(DAT_005998f7, 0x5998f7)
NFS4_AT(DAT_005998fb, 0x5998fb)
NFS4_AT(DAT_005998ff, 0x5998ff)
NFS4_AT(DAT_00599903, 0x599903)
NFS4_AT(DAT_00599907, 0x599907)
NFS4_AT(DAT_0059990b, 0x59990b)
NFS4_AT(DAT_0059990f, 0x59990f)
NFS4_AT(DAT_00599913, 0x599913)
NFS4_AT(DAT_00599917, 0x599917)
NFS4_AT(DAT_0059991b, 0x59991b)
NFS4_AT(DAT_0059991f, 0x59991f)
NFS4_AT(DAT_00599923, 0x599923)
NFS4_AT(DAT_00599927, 0x599927)
NFS4_AT(DAT_0059992b, 0x59992b)
NFS4_AT(DAT_0059992d, 0x59992d)
NFS4_AT(DAT_0059992f, 0x59992f)
NFS4_AT(DAT_00599935, 0x599935)
NFS4_AT(DAT_0059993b, 0x59993b)
NFS4_AT(DAT_0059993f, 0x59993f)
NFS4_AT(DAT_00599943, 0x599943)
NFS4_AT(DAT_00599947, 0x599947)
NFS4_AT(DAT_0059994b, 0x59994b)
NFS4_AT(DAT_0059994f, 0x59994f)
NFS4_AT(DAT_00599953, 0x599953)
NFS4_AT(DAT_00599957, 0x599957)
NFS4_AT(DAT_0059995b, 0x59995b)
NFS4_AT(DAT_0059995f, 0x59995f)
NFS4_AT(DAT_00599963, 0x599963)
NFS4_AT(DAT_00599967, 0x599967)
NFS4_AT(DAT_0059996b, 0x59996b)
NFS4_AT(DAT_0059996f, 0x59996f)
NFS4_AT(DAT_00599973, 0x599973)
NFS4_AT(DAT_00599977, 0x599977)
NFS4_AT(DAT_0059997b, 0x59997b)
NFS4_AT(DAT_0059997f, 0x59997f)
NFS4_AT(DAT_00599983, 0x599983)
NFS4_AT(DAT_00599987, 0x599987)
NFS4_AT(DAT_0059998b, 0x59998b)
NFS4_AT(DAT_0059998f, 0x59998f)
NFS4_AT(DAT_00599993, 0x599993)
NFS4_AT(DAT_00599997, 0x599997)
NFS4_AT(DAT_0059999b, 0x59999b)
NFS4_AT(DAT_0059999f, 0x59999f)
NFS4_AT(DAT_005999a3, 0x5999a3)
NFS4_AT(DAT_005999a7, 0x5999a7)
NFS4_AT(DAT_005999ab, 0x5999ab)
NFS4_AT(DAT_005999af, 0x5999af)
NFS4_AT(DAT_005999b3, 0x5999b3)
NFS4_AT(DAT_005999b7, 0x5999b7)
NFS4_AT(DAT_005999bb, 0x5999bb)
NFS4_AT(DAT_005999bf, 0x5999bf)
NFS4_AT(DAT_005999c3, 0x5999c3)
NFS4_AT(DAT_005999c7, 0x5999c7)
NFS4_AT(DAT_00599a1f, 0x599a1f)
NFS4_AT(DAT_00599a23, 0x599a23)
NFS4_AT(DAT_00599a2b, 0x599a2b)
NFS4_AT(DAT_00599a2f, 0x599a2f)
NFS4_AT(DAT_00599a33, 0x599a33)
NFS4_AT(DAT_00599a3b, 0x599a3b)
NFS4_AT(DAT_00599a3f, 0x599a3f)
NFS4_AT(DAT_00599a43, 0x599a43)
NFS4_AT(DAT_00599a47, 0x599a47)
NFS4_AT(DAT_00599a4b, 0x599a4b)
NFS4_AT(DAT_00599a53, 0x599a53)
NFS4_AT(DAT_00599a5b, 0x599a5b)
NFS4_AT(DAT_00599a5f, 0x599a5f)
NFS4_AT(DAT_00599a63, 0x599a63)
NFS4_AT(DAT_00599a67, 0x599a67)
NFS4_AT(DAT_00599a6b, 0x599a6b)
NFS4_AT(DAT_00599a6f, 0x599a6f)
NFS4_AT(DAT_00599a73, 0x599a73)
NFS4_AT(DAT_00599a77, 0x599a77)
NFS4_AT(DAT_00599a7a, 0x599a7a)
NFS4_AT(DAT_00599a7d, 0x599a7d)
NFS4_AT(DAT_00599a7f, 0x599a7f)
NFS4_AT(DAT_00599a84, 0x599a84)
NFS4_AT(DAT_00599a87, 0x599a87)
NFS4_AT(DAT_00599a8b, 0x599a8b)
NFS4_AT(DAT_00599a8f, 0x599a8f)
NFS4_AT(DAT_00599a93, 0x599a93)
NFS4_AT(DAT_00599a97, 0x599a97)
NFS4_AT(DAT_00599a9b, 0x599a9b)
NFS4_AT(DAT_00599a9f, 0x599a9f)
NFS4_AT(DAT_00599aa3, 0x599aa3)
NFS4_AT(DAT_00599aa7, 0x599aa7)
NFS4_AT(DAT_00599aab, 0x599aab)
NFS4_AT(DAT_00599aaf, 0x599aaf)
NFS4_AT(DAT_00599ab3, 0x599ab3)
NFS4_AT(DAT_00599ab7, 0x599ab7)
NFS4_AT(DAT_00599abb, 0x599abb)
NFS4_AT(DAT_00599abf, 0x599abf)
NFS4_AT(DAT_00599ac3, 0x599ac3)
NFS4_AT(DAT_00599ac7, 0x599ac7)
NFS4_AT(DAT_00599ac9, 0x599ac9)
NFS4_AT(DAT_00599acb, 0x599acb)
NFS4_AT(DAT_00599acf, 0x599acf)
NFS4_AT(DAT_00599ad3, 0x599ad3)
NFS4_AT(DAT_00599ad7, 0x599ad7)
NFS4_AT(DAT_00599adb, 0x599adb)
NFS4_AT(DAT_00599adf, 0x599adf)
NFS4_AT(DAT_00599ae3, 0x599ae3)
NFS4_AT(DAT_00599ae7, 0x599ae7)
NFS4_AT(DAT_00599aef, 0x599aef)
NFS4_AT(DAT_00599af3, 0x599af3)
NFS4_AT(DAT_00599af7, 0x599af7)
NFS4_AT(DAT_00599afb, 0x599afb)
NFS4_AT(DAT_00599b03, 0x599b03)
NFS4_AT(DAT_00599b0b, 0x599b0b)
NFS4_AT(DAT_00599b13, 0x599b13)
NFS4_AT(DAT_00599b1b, 0x599b1b)
NFS4_AT(DAT_00599b1f, 0x599b1f)
NFS4_AT(DAT_00599b23, 0x599b23)
NFS4_AT(DAT_00599b2b, 0x599b2b)
NFS4_AT(DAT_00599b33, 0x599b33)
NFS4_AT(DAT_00599b3b, 0x599b3b)
NFS4_AT(DAT_00599b43, 0x599b43)
NFS4_AT(DAT_00599b4b, 0x599b4b)
NFS4_AT(DAT_00599b53, 0x599b53)
NFS4_AT(DAT_00599b57, 0x599b57)
NFS4_AT(DAT_00599b5b, 0x599b5b)
NFS4_AT(DAT_00599b63, 0x599b63)
NFS4_AT(DAT_00599b6b, 0x599b6b)
NFS4_AT(DAT_00599b73, 0x599b73)
NFS4_AT(DAT_00599b7b, 0x599b7b)
NFS4_AT(DAT_00599b83, 0x599b83)
NFS4_AT(DAT_00599b8b, 0x599b8b)
NFS4_AT(DAT_00599b93, 0x599b93)
NFS4_AT(DAT_00599b9b, 0x599b9b)
NFS4_AT(DAT_00599ba3, 0x599ba3)
NFS4_AT(DAT_00599ba7, 0x599ba7)
NFS4_AT(DAT_00599bab, 0x599bab)
NFS4_AT(DAT_00599baf, 0x599baf)
NFS4_AT(DAT_00599bb3, 0x599bb3)
NFS4_AT(DAT_00599bb7, 0x599bb7)
NFS4_AT(DAT_00599bbb, 0x599bbb)
NFS4_AT(DAT_00599bbf, 0x599bbf)
NFS4_AT(DAT_00599bc3, 0x599bc3)
NFS4_AT(DAT_00599bc7, 0x599bc7)
NFS4_AT(DAT_00599bcf, 0x599bcf)
NFS4_AT(DAT_00599bd7, 0x599bd7)
NFS4_AT(DAT_00599bdf, 0x599bdf)
NFS4_AT(DAT_00599be7, 0x599be7)
NFS4_AT(DAT_00599bef, 0x599bef)
NFS4_AT(DAT_00599bf7, 0x599bf7)
NFS4_AT(DAT_00599bff, 0x599bff)
NFS4_AT(DAT_00599c07, 0x599c07)
NFS4_AT(DAT_00599c2f, 0x599c2f)
NFS4_AT(DAT_00599c31, 0x599c31)
NFS4_AT(DAT_00599c37, 0x599c37)
NFS4_AT(DAT_00599c3f, 0x599c3f)
NFS4_AT(DAT_00599c47, 0x599c47)
NFS4_AT(DAT_00599c4f, 0x599c4f)
NFS4_AT(DAT_00599c57, 0x599c57)
NFS4_AT(DAT_00599c5f, 0x599c5f)
NFS4_AT(DAT_00599c63, 0x599c63)
NFS4_AT(DAT_00599c67, 0x599c67)
NFS4_AT(DAT_00599c6b, 0x599c6b)
NFS4_AT(DAT_00599c73, 0x599c73)
NFS4_AT(DAT_00599c77, 0x599c77)
NFS4_AT(DAT_00599c7b, 0x599c7b)
NFS4_AT(DAT_00599c7f, 0x599c7f)
NFS4_AT(DAT_00599c83, 0x599c83)
NFS4_AT(DAT_00599c8b, 0x599c8b)
NFS4_AT(DAT_00599c93, 0x599c93)
NFS4_AT(DAT_00599c9b, 0x599c9b)
NFS4_AT(DAT_00599ca3, 0x599ca3)
NFS4_AT(DAT_00599cab, 0x599cab)
NFS4_AT(DAT_00599cb3, 0x599cb3)
NFS4_AT(DAT_00599cbb, 0x599cbb)
NFS4_AT(DAT_00599cc3, 0x599cc3)
NFS4_AT(DAT_00599ccb, 0x599ccb)
NFS4_AT(DAT_00599ccf, 0x599ccf)
NFS4_AT(DAT_00599cd3, 0x599cd3)
NFS4_AT(DAT_00599cd7, 0x599cd7)
NFS4_AT(DAT_00599cdb, 0x599cdb)
NFS4_AT(DAT_00599cdf, 0x599cdf)
NFS4_AT(DAT_00599ce3, 0x599ce3)
NFS4_AT(DAT_00599ce7, 0x599ce7)
NFS4_AT(DAT_00599ceb, 0x599ceb)
NFS4_AT(DAT_00599cf3, 0x599cf3)
NFS4_AT(DAT_00599cfb, 0x599cfb)
NFS4_AT(DAT_00599d03, 0x599d03)
NFS4_AT(DAT_00599d0b, 0x599d0b)
NFS4_AT(DAT_00599d13, 0x599d13)
NFS4_AT(DAT_00599d1b, 0x599d1b)
NFS4_AT(DAT_00599d27, 0x599d27)
NFS4_AT(DAT_00599d2c, 0x599d2c)
NFS4_AT(DAT_00599d2f, 0x599d2f)
NFS4_AT(DAT_00599d34, 0x599d34)
NFS4_AT(DAT_00599d39, 0x599d39)
NFS4_AT(DAT_00599d40, 0x599d40)
NFS4_AT(DAT_00599d44, 0x599d44)
NFS4_AT(g_tag_list, 0x59a02b)
NFS4_AT(g_tag_node, 0x59a02c)
NFS4_AT(g_tag_node2, 0x59a02d)
NFS4_AT(DAT_0059a02e, 0x59a02e)
NFS4_AT(DAT_0059a032, 0x59a032)
NFS4_AT(DAT_0059a03a, 0x59a03a)
NFS4_AT(DAT_0059a042, 0x59a042)
NFS4_AT(DAT_0059a04a, 0x59a04a)
NFS4_AT(DAT_0059a052, 0x59a052)
NFS4_AT(DAT_0059a102, 0x59a102)
NFS4_AT(DAT_0059a131, 0x59a131)
NFS4_AT(DAT_0059a132, 0x59a132)
NFS4_AT(DAT_0059a13a, 0x59a13a)
NFS4_AT(DAT_0059a13b, 0x59a13b)
NFS4_AT(DAT_0059a15a, 0x59a15a)
NFS4_AT(DAT_0059a15b, 0x59a15b)
NFS4_AT(DAT_0059a254, 0x59a254)
NFS4_AT(DAT_0059a25c, 0x59a25c)
NFS4_AT(DAT_0059a26c, 0x59a26c)
NFS4_AT(DAT_0059a274, 0x59a274)
NFS4_AT(DAT_0059a275, 0x59a275)
NFS4_AT(DAT_0059a276, 0x59a276)
NFS4_AT(DAT_0059a292, 0x59a292)
NFS4_AT(DAT_0059a293, 0x59a293)
NFS4_AT(DAT_0059a2ac, 0x59a2ac)
NFS4_AT(DAT_0059a2b3, 0x59a2b3)
NFS4_AT(DAT_0059a2bb, 0x59a2bb)
NFS4_AT(DAT_0059a2cc, 0x59a2cc)
NFS4_AT(DAT_0059a2d4, 0x59a2d4)
NFS4_AT(DAT_0059a2dc, 0x59a2dc)
NFS4_AT(DAT_0059a2e4, 0x59a2e4)
NFS4_AT(DAT_0059a2ec, 0x59a2ec)
NFS4_AT(DAT_0059a2ed, 0x59a2ed)
NFS4_AT(DAT_0059a2ee, 0x59a2ee)
NFS4_AT(DAT_0059a2ef, 0x59a2ef)
NFS4_AT(DAT_0059a2f0, 0x59a2f0)
NFS4_AT(DAT_0059a31a, 0x59a31a)
NFS4_AT(DAT_0059a321, 0x59a321)
NFS4_AT(DAT_0059a32a, 0x59a32a)
NFS4_AT(DAT_0059a331, 0x59a331)
NFS4_AT(DAT_0059a350, 0x59a350)
NFS4_AT(DAT_0059a354, 0x59a354)
NFS4_AT(DAT_0059a35c, 0x59a35c)
NFS4_AT(DAT_0059a360, 0x59a360)
NFS4_AT(DAT_0059a364, 0x59a364)
NFS4_AT(DAT_0059a36c, 0x59a36c)
NFS4_AT(DAT_0059a374, 0x59a374)
NFS4_AT(DAT_0059a455, 0x59a455)
NFS4_AT(DAT_0059a45d, 0x59a45d)
NFS4_AT(DAT_0059a465, 0x59a465)
NFS4_AT(DAT_0059a46d, 0x59a46d)
NFS4_AT(DAT_0059a475, 0x59a475)
NFS4_AT(DAT_0059a47d, 0x59a47d)
NFS4_AT(DAT_0059a485, 0x59a485)
NFS4_AT(DAT_0059a48d, 0x59a48d)
NFS4_AT(DAT_0059a495, 0x59a495)
NFS4_AT(DAT_0059a49d, 0x59a49d)
NFS4_AT(DAT_0059a4a5, 0x59a4a5)
NFS4_AT(DAT_0059a4a9, 0x59a4a9)
NFS4_AT(DAT_0059a4ad, 0x59a4ad)
NFS4_AT(DAT_0059a4b1, 0x59a4b1)
NFS4_AT(DAT_0059a4b5, 0x59a4b5)
NFS4_AT(DAT_0059a4bd, 0x59a4bd)
NFS4_AT(DAT_0059a4c5, 0x59a4c5)
NFS4_AT(DAT_0059a4d5, 0x59a4d5)
NFS4_AT(DAT_0059a4dd, 0x59a4dd)
NFS4_AT(DAT_0059a4e5, 0x59a4e5)
NFS4_AT(DAT_0059a4e9, 0x59a4e9)
NFS4_AT(DAT_0059a4ed, 0x59a4ed)
NFS4_AT(DAT_0059a4f5, 0x59a4f5)
NFS4_AT(DAT_0059a4fd, 0x59a4fd)
NFS4_AT(DAT_0059a505, 0x59a505)
NFS4_AT(DAT_0059a50d, 0x59a50d)
NFS4_AT(DAT_0059a511, 0x59a511)
NFS4_AT(DAT_0059a515, 0x59a515)
NFS4_AT(DAT_0059a51d, 0x59a51d)
NFS4_AT(DAT_0059a525, 0x59a525)
NFS4_AT(DAT_0059a52d, 0x59a52d)
NFS4_AT(DAT_0059a531, 0x59a531)
NFS4_AT(DAT_0059a535, 0x59a535)
NFS4_AT(DAT_0059a53d, 0x59a53d)
NFS4_AT(DAT_0059a545, 0x59a545)
NFS4_AT(DAT_0059a54d, 0x59a54d)
NFS4_AT(DAT_0059a555, 0x59a555)
NFS4_AT(DAT_0059a55d, 0x59a55d)
NFS4_AT(DAT_0059a561, 0x59a561)
NFS4_AT(DAT_0059a565, 0x59a565)
NFS4_AT(DAT_0059a56d, 0x59a56d)
NFS4_AT(DAT_0059a575, 0x59a575)
NFS4_AT(DAT_0059a579, 0x59a579)
NFS4_AT(DAT_0059a57d, 0x59a57d)
NFS4_AT(DAT_0059a581, 0x59a581)
NFS4_AT(DAT_0059a585, 0x59a585)
NFS4_AT(DAT_0059a58d, 0x59a58d)
NFS4_AT(DAT_0059a595, 0x59a595)
NFS4_AT(DAT_0059a59d, 0x59a59d)
NFS4_AT(DAT_0059a59e, 0x59a59e)
NFS4_AT(DAT_0059a5a3, 0x59a5a3)
NFS4_AT(DAT_0059a5a4, 0x59a5a4)
NFS4_AT(DAT_0059a5a5, 0x59a5a5)
NFS4_AT(DAT_0059a5a8, 0x59a5a8)
NFS4_AT(DAT_0059a5bc, 0x59a5bc)
NFS4_AT(DAT_0059a5dc, 0x59a5dc)
NFS4_AT(DAT_0059a669, 0x59a669)
NFS4_AT(DAT_0059a685, 0x59a685)
NFS4_AT(DAT_0059a6a2, 0x59a6a2)
NFS4_AT(DAT_0059a704, 0x59a704)
NFS4_AT(g_ini_nfs4, 0x59a710)
NFS4_AT(DAT_0059a718, 0x59a718)
NFS4_AT(DAT_0059a724, 0x59a724)
NFS4_AT(DAT_0059a730, 0x59a730)
NFS4_AT(DAT_0059a744, 0x59a744)
NFS4_AT(DAT_0059a758, 0x59a758)
NFS4_AT(DAT_0059a768, 0x59a768)
NFS4_AT(DAT_0059a770, 0x59a770)
NFS4_AT(DAT_0059a780, 0x59a780)
NFS4_AT(DAT_0059a784, 0x59a784)
NFS4_AT(DAT_0059a790, 0x59a790)
NFS4_AT(g_ini_thrash, 0x59a79c)
NFS4_AT(DAT_0059a7a4, 0x59a7a4)
NFS4_AT(DAT_0059a7ac, 0x59a7ac)
NFS4_AT(DAT_0059a7b4, 0x59a7b4)
NFS4_AT(DAT_0059a7c0, 0x59a7c0)
NFS4_AT(DAT_0059a7d4, 0x59a7d4)
NFS4_AT(DAT_0059a7d8, 0x59a7d8)
NFS4_AT(DAT_0059a7e4, 0x59a7e4)
NFS4_AT(DAT_0059a7f8, 0x59a7f8)
NFS4_AT(DAT_0059a808, 0x59a808)
NFS4_AT(DAT_0059a820, 0x59a820)
NFS4_AT(DAT_0059a9be, 0x59a9be)
NFS4_AT(DAT_0059a9cf, 0x59a9cf)
NFS4_AT(DAT_0059b9bd, 0x59b9bd)
NFS4_AT(DAT_0059b9d1, 0x59b9d1)
NFS4_AT(DAT_0059b9e5, 0x59b9e5)
NFS4_AT(DAT_0059b9f9, 0x59b9f9)
NFS4_AT(DAT_0059bb70, 0x59bb70)
NFS4_AT(DAT_0059bb74, 0x59bb74)
NFS4_AT(DAT_0059bb78, 0x59bb78)
NFS4_AT(DAT_0059bb7c, 0x59bb7c)
NFS4_AT(DAT_0059bb80, 0x59bb80)
NFS4_AT(DAT_0059bb84, 0x59bb84)
NFS4_AT(DAT_0059bb88, 0x59bb88)
NFS4_AT(DAT_0059bb8c, 0x59bb8c)
NFS4_AT(DAT_0059bb90, 0x59bb90)
NFS4_AT(DAT_0059bb94, 0x59bb94)
NFS4_AT(DAT_0059bb98, 0x59bb98)
NFS4_AT(DAT_0059bb9c, 0x59bb9c)
NFS4_AT(DAT_0059bba0, 0x59bba0)
NFS4_AT(DAT_0059bba4, 0x59bba4)
NFS4_AT(DAT_0059bba8, 0x59bba8)
NFS4_AT(DAT_0059bbac, 0x59bbac)
NFS4_AT(DAT_0059bbb0, 0x59bbb0)
NFS4_AT(DAT_0059bbb4, 0x59bbb4)
NFS4_AT(DAT_0059bbb8, 0x59bbb8)
NFS4_AT(DAT_0059bbbc, 0x59bbbc)
NFS4_AT(DAT_0059bbc0, 0x59bbc0)
NFS4_AT(DAT_0059bbc4, 0x59bbc4)
NFS4_AT(DAT_0059bbc8, 0x59bbc8)
NFS4_AT(DAT_0059bbd0, 0x59bbd0)
NFS4_AT(DAT_0059bbd8, 0x59bbd8)
NFS4_AT(DAT_0059bbe0, 0x59bbe0)
NFS4_AT(DAT_0059bbe8, 0x59bbe8)
NFS4_AT(DAT_0059bbec, 0x59bbec)
NFS4_AT(DAT_0059bbf0, 0x59bbf0)
NFS4_AT(DAT_0059bbf4, 0x59bbf4)
NFS4_AT(DAT_0059bbf8, 0x59bbf8)
NFS4_AT(DAT_0059bbfc, 0x59bbfc)
NFS4_AT(DAT_0059bc00, 0x59bc00)
NFS4_AT(DAT_0059bc08, 0x59bc08)
NFS4_AT(DAT_0059bc10, 0x59bc10)
NFS4_AT(DAT_0059bc18, 0x59bc18)
NFS4_AT(DAT_0059bc20, 0x59bc20)
NFS4_AT(DAT_0059bc24, 0x59bc24)
NFS4_AT(DAT_0059bc28, 0x59bc28)
NFS4_AT(DAT_0059bc2c, 0x59bc2c)
NFS4_AT(DAT_0059bc30, 0x59bc30)
NFS4_AT(DAT_0059bc34, 0x59bc34)
NFS4_AT(DAT_0059bc38, 0x59bc38)
NFS4_AT(DAT_0059bc3c, 0x59bc3c)
NFS4_AT(DAT_0059bc40, 0x59bc40)
NFS4_AT(DAT_0059bc44, 0x59bc44)
NFS4_AT(DAT_0059bc48, 0x59bc48)
NFS4_AT(DAT_0059bc4c, 0x59bc4c)
NFS4_AT(DAT_0059bc50, 0x59bc50)
NFS4_AT(DAT_0059bc54, 0x59bc54)
NFS4_AT(DAT_0059bc58, 0x59bc58)
NFS4_AT(DAT_0059bc5c, 0x59bc5c)
NFS4_AT(DAT_0059bc60, 0x59bc60)
NFS4_AT(DAT_0059bc64, 0x59bc64)
NFS4_AT(DAT_0059bc68, 0x59bc68)
NFS4_AT(DAT_0059bc6c, 0x59bc6c)
NFS4_AT(DAT_0059bc70, 0x59bc70)
NFS4_AT(DAT_0059bc74, 0x59bc74)
NFS4_AT(DAT_0059bc78, 0x59bc78)
NFS4_AT(DAT_0059bc7c, 0x59bc7c)
NFS4_AT(DAT_0059bc80, 0x59bc80)
NFS4_AT(DAT_0059bc84, 0x59bc84)
NFS4_AT(DAT_0059bc88, 0x59bc88)
NFS4_AT(DAT_0059bc8c, 0x59bc8c)
NFS4_AT(DAT_0059bc90, 0x59bc90)
NFS4_AT(DAT_0059bc94, 0x59bc94)
NFS4_AT(DAT_0059bc98, 0x59bc98)
NFS4_AT(DAT_0059bc9c, 0x59bc9c)
NFS4_AT(DAT_0059bca0, 0x59bca0)
NFS4_AT(DAT_0059bca4, 0x59bca4)
NFS4_AT(DAT_0059bca8, 0x59bca8)
NFS4_AT(DAT_0059bcac, 0x59bcac)
NFS4_AT(DAT_0059bcb0, 0x59bcb0)
NFS4_AT(DAT_0059bcb4, 0x59bcb4)
NFS4_AT(DAT_0059bcb8, 0x59bcb8)
NFS4_AT(DAT_0059bcbc, 0x59bcbc)
NFS4_AT(DAT_0059bcc0, 0x59bcc0)
NFS4_AT(DAT_0059bcc4, 0x59bcc4)
NFS4_AT(DAT_0059bcc8, 0x59bcc8)
NFS4_AT(DAT_0059bcd0, 0x59bcd0)
NFS4_AT(DAT_0059bcd8, 0x59bcd8)
NFS4_AT(DAT_0059bce0, 0x59bce0)
NFS4_AT(DAT_0059bce8, 0x59bce8)
NFS4_AT(DAT_0059bcec, 0x59bcec)
NFS4_AT(DAT_0059bcf0, 0x59bcf0)
NFS4_AT(DAT_0059bcf4, 0x59bcf4)
NFS4_AT(DAT_0059bcf8, 0x59bcf8)
NFS4_AT(DAT_0059bcfc, 0x59bcfc)
NFS4_AT(DAT_0059bd00, 0x59bd00)
NFS4_AT(DAT_0059bd04, 0x59bd04)
NFS4_AT(DAT_0059bd08, 0x59bd08)
NFS4_AT(DAT_0059bd0c, 0x59bd0c)
NFS4_AT(DAT_0059bd10, 0x59bd10)
NFS4_AT(DAT_0059bd14, 0x59bd14)
NFS4_AT(DAT_0059bd18, 0x59bd18)
NFS4_AT(DAT_0059bd20, 0x59bd20)
NFS4_AT(DAT_0059bd28, 0x59bd28)
NFS4_AT(DAT_0059bd2c, 0x59bd2c)
NFS4_AT(DAT_0059bd30, 0x59bd30)
NFS4_AT(DAT_0059bd34, 0x59bd34)
NFS4_AT(DAT_0059bd38, 0x59bd38)
NFS4_AT(DAT_0059bd40, 0x59bd40)
NFS4_AT(DAT_0059bd48, 0x59bd48)
NFS4_AT(DAT_0059bd50, 0x59bd50)
NFS4_AT(DAT_0059bd58, 0x59bd58)
NFS4_AT(DAT_0059bd5c, 0x59bd5c)
NFS4_AT(DAT_0059bd60, 0x59bd60)
NFS4_AT(DAT_0059bd64, 0x59bd64)
NFS4_AT(DAT_0059bd68, 0x59bd68)
NFS4_AT(DAT_0059bd6c, 0x59bd6c)
NFS4_AT(DAT_0059bd70, 0x59bd70)
NFS4_AT(DAT_0059bd74, 0x59bd74)
NFS4_AT(DAT_0059bd78, 0x59bd78)
NFS4_AT(DAT_0059bd7c, 0x59bd7c)
NFS4_AT(DAT_0059bd80, 0x59bd80)
NFS4_AT(DAT_0059bd88, 0x59bd88)
NFS4_AT(DAT_0059bd90, 0x59bd90)
NFS4_AT(DAT_0059bd94, 0x59bd94)
NFS4_AT(DAT_0059bd98, 0x59bd98)
NFS4_AT(DAT_0059bd9c, 0x59bd9c)
NFS4_AT(DAT_0059bda0, 0x59bda0)
NFS4_AT(DAT_0059bda8, 0x59bda8)
NFS4_AT(DAT_0059bdb0, 0x59bdb0)
NFS4_AT(DAT_0059bdb8, 0x59bdb8)
NFS4_AT(DAT_0059bdbc, 0x59bdbc)
NFS4_AT(DAT_0059bdc0, 0x59bdc0)
NFS4_AT(DAT_0059bdc4, 0x59bdc4)
NFS4_AT(DAT_0059bdc8, 0x59bdc8)
NFS4_AT(DAT_0059bdcc, 0x59bdcc)
NFS4_AT(DAT_0059bdd0, 0x59bdd0)
NFS4_AT(DAT_0059bdd4, 0x59bdd4)
NFS4_AT(DAT_0059bdd8, 0x59bdd8)
NFS4_AT(DAT_0059bddc, 0x59bddc)
NFS4_AT(DAT_0059bde0, 0x59bde0)
NFS4_AT(DAT_0059bde4, 0x59bde4)
NFS4_AT(DAT_0059bde8, 0x59bde8)
NFS4_AT(DAT_0059bdec, 0x59bdec)
NFS4_AT(DAT_0059bdf0, 0x59bdf0)
NFS4_AT(DAT_0059bdf4, 0x59bdf4)
NFS4_AT(DAT_0059bdf8, 0x59bdf8)
NFS4_AT(DAT_0059bdfc, 0x59bdfc)
NFS4_AT(DAT_0059be00, 0x59be00)
NFS4_AT(DAT_0059be04, 0x59be04)
NFS4_AT(DAT_0059be08, 0x59be08)
NFS4_AT(DAT_0059be10, 0x59be10)
NFS4_AT(DAT_0059be18, 0x59be18)
NFS4_AT(DAT_0059be1c, 0x59be1c)
NFS4_AT(DAT_0059be20, 0x59be20)
NFS4_AT(DAT_0059be28, 0x59be28)
NFS4_AT(DAT_0059be30, 0x59be30)
NFS4_AT(DAT_0059be34, 0x59be34)
NFS4_AT(DAT_0059be38, 0x59be38)
NFS4_AT(DAT_0059be3c, 0x59be3c)
NFS4_AT(DAT_0059be40, 0x59be40)
NFS4_AT(DAT_0059be44, 0x59be44)
NFS4_AT(DAT_0059be48, 0x59be48)
NFS4_AT(DAT_0059be4c, 0x59be4c)
NFS4_AT(DAT_0059be50, 0x59be50)
NFS4_AT(DAT_0059be54, 0x59be54)
NFS4_AT(DAT_0059be58, 0x59be58)
NFS4_AT(DAT_0059be5c, 0x59be5c)
NFS4_AT(DAT_0059be60, 0x59be60)
NFS4_AT(DAT_0059be64, 0x59be64)
NFS4_AT(DAT_0059be8b, 0x59be8b)
NFS4_AT(DAT_0059be95, 0x59be95)
NFS4_AT(DAT_0059be98, 0x59be98)
NFS4_AT(DAT_0059be9b, 0x59be9b)
NFS4_AT(DAT_0059be9d, 0x59be9d)
NFS4_AT(DAT_0059bea0, 0x59bea0)
NFS4_AT(DAT_0059bea2, 0x59bea2)
NFS4_AT(DAT_0059bea5, 0x59bea5)
NFS4_AT(DAT_0059bea7, 0x59bea7)
NFS4_AT(DAT_0059beab, 0x59beab)
NFS4_AT(DAT_0059bead, 0x59bead)
NFS4_AT(DAT_0059beb0, 0x59beb0)
NFS4_AT(DAT_0059beb2, 0x59beb2)
NFS4_AT(DAT_0059beb5, 0x59beb5)
NFS4_AT(DAT_0059beb7, 0x59beb7)
NFS4_AT(DAT_0059beba, 0x59beba)
NFS4_AT(DAT_0059bebb, 0x59bebb)
NFS4_AT(DAT_0059bebc, 0x59bebc)
NFS4_AT(DAT_0059c662, 0x59c662)
NFS4_AT(DAT_0059c663, 0x59c663)
NFS4_AT(DAT_0059c664, 0x59c664)
NFS4_AT(DAT_0059c665, 0x59c665)
NFS4_AT(DAT_0059c67b, 0x59c67b)
NFS4_AT(DAT_0059c691, 0x59c691)
NFS4_AT(DAT_0059c6a7, 0x59c6a7)
NFS4_AT(DAT_0059c6b6, 0x59c6b6)
NFS4_AT(DAT_0059c6b8, 0x59c6b8)
NFS4_AT(DAT_0059c6c6, 0x59c6c6)
NFS4_AT(DAT_0059c6dc, 0x59c6dc)
NFS4_AT(DAT_0059c6f2, 0x59c6f2)
NFS4_AT(DAT_0059c708, 0x59c708)
NFS4_AT(DAT_0059c717, 0x59c717)
NFS4_AT(DAT_0059c718, 0x59c718)
NFS4_AT(DAT_0059c72e, 0x59c72e)
NFS4_AT(DAT_0059c744, 0x59c744)
NFS4_AT(DAT_0059c75a, 0x59c75a)
NFS4_AT(DAT_0059c769, 0x59c769)
NFS4_AT(DAT_0059c76c, 0x59c76c)
NFS4_AT(DAT_0059c846, 0x59c846)
NFS4_AT(DAT_0059c887, 0x59c887)
NFS4_AT(DAT_0059c88f, 0x59c88f)
NFS4_AT(DAT_0059c899, 0x59c899)
NFS4_AT(DAT_0059c8aa, 0x59c8aa)
NFS4_AT(DAT_0059c8ab, 0x59c8ab)
NFS4_AT(DAT_0059c8bb, 0x59c8bb)
NFS4_AT(DAT_0059c8bc, 0x59c8bc)
NFS4_AT(DAT_0059c8d4, 0x59c8d4)
NFS4_AT(DAT_0059c8d6, 0x59c8d6)
NFS4_AT(DAT_0059c8e9, 0x59c8e9)
NFS4_AT(DAT_0059c8eb, 0x59c8eb)
NFS4_AT(DAT_0059c8f8, 0x59c8f8)
NFS4_AT(DAT_0059c8fa, 0x59c8fa)
NFS4_AT(DAT_0059c909, 0x59c909)
NFS4_AT(DAT_0059c914, 0x59c914)
NFS4_AT(DAT_0059c915, 0x59c915)
NFS4_AT(DAT_0059c920, 0x59c920)
NFS4_AT(DAT_0059c92d, 0x59c92d)
NFS4_AT(DAT_0059c92e, 0x59c92e)
NFS4_AT(DAT_0059c93b, 0x59c93b)
NFS4_AT(DAT_0059c946, 0x59c946)
NFS4_AT(DAT_0059c947, 0x59c947)
NFS4_AT(DAT_0059c952, 0x59c952)
NFS4_AT(DAT_0059c95f, 0x59c95f)
NFS4_AT(DAT_0059c960, 0x59c960)
NFS4_AT(DAT_0059c96d, 0x59c96d)
NFS4_AT(DAT_0059c978, 0x59c978)
NFS4_AT(DAT_0059c979, 0x59c979)
NFS4_AT(DAT_0059c984, 0x59c984)
NFS4_AT(DAT_0059c991, 0x59c991)
NFS4_AT(DAT_0059c992, 0x59c992)
NFS4_AT(DAT_0059c99f, 0x59c99f)
NFS4_AT(DAT_0059c9aa, 0x59c9aa)
NFS4_AT(DAT_0059c9ab, 0x59c9ab)
NFS4_AT(DAT_0059c9b5, 0x59c9b5)
NFS4_AT(DAT_0059c9c2, 0x59c9c2)
NFS4_AT(DAT_0059c9c3, 0x59c9c3)
NFS4_AT(DAT_0059c9cf, 0x59c9cf)
NFS4_AT(DAT_0059c9d1, 0x59c9d1)
NFS4_AT(DAT_0059c9eb, 0x59c9eb)
NFS4_AT(DAT_0059c9ed, 0x59c9ed)
NFS4_AT(DAT_0059e08e, 0x59e08e)
NFS4_AT(DAT_0059e093, 0x59e093)
NFS4_AT(DAT_0059e0ff, 0x59e0ff)
NFS4_AT(DAT_0059e158, 0x59e158)
NFS4_AT(DAT_0059e16c, 0x59e16c)
NFS4_AT(DAT_0059e177, 0x59e177)
NFS4_AT(DAT_0059e17b, 0x59e17b)
NFS4_AT(DAT_0059e17f, 0x59e17f)
NFS4_AT(DAT_0059e187, 0x59e187)
NFS4_AT(DAT_0059e18f, 0x59e18f)
NFS4_AT(DAT_0059e19e, 0x59e19e)
NFS4_AT(DAT_0059e1a8, 0x59e1a8)
NFS4_AT(DAT_0059e1b1, 0x59e1b1)
NFS4_AT(DAT_0059e1b8, 0x59e1b8)
NFS4_AT(DAT_0059e1c1, 0x59e1c1)
NFS4_AT(DAT_0059e1d0, 0x59e1d0)
NFS4_AT(DAT_0059e1d9, 0x59e1d9)
NFS4_AT(DAT_0059e217, 0x59e217)
NFS4_AT(DAT_0059e21f, 0x59e21f)
NFS4_AT(DAT_0059e227, 0x59e227)
NFS4_AT(DAT_0059e22b, 0x59e22b)
NFS4_AT(DAT_0059e22f, 0x59e22f)
NFS4_AT(DAT_0059e233, 0x59e233)
NFS4_AT(DAT_0059e237, 0x59e237)
NFS4_AT(DAT_0059e23f, 0x59e23f)
NFS4_AT(DAT_0059e247, 0x59e247)
NFS4_AT(DAT_0059e24f, 0x59e24f)
NFS4_AT(DAT_0059e257, 0x59e257)
NFS4_AT(DAT_0059e25f, 0x59e25f)
NFS4_AT(DAT_0059e263, 0x59e263)
NFS4_AT(DAT_0059e267, 0x59e267)
NFS4_AT(DAT_0059e26f, 0x59e26f)
NFS4_AT(DAT_0059e277, 0x59e277)
NFS4_AT(DAT_0059e27b, 0x59e27b)
NFS4_AT(DAT_0059e27f, 0x59e27f)
NFS4_AT(DAT_0059e287, 0x59e287)
NFS4_AT(DAT_0059e28f, 0x59e28f)
NFS4_AT(DAT_0059e297, 0x59e297)
NFS4_AT(DAT_0059e29b, 0x59e29b)
NFS4_AT(DAT_0059e29f, 0x59e29f)
NFS4_AT(DAT_0059e2a3, 0x59e2a3)
NFS4_AT(DAT_0059e2a7, 0x59e2a7)
NFS4_AT(DAT_0059e2af, 0x59e2af)
NFS4_AT(DAT_0059e2b7, 0x59e2b7)
NFS4_AT(DAT_0059e2bf, 0x59e2bf)
NFS4_AT(DAT_0059e2c7, 0x59e2c7)
NFS4_AT(DAT_0059e2cb, 0x59e2cb)
NFS4_AT(DAT_0059e2cf, 0x59e2cf)
NFS4_AT(DAT_0059e2d7, 0x59e2d7)
NFS4_AT(DAT_0059e2db, 0x59e2db)
NFS4_AT(DAT_0059e2df, 0x59e2df)
NFS4_AT(DAT_0059e2e7, 0x59e2e7)
NFS4_AT(DAT_0059e2ef, 0x59e2ef)
NFS4_AT(DAT_0059e2f7, 0x59e2f7)
NFS4_AT(DAT_0059e2ff, 0x59e2ff)
NFS4_AT(DAT_0059e307, 0x59e307)
NFS4_AT(DAT_0059e30f, 0x59e30f)
NFS4_AT(DAT_0059e317, 0x59e317)
NFS4_AT(DAT_0059e31b, 0x59e31b)
NFS4_AT(DAT_0059e31f, 0x59e31f)
NFS4_AT(DAT_0059e323, 0x59e323)
NFS4_AT(DAT_0059e327, 0x59e327)
NFS4_AT(DAT_0059e32f, 0x59e32f)
NFS4_AT(DAT_0059e337, 0x59e337)
NFS4_AT(DAT_0059e33f, 0x59e33f)
NFS4_AT(DAT_0059e347, 0x59e347)
NFS4_AT(DAT_0059e34f, 0x59e34f)
NFS4_AT(DAT_0059e353, 0x59e353)
NFS4_AT(DAT_0059e357, 0x59e357)
NFS4_AT(DAT_0059e35b, 0x59e35b)
NFS4_AT(DAT_0059e35f, 0x59e35f)
NFS4_AT(DAT_0059e367, 0x59e367)
NFS4_AT(DAT_0059e36b, 0x59e36b)
NFS4_AT(DAT_0059e36f, 0x59e36f)
NFS4_AT(DAT_0059e3b3, 0x59e3b3)
NFS4_AT(DAT_0059e3b7, 0x59e3b7)
NFS4_AT(DAT_0059e3bf, 0x59e3bf)
NFS4_AT(DAT_0059e3c7, 0x59e3c7)
NFS4_AT(DAT_0059e3cb, 0x59e3cb)
NFS4_AT(DAT_0059e3cf, 0x59e3cf)
NFS4_AT(DAT_0059e3ef, 0x59e3ef)
NFS4_AT(DAT_0059e3f7, 0x59e3f7)
NFS4_AT(DAT_0059e3ff, 0x59e3ff)
NFS4_AT(DAT_0059e407, 0x59e407)
NFS4_AT(DAT_0059e40f, 0x59e40f)
NFS4_AT(DAT_0059e523, 0x59e523)
NFS4_AT(DAT_0059e526, 0x59e526)
NFS4_AT(DAT_0059e69b, 0x59e69b)
NFS4_AT(DAT_0059e69f, 0x59e69f)
NFS4_AT(DAT_0059e6cd, 0x59e6cd)
NFS4_AT(g_s_ent_list, 0x59e6f6)
NFS4_AT(g_s_lobbytag, 0x59e713)
NFS4_AT(g_s_ent_btn, 0x59e714)
NFS4_AT(g_s_pw_init, 0x59e74f)
NFS4_AT(g_s_ent_room, 0x59e750)
NFS4_AT(g_s_pw_init2, 0x59e755)
NFS4_AT(g_s_numfmt, 0x59e756)
NFS4_AT(g_str_apppath1, 0x59ea28)
NFS4_AT(g_str_leave1, 0x59ea66)
NFS4_AT(g_str_create, 0x59ea6e)
NFS4_AT(g_str_sep, 0x59ea77)
NFS4_AT(g_str_apppath2, 0x59ea7f)
NFS4_AT(g_str_leave2, 0x59eabd)
NFS4_AT(g_cb_tag, 0x59eac5)
NFS4_AT(DAT_0059eac6, 0x59eac6)
NFS4_AT(DAT_0059eada, 0x59eada)
NFS4_AT(DAT_0059eaee, 0x59eaee)
NFS4_AT(DAT_0059eb02, 0x59eb02)
NFS4_AT(DAT_0059eb11, 0x59eb11)
NFS4_AT(DAT_0059eb25, 0x59eb25)
NFS4_AT(DAT_0059eb39, 0x59eb39)
NFS4_AT(DAT_0059eb4d, 0x59eb4d)
NFS4_AT(DAT_0059eb78, 0x59eb78)
NFS4_AT(DAT_0059eb7d, 0x59eb7d)
NFS4_AT(DAT_0059eb82, 0x59eb82)
NFS4_AT(DAT_0059eb87, 0x59eb87)
NFS4_AT(DAT_0059eb8c, 0x59eb8c)
NFS4_AT(DAT_0059eb91, 0x59eb91)
NFS4_AT(DAT_0059ec5a, 0x59ec5a)
NFS4_AT(DAT_0059ec60, 0x59ec60)
NFS4_AT(DAT_0059ec64, 0x59ec64)
NFS4_AT(DAT_0059ec68, 0x59ec68)
NFS4_AT(DAT_0059ec71, 0x59ec71)
NFS4_AT(DAT_0059ec79, 0x59ec79)
NFS4_AT(DAT_0059ec81, 0x59ec81)
NFS4_AT(DAT_0059ec89, 0x59ec89)
NFS4_AT(DAT_0059ec91, 0x59ec91)
NFS4_AT(DAT_0059ec99, 0x59ec99)
NFS4_AT(DAT_0059eca1, 0x59eca1)
NFS4_AT(DAT_0059eca9, 0x59eca9)
NFS4_AT(DAT_0059ecb1, 0x59ecb1)
NFS4_AT(DAT_0059ecb9, 0x59ecb9)
NFS4_AT(DAT_0059ecc1, 0x59ecc1)
NFS4_AT(DAT_0059ecc9, 0x59ecc9)
NFS4_AT(DAT_0059ecd1, 0x59ecd1)
NFS4_AT(DAT_0059ecf5, 0x59ecf5)
NFS4_AT(DAT_0059ecf9, 0x59ecf9)
NFS4_AT(DAT_0059ed01, 0x59ed01)
NFS4_AT(DAT_0059ed05, 0x59ed05)
NFS4_AT(DAT_0059ed09, 0x59ed09)
NFS4_AT(DAT_0059ed2d, 0x59ed2d)
NFS4_AT(DAT_0059ed31, 0x59ed31)
NFS4_AT(DAT_0059ed39, 0x59ed39)
NFS4_AT(DAT_0059ed3d, 0x59ed3d)
NFS4_AT(DAT_0059ed3e, 0x59ed3e)
NFS4_AT(DAT_0059ed5e, 0x59ed5e)
NFS4_AT(DAT_0059ed66, 0x59ed66)
NFS4_AT(DAT_0059ed6a, 0x59ed6a)
NFS4_AT(DAT_0059ed6e, 0x59ed6e)
NFS4_AT(g_k_quad_avg, 0x59ed72)
NFS4_AT(g_k_tri_avg, 0x59ed76)
NFS4_AT(g_k_range_num, 0x59ed7a)
NFS4_AT(g_k_far_bias_scale, 0x59ed7e)
NFS4_AT(DAT_0059ed82, 0x59ed82)
NFS4_AT(DAT_0059ed8a, 0x59ed8a)
NFS4_AT(DAT_0059ed8e, 0x59ed8e)
NFS4_AT(DAT_0059ed92, 0x59ed92)
NFS4_AT(DAT_0059ed9a, 0x59ed9a)
NFS4_AT(DAT_0059eda2, 0x59eda2)
NFS4_AT(DAT_0059edaa, 0x59edaa)
NFS4_AT(DAT_0059edb2, 0x59edb2)
NFS4_AT(g_k_speed_scale, 0x59edba)
NFS4_AT(g_k_speed_rev, 0x59edbe)
NFS4_AT(g_k_extrap, 0x59edc2)
NFS4_AT(g_k_pos_pack, 0x59edc6)
NFS4_AT(g_k_pos_unpack, 0x59edca)
NFS4_AT(g_k_vel_pack, 0x59edce)
NFS4_AT(g_k_vel_unpack, 0x59edd2)
NFS4_AT(g_k_quat_pack, 0x59edd6)
NFS4_AT(g_k_quat_unpack, 0x59edda)
NFS4_AT(DAT_0059edeb, 0x59edeb)
NFS4_AT(g_k_lane_edge_r, 0x59eea5)
NFS4_AT(g_k_lane_edge_l, 0x59eea9)
NFS4_AT(g_k_lane_half, 0x59eead)
NFS4_AT(g_k_half_width_scale, 0x59eeb1)
NFS4_AT(g_k_edge_scale, 0x59eeb5)
NFS4_AT(g_k_strip_scale, 0x59eeb9)
NFS4_AT(g_k_height_offset, 0x59eebd)
NFS4_AT(g_k_blink_scale, 0x59eec5)
NFS4_AT(g_k_near_z, 0x59eecd)
NFS4_AT(g_k_hi, 0x59eed5)
NFS4_AT(g_k_lo, 0x59eedd)
NFS4_AT(DAT_0059eef5, 0x59eef5)
NFS4_AT(DAT_0059eefd, 0x59eefd)
NFS4_AT(DAT_0059ef05, 0x59ef05)
NFS4_AT(DAT_0059ef0d, 0x59ef0d)
NFS4_AT(DAT_0059ef15, 0x59ef15)
NFS4_AT(DAT_0059ef1d, 0x59ef1d)
NFS4_AT(DAT_0059ef25, 0x59ef25)
NFS4_AT(DAT_0059ef2d, 0x59ef2d)
NFS4_AT(DAT_0059ef35, 0x59ef35)
NFS4_AT(DAT_0059ef3d, 0x59ef3d)
NFS4_AT(DAT_0059ef45, 0x59ef45)
NFS4_AT(DAT_0059ef4d, 0x59ef4d)
NFS4_AT(DAT_0059ef55, 0x59ef55)
NFS4_AT(DAT_0059ef5d, 0x59ef5d)
NFS4_AT(DAT_0059ef61, 0x59ef61)
NFS4_AT(DAT_0059ef65, 0x59ef65)
NFS4_AT(DAT_0059ef6d, 0x59ef6d)
NFS4_AT(DAT_0059ef71, 0x59ef71)
NFS4_AT(DAT_0059ef75, 0x59ef75)
NFS4_AT(DAT_0059ef7d, 0x59ef7d)
NFS4_AT(DAT_0059ef85, 0x59ef85)
NFS4_AT(DAT_0059ef89, 0x59ef89)
NFS4_AT(DAT_0059ef9d, 0x59ef9d)
NFS4_AT(DAT_0059efa5, 0x59efa5)
NFS4_AT(DAT_0059efcd, 0x59efcd)
NFS4_AT(DAT_0059eff1, 0x59eff1)
NFS4_AT(DAT_0059eff5, 0x59eff5)
NFS4_AT(DAT_0059f024, 0x59f024)
NFS4_AT(DAT_0059f025, 0x59f025)
NFS4_AT(DAT_0059f026, 0x59f026)
NFS4_AT(DAT_0059f045, 0x59f045)
NFS4_AT(DAT_0059f058, 0x59f058)
NFS4_AT(DAT_0059f05c, 0x59f05c)
NFS4_AT(DAT_0059f060, 0x59f060)
NFS4_AT(DAT_0059f064, 0x59f064)
NFS4_AT(DAT_0059f068, 0x59f068)
NFS4_AT(DAT_0059f070, 0x59f070)
NFS4_AT(DAT_0059f088, 0x59f088)
NFS4_AT(DAT_0059f08c, 0x59f08c)
NFS4_AT(DAT_0059f0a8, 0x59f0a8)
NFS4_AT(DAT_0059f0b0, 0x59f0b0)
NFS4_AT(DAT_0059f0df, 0x59f0df)
NFS4_AT(DAT_0059f105, 0x59f105)
NFS4_AT(DAT_0059f128, 0x59f128)
NFS4_AT(DAT_0059f14f, 0x59f14f)
NFS4_AT(DAT_0059f176, 0x59f176)
NFS4_AT(DAT_0059f19e, 0x59f19e)
NFS4_AT(DAT_0059f1c5, 0x59f1c5)
NFS4_AT(DAT_0059f1ee, 0x59f1ee)
NFS4_AT(DAT_0059f225, 0x59f225)
NFS4_AT(DAT_0059f248, 0x59f248)
NFS4_AT(DAT_0059f273, 0x59f273)
NFS4_AT(DAT_0059f29b, 0x59f29b)
NFS4_AT(DAT_0059f2c5, 0x59f2c5)
NFS4_AT(DAT_0059f2ef, 0x59f2ef)
NFS4_AT(DAT_0059f31c, 0x59f31c)
NFS4_AT(DAT_0059f343, 0x59f343)
NFS4_AT(DAT_0059f379, 0x59f379)
NFS4_AT(DAT_0059f3a1, 0x59f3a1)
NFS4_AT(DAT_0059f3cd, 0x59f3cd)
NFS4_AT(DAT_0059f3fc, 0x59f3fc)
NFS4_AT(DAT_0059f42b, 0x59f42b)
NFS4_AT(DAT_0059f455, 0x59f455)
NFS4_AT(DAT_0059f47c, 0x59f47c)
NFS4_AT(DAT_0059f4a3, 0x59f4a3)
NFS4_AT(DAT_0059f4cd, 0x59f4cd)
NFS4_AT(DAT_0059f4f6, 0x59f4f6)
NFS4_AT(DAT_0059f524, 0x59f524)
NFS4_AT(DAT_0059f549, 0x59f549)
NFS4_AT(DAT_0059f56d, 0x59f56d)
NFS4_AT(DAT_0059f595, 0x59f595)
NFS4_AT(DAT_0059f5d1, 0x59f5d1)
NFS4_AT(DAT_0059f603, 0x59f603)
NFS4_AT(DAT_0059f62c, 0x59f62c)
NFS4_AT(DAT_0059f652, 0x59f652)
NFS4_AT(DAT_0059f680, 0x59f680)
NFS4_AT(DAT_0059f6ab, 0x59f6ab)
NFS4_AT(DAT_0059f6d7, 0x59f6d7)
NFS4_AT(DAT_0059f704, 0x59f704)
NFS4_AT(DAT_0059f8ba, 0x59f8ba)
NFS4_AT(DAT_0059f8d2, 0x59f8d2)
NFS4_AT(DAT_0059f8d6, 0x59f8d6)
NFS4_AT(DAT_0059f8da, 0x59f8da)
NFS4_AT(DAT_0059f8de, 0x59f8de)
NFS4_AT(DAT_0059f8e2, 0x59f8e2)
NFS4_AT(DAT_0059f8e6, 0x59f8e6)
NFS4_AT(DAT_0059f8ea, 0x59f8ea)
NFS4_AT(DAT_0059f8ee, 0x59f8ee)
NFS4_AT(g_text_fmt, 0x5a9507)
NFS4_AT(g_empty_str, 0x5a956b)
NFS4_AT(DAT_005a9584, 0x5a9584)
NFS4_AT(DAT_005a9585, 0x5a9585)
NFS4_AT(DAT_005a9586, 0x5a9586)
NFS4_AT(DAT_005a9591, 0x5a9591)
NFS4_AT(DAT_005a959c, 0x5a959c)
NFS4_AT(DAT_005a95ad, 0x5a95ad)
NFS4_AT(DAT_005a95b2, 0x5a95b2)
NFS4_AT(DAT_005a95b7, 0x5a95b7)
NFS4_AT(DAT_005a95bc, 0x5a95bc)
NFS4_AT(DAT_005a95c1, 0x5a95c1)
NFS4_AT(DAT_005a95c6, 0x5a95c6)
NFS4_AT(DAT_005a95cb, 0x5a95cb)
NFS4_AT(DAT_005a95d0, 0x5a95d0)
NFS4_AT(DAT_005a95d5, 0x5a95d5)
NFS4_AT(DAT_005a95da, 0x5a95da)
NFS4_AT(DAT_005a95df, 0x5a95df)
NFS4_AT(DAT_005a95e4, 0x5a95e4)
NFS4_AT(DAT_005a95e9, 0x5a95e9)
NFS4_AT(DAT_005a95ee, 0x5a95ee)
NFS4_AT(DAT_005a95f3, 0x5a95f3)
NFS4_AT(DAT_005a95f8, 0x5a95f8)
NFS4_AT(DAT_005a95fd, 0x5a95fd)
NFS4_AT(DAT_005a9602, 0x5a9602)
NFS4_AT(DAT_005a9607, 0x5a9607)
NFS4_AT(DAT_005a960c, 0x5a960c)
NFS4_AT(DAT_005a9611, 0x5a9611)
NFS4_AT(DAT_005a9616, 0x5a9616)
NFS4_AT(DAT_005a961b, 0x5a961b)
NFS4_AT(DAT_005a9620, 0x5a9620)
NFS4_AT(DAT_005a9625, 0x5a9625)
NFS4_AT(DAT_005a962c, 0x5a962c)
NFS4_AT(DAT_005a9634, 0x5a9634)
NFS4_AT(DAT_005a963c, 0x5a963c)
NFS4_AT(DAT_005a9644, 0x5a9644)
NFS4_AT(DAT_005a964c, 0x5a964c)
NFS4_AT(DAT_005a964d, 0x5a964d)
NFS4_AT(DAT_005a9671, 0x5a9671)
NFS4_AT(DAT_005a9672, 0x5a9672)
NFS4_AT(DAT_005a9673, 0x5a9673)
NFS4_AT(DAT_005a9674, 0x5a9674)
NFS4_AT(DAT_005a967d, 0x5a967d)
NFS4_AT(DAT_005a967e, 0x5a967e)
NFS4_AT(DAT_005a967f, 0x5a967f)
NFS4_AT(DAT_005a9699, 0x5a9699)
NFS4_AT(DAT_005a96b3, 0x5a96b3)
NFS4_AT(DAT_005a96cd, 0x5a96cd)
NFS4_AT(DAT_005a96ec, 0x5a96ec)
NFS4_AT(DAT_005a96f4, 0x5a96f4)
NFS4_AT(DAT_005a9704, 0x5a9704)
NFS4_AT(DAT_005a970c, 0x5a970c)
NFS4_AT(DAT_005a9710, 0x5a9710)
NFS4_AT(DAT_005a971c, 0x5a971c)
NFS4_AT(DAT_005a9724, 0x5a9724)
NFS4_AT(DAT_005a972c, 0x5a972c)
NFS4_AT(DAT_005a9734, 0x5a9734)
NFS4_AT(DAT_005a973c, 0x5a973c)
NFS4_AT(g_k_angle, 0x5a9744)
NFS4_AT(g_k_pos, 0x5a9748)
NFS4_AT(g_k_scale_a, 0x5a974c)
NFS4_AT(g_k_scale_b, 0x5a9754)
NFS4_AT(g_k_glow_a, 0x5a975c)
NFS4_AT(g_k_glow_b, 0x5a9764)
NFS4_AT(g_k_rand, 0x5a976c)
NFS4_AT(DAT_005a9770, 0x5a9770)
NFS4_AT(DAT_005a9774, 0x5a9774)
NFS4_AT(g_k0, 0x5a9778)
NFS4_AT(g_k1, 0x5a9780)
NFS4_AT(g_k2, 0x5a9788)
NFS4_AT(g_k3, 0x5a9790)
NFS4_AT(g_lens_k, 0x5a9798)
NFS4_AT(DAT_005a97a0, 0x5a97a0)
NFS4_AT(DAT_005a97ab, 0x5a97ab)
NFS4_AT(DAT_005a97b7, 0x5a97b7)
NFS4_AT(DAT_005a97c5, 0x5a97c5)
NFS4_AT(DAT_005a97d4, 0x5a97d4)
NFS4_AT(DAT_005a97e2, 0x5a97e2)
NFS4_AT(DAT_005a97f7, 0x5a97f7)
NFS4_AT(DAT_005a9801, 0x5a9801)
NFS4_AT(DAT_005a9819, 0x5a9819)
NFS4_AT(DAT_005a982e, 0x5a982e)
NFS4_AT(DAT_005a9845, 0x5a9845)
NFS4_AT(DAT_005a985d, 0x5a985d)
NFS4_AT(DAT_005a9875, 0x5a9875)
NFS4_AT(DAT_005a9881, 0x5a9881)
NFS4_AT(DAT_005a988f, 0x5a988f)
NFS4_AT(DAT_005a989e, 0x5a989e)
NFS4_AT(DAT_005a98ac, 0x5a98ac)
NFS4_AT(DAT_005a98bd, 0x5a98bd)
NFS4_AT(DAT_005a98d2, 0x5a98d2)
NFS4_AT(DAT_005a98e0, 0x5a98e0)
NFS4_AT(DAT_005a98e4, 0x5a98e4)
NFS4_AT(DAT_005a98e8, 0x5a98e8)
NFS4_AT(DAT_005a98ec, 0x5a98ec)
NFS4_AT(DAT_005a98f0, 0x5a98f0)
NFS4_AT(DAT_005a98f8, 0x5a98f8)
NFS4_AT(DAT_005a98fb, 0x5a98fb)
NFS4_AT(DAT_005a98fe, 0x5a98fe)
NFS4_AT(DAT_005a9901, 0x5a9901)
NFS4_AT(DAT_005a9904, 0x5a9904)
NFS4_AT(DAT_005a9907, 0x5a9907)
NFS4_AT(g_suffix, 0x5a991c)
NFS4_AT(DAT_005a9948, 0x5a9948)
NFS4_AT(DAT_005a994d, 0x5a994d)
NFS4_AT(DAT_005a9951, 0x5a9951)
NFS4_AT(DAT_005a9959, 0x5a9959)
NFS4_AT(DAT_005a995d, 0x5a995d)
NFS4_AT(DAT_005a995e, 0x5a995e)
NFS4_AT(DAT_005a995f, 0x5a995f)
NFS4_AT(DAT_005a9961, 0x5a9961)
NFS4_AT(DAT_005a9969, 0x5a9969)
NFS4_AT(DAT_005a9971, 0x5a9971)
NFS4_AT(DAT_005a9979, 0x5a9979)
NFS4_AT(DAT_005a9981, 0x5a9981)
NFS4_AT(DAT_005a9989, 0x5a9989)
NFS4_AT(DAT_005a99b3, 0x5a99b3)
NFS4_AT(DAT_005a99fe, 0x5a99fe)
NFS4_AT(DAT_005a9a4c, 0x5a9a4c)
NFS4_AT(DAT_005a9aa4, 0x5a9aa4)
NFS4_AT(DAT_005a9af6, 0x5a9af6)
NFS4_AT(DAT_005a9b29, 0x5a9b29)
NFS4_AT(DAT_005a9b6a, 0x5a9b6a)
NFS4_AT(DAT_005a9b6f, 0x5a9b6f)
NFS4_AT(DAT_005a9b7e, 0x5a9b7e)
NFS4_AT(DAT_005a9b91, 0x5a9b91)
NFS4_AT(DAT_005a9ba4, 0x5a9ba4)
NFS4_AT(DAT_005a9bb7, 0x5a9bb7)
NFS4_AT(DAT_005a9bca, 0x5a9bca)
NFS4_AT(DAT_005a9bdd, 0x5a9bdd)
NFS4_AT(DAT_005a9bf1, 0x5a9bf1)
NFS4_AT(DAT_005a9c05, 0x5a9c05)
NFS4_AT(DAT_005a9c19, 0x5a9c19)
NFS4_AT(DAT_005a9c39, 0x5a9c39)
NFS4_AT(DAT_005a9c3e, 0x5a9c3e)
NFS4_AT(DAT_005a9c6e, 0x5a9c6e)
NFS4_AT(DAT_005a9c77, 0x5a9c77)
NFS4_AT(DAT_005a9c78, 0x5a9c78)
NFS4_AT(DAT_005a9c79, 0x5a9c79)
NFS4_AT(DAT_005a9c7a, 0x5a9c7a)
NFS4_AT(DAT_005a9c7b, 0x5a9c7b)
NFS4_AT(DAT_005a9c84, 0x5a9c84)
NFS4_AT(DAT_005a9c85, 0x5a9c85)
NFS4_AT(DAT_005a9c86, 0x5a9c86)
NFS4_AT(DAT_005a9c87, 0x5a9c87)
NFS4_AT(DAT_005a9c88, 0x5a9c88)
NFS4_AT(DAT_005a9c89, 0x5a9c89)
NFS4_AT(DAT_005a9c8a, 0x5a9c8a)
NFS4_AT(DAT_005a9c8b, 0x5a9c8b)
NFS4_AT(DAT_005a9c8c, 0x5a9c8c)
NFS4_AT(DAT_005a9c8d, 0x5a9c8d)
NFS4_AT(DAT_005a9cba, 0x5a9cba)
NFS4_AT(DAT_005a9cce, 0x5a9cce)
NFS4_AT(DAT_005a9ccf, 0x5a9ccf)
NFS4_AT(DAT_005a9cd0, 0x5a9cd0)
NFS4_AT(DAT_005a9cd1, 0x5a9cd1)
NFS4_AT(DAT_005a9cd2, 0x5a9cd2)
NFS4_AT(DAT_005a9cd3, 0x5a9cd3)
NFS4_AT(DAT_005a9cd4, 0x5a9cd4)
NFS4_AT(DAT_005a9cd5, 0x5a9cd5)
NFS4_AT(DAT_005a9cd6, 0x5a9cd6)
NFS4_AT(DAT_005a9cd7, 0x5a9cd7)
NFS4_AT(DAT_005a9cd8, 0x5a9cd8)
NFS4_AT(DAT_005a9cd9, 0x5a9cd9)
NFS4_AT(DAT_005a9cda, 0x5a9cda)
NFS4_AT(DAT_005a9cdb, 0x5a9cdb)
NFS4_AT(DAT_005a9cdc, 0x5a9cdc)
NFS4_AT(DAT_005a9cdd, 0x5a9cdd)
NFS4_AT(DAT_005a9cde, 0x5a9cde)
NFS4_AT(DAT_005a9cdf, 0x5a9cdf)
NFS4_AT(DAT_005a9ce0, 0x5a9ce0)
NFS4_AT(DAT_005a9ce1, 0x5a9ce1)
NFS4_AT(DAT_005a9ce2, 0x5a9ce2)
NFS4_AT(DAT_005a9ce3, 0x5a9ce3)
NFS4_AT(DAT_005a9ce4, 0x5a9ce4)
NFS4_AT(DAT_005a9ce5, 0x5a9ce5)
NFS4_AT(DAT_005a9ce6, 0x5a9ce6)
NFS4_AT(DAT_005a9ce7, 0x5a9ce7)
NFS4_AT(DAT_005a9ce8, 0x5a9ce8)
NFS4_AT(DAT_005a9ce9, 0x5a9ce9)
NFS4_AT(DAT_005a9cea, 0x5a9cea)
NFS4_AT(DAT_005a9ceb, 0x5a9ceb)
NFS4_AT(DAT_005a9cec, 0x5a9cec)
NFS4_AT(DAT_005a9ced, 0x5a9ced)
NFS4_AT(DAT_005a9cee, 0x5a9cee)
NFS4_AT(DAT_005a9cef, 0x5a9cef)
NFS4_AT(DAT_005a9cf0, 0x5a9cf0)
NFS4_AT(DAT_005a9cf1, 0x5a9cf1)
NFS4_AT(DAT_005a9cf2, 0x5a9cf2)
NFS4_AT(DAT_005a9cf3, 0x5a9cf3)
NFS4_AT(DAT_005a9cf4, 0x5a9cf4)
NFS4_AT(DAT_005a9d21, 0x5a9d21)
NFS4_AT(DAT_005a9d26, 0x5a9d26)
NFS4_AT(DAT_005a9d2b, 0x5a9d2b)
NFS4_AT(DAT_005a9d87, 0x5a9d87)
NFS4_AT(DAT_005a9d8b, 0x5a9d8b)
NFS4_AT(DAT_005a9d8f, 0x5a9d8f)
NFS4_AT(DAT_005a9d93, 0x5a9d93)
NFS4_AT(DAT_005a9d97, 0x5a9d97)
NFS4_AT(DAT_005a9d9b, 0x5a9d9b)
NFS4_AT(DAT_005a9d9f, 0x5a9d9f)
NFS4_AT(DAT_005a9da3, 0x5a9da3)
NFS4_AT(DAT_005a9dab, 0x5a9dab)
NFS4_AT(DAT_005a9dcb, 0x5a9dcb)
NFS4_AT(DAT_005a9dd3, 0x5a9dd3)
NFS4_AT(DAT_005a9ddb, 0x5a9ddb)
NFS4_AT(DAT_005a9de3, 0x5a9de3)
NFS4_AT(DAT_005a9deb, 0x5a9deb)
NFS4_AT(DAT_005a9df3, 0x5a9df3)
NFS4_AT(DAT_005a9dfb, 0x5a9dfb)
NFS4_AT(DAT_005a9e03, 0x5a9e03)
NFS4_AT(g_turns_to_rad, 0x5a9e68)
NFS4_AT(g_turns_to_rad_c, 0x5a9e70)
NFS4_AT(g_rad_to_turns, 0x5a9e78)
NFS4_AT(g_rad_to_turns_b, 0x5a9e80)
NFS4_AT(g_float_magic, 0x5aa0ec)
NFS4_AT(DAT_005aa0f4, 0x5aa0f4)
NFS4_AT(DAT_005aa118, 0x5aa118)
NFS4_AT(DAT_005aa1a0, 0x5aa1a0)
NFS4_AT(k_scale, 0x5aa248)
NFS4_AT(k_65536, 0x5aa24c)
NFS4_AT(g_tag_reader, 0x5aa250)
NFS4_AT(g_tag_file, 0x5aa25c)
NFS4_AT(DAT_005aa270, 0x5aa270)
NFS4_AT(g_yuv_k1, 0x5aa27c)
NFS4_AT(g_yuv_k2, 0x5aa284)
NFS4_AT(g_yuv_k3, 0x5aa28c)
NFS4_AT(g_yuv_k4, 0x5aa294)
NFS4_AT(g_yuv_k0, 0x5aa29c)
NFS4_AT(DAT_005aa2b0, 0x5aa2b0)
NFS4_AT(DAT_005aa2b8, 0x5aa2b8)
NFS4_AT(DAT_005aa4bc, 0x5aa4bc)
NFS4_AT(DAT_005aa4c0, 0x5aa4c0)
NFS4_AT(DAT_005aa4d0, 0x5aa4d0)
NFS4_AT(DAT_005aa4e8, 0x5aa4e8)
NFS4_AT(DAT_005aa4f8, 0x5aa4f8)
NFS4_AT(DAT_005aa50c, 0x5aa50c)
NFS4_AT(DAT_005aa524, 0x5aa524)
NFS4_AT(DAT_005aa53c, 0x5aa53c)
NFS4_AT(DAT_005aa550, 0x5aa550)
NFS4_AT(DAT_005aa56c, 0x5aa56c)
NFS4_AT(DAT_005aa588, 0x5aa588)
NFS4_AT(DAT_005aa59c, 0x5aa59c)
NFS4_AT(DAT_005aa5b4, 0x5aa5b4)
NFS4_AT(DAT_005aa5c8, 0x5aa5c8)
NFS4_AT(DAT_005aa5e0, 0x5aa5e0)
NFS4_AT(DAT_005aa5f8, 0x5aa5f8)
NFS4_AT(DAT_005aa610, 0x5aa610)
NFS4_AT(DAT_005aa628, 0x5aa628)
NFS4_AT(DAT_005aa638, 0x5aa638)
NFS4_AT(DAT_005aa648, 0x5aa648)
NFS4_AT(DAT_005aa660, 0x5aa660)
NFS4_AT(DAT_005aa674, 0x5aa674)
NFS4_AT(DAT_005aa688, 0x5aa688)
NFS4_AT(DAT_005aa69c, 0x5aa69c)
NFS4_AT(DAT_005aa6b4, 0x5aa6b4)
NFS4_AT(DAT_005aa6c8, 0x5aa6c8)
NFS4_AT(DAT_005aa6e0, 0x5aa6e0)
NFS4_AT(DAT_005aa6f8, 0x5aa6f8)
NFS4_AT(DAT_005aa708, 0x5aa708)
NFS4_AT(DAT_005aa71c, 0x5aa71c)
NFS4_AT(DAT_005aa730, 0x5aa730)
NFS4_AT(DAT_005aa744, 0x5aa744)
NFS4_AT(DAT_005aa75c, 0x5aa75c)
NFS4_AT(DAT_005aa770, 0x5aa770)
NFS4_AT(DAT_005aa788, 0x5aa788)
NFS4_AT(DAT_005aa79c, 0x5aa79c)
NFS4_AT(DAT_005aa7ac, 0x5aa7ac)
NFS4_AT(DAT_005aa7c0, 0x5aa7c0)
NFS4_AT(DAT_005aa7d4, 0x5aa7d4)
NFS4_AT(DAT_005aa7dc, 0x5aa7dc)
NFS4_AT(g_tail_magic, 0x5aa7e0)
NFS4_AT(DAT_005aa8f0, 0x5aa8f0)
NFS4_AT(DAT_005aa904, 0x5aa904)
NFS4_AT(DAT_005aa924, 0x5aa924)
NFS4_AT(DAT_005aa998, 0x5aa998)
NFS4_AT(DAT_005aaa44, 0x5aaa44)
NFS4_AT(DAT_005aaa4c, 0x5aaa4c)
NFS4_AT(DAT_005aaa54, 0x5aaa54)
NFS4_AT(DAT_005aaa5c, 0x5aaa5c)
NFS4_AT(DAT_005aaa64, 0x5aaa64)
NFS4_AT(DAT_005aaa7c, 0x5aaa7c)
NFS4_AT(DAT_005aaa9c, 0x5aaa9c)
NFS4_AT(DAT_005aab20, 0x5aab20)
NFS4_AT(g_tag_ras, 0x5aabb0)
NFS4_AT(g_tag_serialbuf, 0x5aaef4)
NFS4_AT(g_float_a, 0x5ab40c)
NFS4_AT(g_double_b, 0x5ab414)
NFS4_AT(DAT_005ab41c, 0x5ab41c)
NFS4_AT(DAT_005ab424, 0x5ab424)
NFS4_AT(DAT_005ab42c, 0x5ab42c)
NFS4_AT(DAT_005ab434, 0x5ab434)
NFS4_AT(DAT_005ab43c, 0x5ab43c)
NFS4_AT(DAT_005ab444, 0x5ab444)
NFS4_AT(DAT_005ab44c, 0x5ab44c)
NFS4_AT(DAT_005ab454, 0x5ab454)
NFS4_AT(DAT_005ab45c, 0x5ab45c)
NFS4_AT(DAT_005ab464, 0x5ab464)
NFS4_AT(DAT_005ab46c, 0x5ab46c)
NFS4_AT(DAT_005ab474, 0x5ab474)
NFS4_AT(DAT_005ab53c, 0x5ab53c)
NFS4_AT(DAT_005ab544, 0x5ab544)
NFS4_AT(g_k_smooth0, 0x5ab5ec)
NFS4_AT(g_k_smooth1, 0x5ab5f4)
NFS4_AT(g_k_smooth2, 0x5ab5fc)
NFS4_AT(g_k_hdr_gain, 0x5ab604)
NFS4_AT(g_k_hdr_ratio0, 0x5ab60c)
NFS4_AT(g_k_hdr_ratio1, 0x5ab614)
NFS4_AT(g_k_coef_step, 0x5ab61c)
NFS4_AT(g_k_pitch_gain, 0x5ab624)
NFS4_AT(g_k_smooth_gain, 0x5ab62c)
NFS4_AT(g_loc_file1, 0x5abbf0)
NFS4_AT(g_loc_func1, 0x5abbf4)
NFS4_AT(g_loc_line1, 0x5abbf8)
NFS4_AT(g_loc_file2, 0x5abbfc)
NFS4_AT(g_loc_func2, 0x5abc00)
NFS4_AT(g_loc_line2, 0x5abc04)
NFS4_AT(g_fatal_busy, 0x5abc08)
NFS4_AT(g_impact_sounds, 0x5abc0c)
NFS4_AT(DAT_005abc2c, 0x5abc2c)
NFS4_AT(DAT_005abc30, 0x5abc30)
NFS4_AT(DAT_005abc34, 0x5abc34)
NFS4_AT(g_ai_assets_a, 0x5abc40)
NFS4_AT(g_ai_assets_b, 0x5abc60)
NFS4_AT(g_ai_profiles, 0x5abc80)
NFS4_AT(DAT_005abc8c, 0x5abc8c)
NFS4_AT(DAT_005abc90, 0x5abc90)
NFS4_AT(DAT_005ac580, 0x5ac580)
NFS4_AT(DAT_005ac5f0, 0x5ac5f0)
NFS4_AT(DAT_005ac940, 0x5ac940)
NFS4_AT(g_ar_voices_alt, 0x5acdc0)
NFS4_AT(g_ar_voices_0, 0x5acde0)
NFS4_AT(g_ar_voices_1, 0x5ace00)
NFS4_AT(DAT_005ace20, 0x5ace20)
NFS4_AT(DAT_005ace24, 0x5ace24)
NFS4_AT(g_ar_colors, 0x5ace28)
NFS4_AT(g_ar_lang_a, 0x5ace58)
NFS4_AT(g_ar_lang_b, 0x5ace74)
NFS4_AT(g_jitter_tbl, 0x5ace90)
NFS4_AT(DAT_005acea0, 0x5acea0)
NFS4_AT(g_aicar_track_dir_sign, 0x5aceb0)
NFS4_AT(g_aicar_track_flag, 0x5aceb4)
NFS4_AT(DAT_005aceb8, 0x5aceb8)
NFS4_AT(DAT_005acf88, 0x5acf88)
NFS4_AT(DAT_005ad058, 0x5ad058)
NFS4_AT(DAT_005ad108, 0x5ad108)
NFS4_AT(DAT_005ad188, 0x5ad188)
NFS4_AT(DAT_005ad228, 0x5ad228)
NFS4_AT(DAT_005ad2c8, 0x5ad2c8)
NFS4_AT(DAT_005ad378, 0x5ad378)
NFS4_AT(DAT_005ad428, 0x5ad428)
NFS4_AT(DAT_005ad4e8, 0x5ad4e8)
NFS4_AT(DAT_005ad648, 0x5ad648)
NFS4_AT(DAT_005ad778, 0x5ad778)
NFS4_AT(DAT_005ad868, 0x5ad868)
NFS4_AT(DAT_005ad988, 0x5ad988)
NFS4_AT(DAT_005ada78, 0x5ada78)
NFS4_AT(DAT_005adb38, 0x5adb38)
NFS4_AT(DAT_005adcd8, 0x5adcd8)
NFS4_AT(DAT_005adce0, 0x5adce0)
NFS4_AT(g_audio_cur_state, 0x5adce8)
NFS4_AT(g_audio_cd_last_track, 0x5adcec)
NFS4_AT(g_audio_cd_cur_track, 0x5adcf0)
NFS4_AT(g_racesnd_ambient_track_table, 0x5adcf4)
NFS4_AT(zone_tables, 0x5ae580)
NFS4_AT(DAT_005ae5cc, 0x5ae5cc)
NFS4_AT(DAT_005ae5d0, 0x5ae5d0)
NFS4_AT(DAT_005ae5d4, 0x5ae5d4)
NFS4_AT(DAT_005ae5d8, 0x5ae5d8)
NFS4_AT(DAT_005ae5e0, 0x5ae5e0)
NFS4_AT(DAT_005ae910, 0x5ae910)
NFS4_AT(tbl_5ae92e, 0x5ae92e)
NFS4_AT(DAT_005ae970, 0x5ae970)
NFS4_AT(pc_layer_fade, 0x5ae974)
NFS4_AT(rs_ambient_tbl, 0x5ae978)
NFS4_AT(rs_engine_tbl_a, 0x5ae9c4)
NFS4_AT(rs_engine_tbl_b, 0x5aea8c)
NFS4_AT(DAT_005aeb54, 0x5aeb54)
NFS4_AT(g_glow_mode, 0x5aebf0)
NFS4_AT(g_alt_flag_f1, 0x5aebf1)
NFS4_AT(g_alt_flag_f2, 0x5aebf2)
NFS4_AT(ae_enabled, 0x5aebf4)
NFS4_AT(g_audio_ok_b, 0x5aebf8)
NFS4_AT(g_alt_vol_d00, 0x5aebfc)
NFS4_AT(g_alt_vol_d04, 0x5aec00)
NFS4_AT(g_audio_flag_c04, 0x5aec04)
NFS4_AT(pc_layer_tables, 0x5aecb8)
NFS4_AT(rs_cop_table, 0x5aed08)
NFS4_AT(rs_tram_table, 0x5aed20)
NFS4_AT(rs_lang_names, 0x5aed34)
NFS4_AT(g_dur_a, 0x5aed50)
NFS4_AT(g_dur_b, 0x5aed68)
NFS4_AT(ae_gain_tbl, 0x5aed80)
NFS4_AT(DAT_005aee04, 0x5aee04)
NFS4_AT(DAT_005aee94, 0x5aee94)
NFS4_AT(DAT_005aef24, 0x5aef24)
NFS4_AT(g_depth_near, 0x5aef30)
NFS4_AT(g_depth_far, 0x5aef34)
NFS4_AT(g_depth_min, 0x5aef38)
NFS4_AT(g_depth_recip, 0x5aef3c)
NFS4_AT(g_depth_sign, 0x5aef40)
NFS4_AT(g_snd_phase, 0x5aef44)
NFS4_AT(g_detail_slots, 0x5aef48)
NFS4_AT(DAT_005af96c, 0x5af96c)
NFS4_AT(g_uv_table, 0x5b036c)
NFS4_AT(DAT_005b0370, 0x5b0370)
NFS4_AT(g_detail_tab_b, 0x5b0394)
NFS4_AT(g_detail_tab_a, 0x5b03a0)
NFS4_AT(DAT_005b03ac, 0x5b03ac)
NFS4_AT(g_mode_after_finish, 0x5b03b4)
NFS4_AT(DAT_005b0434, 0x5b0434)
NFS4_AT(DAT_005b0454, 0x5b0454)
NFS4_AT(DAT_005b0460, 0x5b0460)
NFS4_AT(DAT_005b0480, 0x5b0480)
NFS4_AT(DAT_005b04a0, 0x5b04a0)
NFS4_AT(DAT_005b04c0, 0x5b04c0)
NFS4_AT(g_flag_5b04e0, 0x5b04e0)
NFS4_AT(DAT_005b04e4, 0x5b04e4)
NFS4_AT(DAT_005b04f0, 0x5b04f0)
NFS4_AT(DAT_005b04f8, 0x5b04f8)
NFS4_AT(g_col_table, 0x5b0500)
NFS4_AT(g_blend_tbl_a, 0x5b0508)
NFS4_AT(g_blend_tbl_b, 0x5b0518)
NFS4_AT(DAT_005b0528, 0x5b0528)
NFS4_AT(DAT_005b0538, 0x5b0538)
NFS4_AT(DAT_005b0590, 0x5b0590)
NFS4_AT(DAT_005b05a0, 0x5b05a0)
NFS4_AT(DAT_005b05a4, 0x5b05a4)
NFS4_AT(DAT_005b0634, 0x5b0634)
NFS4_AT(DAT_005b0654, 0x5b0654)
NFS4_AT(DAT_005b0674, 0x5b0674)
NFS4_AT(DAT_005b0690, 0x5b0690)
NFS4_AT(DAT_005b069c, 0x5b069c)
NFS4_AT(g_last_tier, 0x5b06b0)
NFS4_AT(g_cdb_ext_cdb, 0x5b06b4)
NFS4_AT(g_cdb_ext_dam, 0x5b06b8)
NFS4_AT(g_cdb_table_keycount, 0x5b0718)
NFS4_AT(g_cdb_table_recsize, 0x5b0734)
NFS4_AT(g_cdb_table_magic, 0x5b0750)
NFS4_AT(g_cdb_table_file_ptrs, 0x5b076c)
NFS4_AT(DAT_005b0788, 0x5b0788)
NFS4_AT(DAT_005b0798, 0x5b0798)
NFS4_AT(g_cdb_table_buf_ptrs, 0x5b07a0)
NFS4_AT(g_cdb_table_names, 0x5b07bc)
NFS4_AT(DAT_005b07d8, 0x5b07d8)
NFS4_AT(DAT_005b07e0, 0x5b07e0)
NFS4_AT(g_fan_tab, 0x5b080c)
NFS4_AT(g_poly_tab, 0x5b0818)
NFS4_AT(g_chk_tab, 0x5b0824)
NFS4_AT(g_k_depth_scale, 0x5b0830)
NFS4_AT(g_k_depth_bias, 0x5b0834)
NFS4_AT(DAT_005b0838, 0x5b0838)
NFS4_AT(g_lens_x, 0x5b0950)
NFS4_AT(g_lens_y, 0x5b0954)
NFS4_AT(g_lens_scale_x, 0x5b0958)
NFS4_AT(g_lens_scale_y, 0x5b095c)
NFS4_AT(DAT_005b0974, 0x5b0974)
NFS4_AT(C_5b0978, 0x5b0978)
NFS4_AT(C_5b097c, 0x5b097c)
NFS4_AT(C_5b0980, 0x5b0980)
NFS4_AT(C_5b0984, 0x5b0984)
NFS4_AT(C_5b0988, 0x5b0988)
NFS4_AT(DAT_005b098c, 0x5b098c)
NFS4_AT(g_nearpt, 0x5b099c)
NFS4_AT(DAT_005b214c, 0x5b214c)
NFS4_AT(DAT_005b2150, 0x5b2150)
NFS4_AT(DAT_005b2154, 0x5b2154)
NFS4_AT(DAT_005b2158, 0x5b2158)
NFS4_AT(DAT_005b215c, 0x5b215c)
NFS4_AT(DAT_005b2160, 0x5b2160)
NFS4_AT(DAT_005b2164, 0x5b2164)
NFS4_AT(DAT_005b216c, 0x5b216c)
NFS4_AT(DAT_005b2170, 0x5b2170)
NFS4_AT(DAT_005b2174, 0x5b2174)
NFS4_AT(DAT_005b2178, 0x5b2178)
NFS4_AT(DAT_005b217c, 0x5b217c)
NFS4_AT(DAT_005b2180, 0x5b2180)
NFS4_AT(DAT_005b2184, 0x5b2184)
NFS4_AT(DAT_005b2188, 0x5b2188)
NFS4_AT(DAT_005b218c, 0x5b218c)
NFS4_AT(DAT_005b2190, 0x5b2190)
NFS4_AT(DAT_005b21ac, 0x5b21ac)
NFS4_AT(g_tier_screen, 0x5b21e4)
NFS4_AT(DAT_005b221c, 0x5b221c)
NFS4_AT(DAT_005b2238, 0x5b2238)
NFS4_AT(DAT_005b2254, 0x5b2254)
NFS4_AT(DAT_005b2270, 0x5b2270)
NFS4_AT(DAT_005b228c, 0x5b228c)
NFS4_AT(DAT_005b22a8, 0x5b22a8)
NFS4_AT(DAT_005b22c4, 0x5b22c4)
NFS4_AT(DAT_005b22e0, 0x5b22e0)
NFS4_AT(DAT_005b22fc, 0x5b22fc)
NFS4_AT(DAT_005b236c, 0x5b236c)
NFS4_AT(DAT_005b2414, 0x5b2414)
NFS4_AT(DAT_005b2430, 0x5b2430)
NFS4_AT(DAT_005b244c, 0x5b244c)
NFS4_AT(DAT_005b2484, 0x5b2484)
NFS4_AT(DAT_005b2490, 0x5b2490)
NFS4_AT(DAT_005b24c8, 0x5b24c8)
NFS4_AT(DAT_005b24e4, 0x5b24e4)
NFS4_AT(DAT_005b251c, 0x5b251c)
NFS4_AT(DAT_005b25a8, 0x5b25a8)
NFS4_AT(DAT_005b25e0, 0x5b25e0)
NFS4_AT(DAT_005b25fc, 0x5b25fc)
NFS4_AT(DAT_005b2650, 0x5b2650)
NFS4_AT(DAT_005b266c, 0x5b266c)
NFS4_AT(DAT_005b26b4, 0x5b26b4)
NFS4_AT(DAT_005b26c4, 0x5b26c4)
NFS4_AT(g_round_ids, 0x5b26dc)
NFS4_AT(g_round_enabled, 0x5b26f2)
NFS4_AT(DAT_005b2708, 0x5b2708)
NFS4_AT(DAT_005b2740, 0x5b2740)
NFS4_AT(DAT_005b275c, 0x5b275c)
NFS4_AT(DAT_005b2778, 0x5b2778)
NFS4_AT(DAT_005b27b0, 0x5b27b0)
NFS4_AT(DAT_005b27cc, 0x5b27cc)
NFS4_AT(DAT_005b2938, 0x5b2938)
NFS4_AT(DAT_005b2948, 0x5b2948)
NFS4_AT(DAT_005b294c, 0x5b294c)
NFS4_AT(DAT_005b2950, 0x5b2950)
NFS4_AT(DAT_005b2958, 0x5b2958)
NFS4_AT(g_level_text, 0x5b2964)
NFS4_AT(g_level_flags, 0x5b296c)
NFS4_AT(DAT_005b2974, 0x5b2974)
NFS4_AT(DAT_005b29ac, 0x5b29ac)
NFS4_AT(DAT_005b29c8, 0x5b29c8)
NFS4_AT(DAT_005b29e4, 0x5b29e4)
NFS4_AT(DAT_005b2a00, 0x5b2a00)
NFS4_AT(DAT_005b2a1c, 0x5b2a1c)
NFS4_AT(DAT_005b2a38, 0x5b2a38)
NFS4_AT(DAT_005b2a54, 0x5b2a54)
NFS4_AT(DAT_005b2a70, 0x5b2a70)
NFS4_AT(DAT_005b2a8c, 0x5b2a8c)
NFS4_AT(DAT_005b2aa8, 0x5b2aa8)
NFS4_AT(DAT_005b2ac4, 0x5b2ac4)
NFS4_AT(DAT_005b2ae0, 0x5b2ae0)
NFS4_AT(DAT_005b2afc, 0x5b2afc)
NFS4_AT(DAT_005b2b18, 0x5b2b18)
NFS4_AT(DAT_005b2b34, 0x5b2b34)
NFS4_AT(g_level_prices, 0x5b2b6c)
NFS4_AT(g_bind_fns, 0x5b2b78)
NFS4_AT(g_render_cache_texture, 0x5b2b90)
NFS4_AT(g_render_cache_state_68, 0x5b2b94)
NFS4_AT(g_render_cache_state_15, 0x5b2b98)
NFS4_AT(g_render_cache_state_0d, 0x5b2b9c)
NFS4_AT(g_render_cache_state_04, 0x5b2ba0)
NFS4_AT(g_cache_0e, 0x5b2ba4)
NFS4_AT(g_cache_0f, 0x5b2ba8)
NFS4_AT(g_cache_6a, 0x5b2bac)
NFS4_AT(DAT_005b2bb0, 0x5b2bb0)
NFS4_AT(g_mask_b, 0x5b2bb4)
NFS4_AT(g_mask_g, 0x5b2bb8)
NFS4_AT(g_mask_r, 0x5b2bbc)
NFS4_AT(g_shift_g, 0x5b2bc0)
NFS4_AT(DAT_005b2bc4, 0x5b2bc4)
NFS4_AT(g_effect_guids, 0x5b2bd0)
NFS4_AT(g_axis_obj_ofs, 0x5b2c04)
NFS4_AT(g_axis_obj_ofs2, 0x5b2c24)
NFS4_AT(g_lcg_state, 0x5b2c44)
NFS4_AT(g_rand_mult, 0x5b2c48)
NFS4_AT(g_item_table_a, 0x5b2c4c)
NFS4_AT(g_item_table_b, 0x5b2c84)
NFS4_AT(g_item_table_c, 0x5b2cbc)
NFS4_AT(DAT_005b2d2c, 0x5b2d2c)
NFS4_AT(DAT_005b2d80, 0x5b2d80)
NFS4_AT(DAT_005b2df0, 0x5b2df0)
NFS4_AT(DAT_005b2e00, 0x5b2e00)
NFS4_AT(DAT_005b2e14, 0x5b2e14)
NFS4_AT(DAT_005b2e28, 0x5b2e28)
NFS4_AT(DAT_005b2e2c, 0x5b2e2c)
NFS4_AT(g_cardb_enable_list2, 0x5b2ea4)
NFS4_AT(DAT_005b2ea8, 0x5b2ea8)
NFS4_AT(DAT_005b2f08, 0x5b2f08)
NFS4_AT(g_row_color, 0x5b2fcc)
NFS4_AT(g_enable_list0, 0x5b3090)
NFS4_AT(DAT_005b3092, 0x5b3092)
NFS4_AT(DAT_005b3094, 0x5b3094)
NFS4_AT(DAT_005b3096, 0x5b3096)
NFS4_AT(DAT_005b3098, 0x5b3098)
NFS4_AT(g_cardb_enable_list1, 0x5b309a)
NFS4_AT(DAT_005b30fc, 0x5b30fc)
NFS4_AT(DAT_005b3100, 0x5b3100)
NFS4_AT(DAT_005b3104, 0x5b3104)
NFS4_AT(DAT_005b3108, 0x5b3108)
NFS4_AT(DAT_005b310c, 0x5b310c)
NFS4_AT(DAT_005b3110, 0x5b3110)
NFS4_AT(DAT_005b31d4, 0x5b31d4)
NFS4_AT(g_career_title, 0x5b3200)
NFS4_AT(g_entry_text, 0x5b3240)
NFS4_AT(DAT_005b3640, 0x5b3640)
NFS4_AT(DAT_005b373c, 0x5b373c)
NFS4_AT(DAT_005b3758, 0x5b3758)
NFS4_AT(DAT_005b3774, 0x5b3774)
NFS4_AT(DAT_005b3790, 0x5b3790)
NFS4_AT(DAT_005b37c8, 0x5b37c8)
NFS4_AT(g_row_h, 0x5b37e8)
NFS4_AT(DAT_005b37ec, 0x5b37ec)
NFS4_AT(DAT_005b380c, 0x5b380c)
NFS4_AT(DAT_005b384c, 0x5b384c)
NFS4_AT(g_flagptr, 0x5b3850)
NFS4_AT(g_namebtns, 0x5b3860)
NFS4_AT(g_w3862, 0x5b3862)
NFS4_AT(g_tracktbl, 0x5b3884)
NFS4_AT(g_modetbl, 0x5b3898)
NFS4_AT(g_valtbl, 0x5b38b8)
NFS4_AT(g_cr_scroll0, 0x5b38d8)
NFS4_AT(g_cred, 0x5b38dc)
NFS4_AT(DAT_005b3bd0, 0x5b3bd0)
NFS4_AT(DAT_005b3c00, 0x5b3c00)
NFS4_AT(DAT_005b3c5c, 0x5b3c5c)
NFS4_AT(DAT_005b3c78, 0x5b3c78)
NFS4_AT(DAT_005b3ca4, 0x5b3ca4)
NFS4_AT(g_mgl, 0x5b3cb8)
NFS4_AT(g_presets, 0x5b3d44)
NFS4_AT(DAT_005b44e4, 0x5b44e4)
NFS4_AT(DAT_005b44e6, 0x5b44e6)
NFS4_AT(DAT_005b44fe, 0x5b44fe)
NFS4_AT(DAT_005b4500, 0x5b4500)
NFS4_AT(DAT_005b4502, 0x5b4502)
NFS4_AT(DAT_005b4504, 0x5b4504)
NFS4_AT(DAT_005b4544, 0x5b4544)
NFS4_AT(DAT_005b4546, 0x5b4546)
NFS4_AT(DAT_005b4568, 0x5b4568)
NFS4_AT(DAT_005b456a, 0x5b456a)
NFS4_AT(DAT_005b456c, 0x5b456c)
NFS4_AT(DAT_005b4580, 0x5b4580)
NFS4_AT(g_s_slot_tbl, 0x5b45a0)
NFS4_AT(DAT_005b45a2, 0x5b45a2)
NFS4_AT(DAT_005b45a4, 0x5b45a4)
NFS4_AT(DAT_005b462e, 0x5b462e)
NFS4_AT(DAT_005b4632, 0x5b4632)
NFS4_AT(DAT_005b4638, 0x5b4638)
NFS4_AT(DAT_005b463c, 0x5b463c)
NFS4_AT(DAT_005b4652, 0x5b4652)
NFS4_AT(DAT_005b465a, 0x5b465a)
NFS4_AT(DAT_005b46ae, 0x5b46ae)
NFS4_AT(g_entry_enabled, 0x5b46be)
NFS4_AT(g_car_class_text_ids, 0x5b46ca)
NFS4_AT(DAT_005b471a, 0x5b471a)
NFS4_AT(DAT_005b4728, 0x5b4728)
NFS4_AT(DAT_005b4742, 0x5b4742)
NFS4_AT(DAT_005b4748, 0x5b4748)
NFS4_AT(DAT_005b476a, 0x5b476a)
NFS4_AT(DAT_005b4792, 0x5b4792)
NFS4_AT(DAT_005b47c2, 0x5b47c2)
NFS4_AT(DAT_005b4810, 0x5b4810)
NFS4_AT(g_multgrid, 0x5b482c)
NFS4_AT(g_ptr_table, 0x5b6050)
NFS4_AT(g_type_table, 0x5b64b4)
NFS4_AT(DAT_005b64b8, 0x5b64b8)
NFS4_AT(DAT_005b64bc, 0x5b64bc)
NFS4_AT(DAT_005b6694, 0x5b6694)
NFS4_AT(DAT_005b6698, 0x5b6698)
NFS4_AT(DAT_005b669c, 0x5b669c)
NFS4_AT(DAT_005b66a0, 0x5b66a0)
NFS4_AT(g_tip_hover, 0x5b7604)
NFS4_AT(DAT_005b7608, 0x5b7608)
NFS4_AT(DAT_005b760c, 0x5b760c)
NFS4_AT(g_ui_hover_row, 0x5b7610)
NFS4_AT(g_ui_selected_button, 0x5b7614)
NFS4_AT(g_ui_input_filter, 0x5b7618)
NFS4_AT(g_ui_sel_extra, 0x5b761c)
NFS4_AT(DAT_005b7620, 0x5b7620)
NFS4_AT(DAT_005b7630, 0x5b7630)
NFS4_AT(g_save_name, 0x5b7640)
NFS4_AT(g_slider_master, 0x5b7654)
NFS4_AT(g_slider_v0, 0x5b7670)
NFS4_AT(g_slider_v1, 0x5b768c)
NFS4_AT(g_slider_v2, 0x5b76a8)
NFS4_AT(g_slider_v3, 0x5b76c4)
NFS4_AT(g_slider_v4, 0x5b76e0)
NFS4_AT(DAT_005b7734, 0x5b7734)
NFS4_AT(tile_x, 0x5b7738)
NFS4_AT(tile_y, 0x5b7770)
NFS4_AT(sprite_x, 0x5b77a8)
NFS4_AT(sprite_y, 0x5b77e0)
NFS4_AT(DAT_005b781c, 0x5b781c)
NFS4_AT(DAT_005b788c, 0x5b788c)
NFS4_AT(DAT_005b79c0, 0x5b79c0)
NFS4_AT(DAT_005b79dc, 0x5b79dc)
NFS4_AT(g_test_scrollbar, 0x5b7a14)
NFS4_AT(DAT_005b7a18, 0x5b7a18)
NFS4_AT(g_test_grid, 0x5b7b2c)
NFS4_AT(g_test_entry_b, 0x5b7b80)
NFS4_AT(g_test_entry_a, 0x5b7b9c)
NFS4_AT(g_test_header, 0x5b7c60)
NFS4_AT(DAT_005b7c64, 0x5b7c64)
NFS4_AT(DAT_005b7c72, 0x5b7c72)
NFS4_AT(DAT_005b7c7c, 0x5b7c7c)
NFS4_AT(DAT_005b7c8a, 0x5b7c8a)
NFS4_AT(DAT_005b7c94, 0x5b7c94)
NFS4_AT(DAT_005b7e74, 0x5b7e74)
NFS4_AT(g_entry_a, 0x5b7e90)
NFS4_AT(g_entry_b, 0x5b7eac)
NFS4_AT(g_flags_path, 0x5b7ffc)
NFS4_AT(DAT_005b8000, 0x5b8000)
NFS4_AT(DAT_005b8008, 0x5b8008)
NFS4_AT(g_ent_a, 0x5b8078)
NFS4_AT(DAT_005b80b0, 0x5b80b0)
NFS4_AT(g_ent_b, 0x5b8120)
NFS4_AT(DAT_005b8190, 0x5b8190)
NFS4_AT(g_s_prev_d00, 0x5b8194)
NFS4_AT(g_s_prev_d04, 0x5b8198)
NFS4_AT(g_s_prev_bf4, 0x5b819c)
NFS4_AT(g_s_prev_b40, 0x5b81a0)
NFS4_AT(g_s_prev_b94, 0x5b81a4)
NFS4_AT(g_s_prev_b4c, 0x5b81a8)
NFS4_AT(g_s_prev_ba0, 0x5b81ac)
NFS4_AT(g_s_prev_cdc, 0x5b81b0)
NFS4_AT(g_confirm_code, 0x5b81b4)
NFS4_AT(DAT_005b81c0, 0x5b81c0)
NFS4_AT(DAT_005b81c8, 0x5b81c8)
NFS4_AT(DAT_005b81d0, 0x5b81d0)
NFS4_AT(DAT_005b81d8, 0x5b81d8)
NFS4_AT(DAT_005b81e0, 0x5b81e0)
NFS4_AT(DAT_005b81e6, 0x5b81e6)
NFS4_AT(DAT_005b81e8, 0x5b81e8)
NFS4_AT(DAT_005b81fe, 0x5b81fe)
NFS4_AT(DAT_005b8200, 0x5b8200)
NFS4_AT(g_sheet_titles, 0x5b8254)
NFS4_AT(DAT_005b8274, 0x5b8274)
NFS4_AT(DAT_005b8294, 0x5b8294)
NFS4_AT(DAT_005b82b4, 0x5b82b4)
NFS4_AT(DAT_005b82d4, 0x5b82d4)
NFS4_AT(g_pending_tier_a, 0x5b82f4)
NFS4_AT(g_pending_tier_b, 0x5b82f8)
NFS4_AT(DAT_005b82fc, 0x5b82fc)
NFS4_AT(DAT_005b8308, 0x5b8308)
NFS4_AT(DAT_005b8314, 0x5b8314)
NFS4_AT(DAT_005b831c, 0x5b831c)
NFS4_AT(DAT_005b8328, 0x5b8328)
NFS4_AT(DAT_005b8360, 0x5b8360)
NFS4_AT(DAT_005b837c, 0x5b837c)
NFS4_AT(DAT_005b83b4, 0x5b83b4)
NFS4_AT(DAT_005b83d0, 0x5b83d0)
NFS4_AT(DAT_005b83ec, 0x5b83ec)
NFS4_AT(DAT_005b8408, 0x5b8408)
NFS4_AT(DAT_005b8424, 0x5b8424)
NFS4_AT(DAT_005b8460, 0x5b8460)
NFS4_AT(g_text_alpha, 0x5b8468)
NFS4_AT(DAT_005b846c, 0x5b846c)
NFS4_AT(DAT_005b8470, 0x5b8470)
NFS4_AT(DAT_005b8474, 0x5b8474)
NFS4_AT(DAT_005b8478, 0x5b8478)
NFS4_AT(DAT_005b847c, 0x5b847c)
NFS4_AT(DAT_005b8480, 0x5b8480)
NFS4_AT(DAT_005b8484, 0x5b8484)
NFS4_AT(DAT_005b8560, 0x5b8560)
NFS4_AT(DAT_005b856c, 0x5b856c)
NFS4_AT(DAT_005b85c4, 0x5b85c4)
NFS4_AT(DAT_005b861c, 0x5b861c)
NFS4_AT(DAT_005b8620, 0x5b8620)
NFS4_AT(DAT_005b8624, 0x5b8624)
NFS4_AT(DAT_005b8628, 0x5b8628)
NFS4_AT(DAT_005b866c, 0x5b866c)
NFS4_AT(DAT_005b86a4, 0x5b86a4)
NFS4_AT(DAT_005b874c, 0x5b874c)
NFS4_AT(DAT_005b8754, 0x5b8754)
NFS4_AT(g_statidx, 0x5b8758)
NFS4_AT(DAT_005b876c, 0x5b876c)
NFS4_AT(DAT_005b87a4, 0x5b87a4)
NFS4_AT(g_fe_racer_order, 0x5b87b8)
NFS4_AT(DAT_005b87f8, 0x5b87f8)
NFS4_AT(DAT_005b8808, 0x5b8808)
NFS4_AT(DAT_005b8868, 0x5b8868)
NFS4_AT(DAT_005b88c8, 0x5b88c8)
NFS4_AT(DAT_005b8928, 0x5b8928)
NFS4_AT(DAT_005b8988, 0x5b8988)
NFS4_AT(DAT_005b89b4, 0x5b89b4)
NFS4_AT(DAT_005b89d8, 0x5b89d8)
NFS4_AT(DAT_005b89fc, 0x5b89fc)
NFS4_AT(DAT_005b8a20, 0x5b8a20)
NFS4_AT(DAT_005b8a44, 0x5b8a44)
NFS4_AT(DAT_005b8a56, 0x5b8a56)
NFS4_AT(DAT_005b8a68, 0x5b8a68)
NFS4_AT(DAT_005b8af8, 0x5b8af8)
NFS4_AT(DAT_005b8b88, 0x5b8b88)
NFS4_AT(tbl_ax, 0x5b8bb0)
NFS4_AT(tbl_ay, 0x5b8bc2)
NFS4_AT(tbl_bx, 0x5b8bd4)
NFS4_AT(tbl_by, 0x5b8be6)
NFS4_AT(DAT_005b8bf8, 0x5b8bf8)
NFS4_AT(DAT_005b8c00, 0x5b8c00)
NFS4_AT(DAT_005b8c08, 0x5b8c08)
NFS4_AT(DAT_005b8c10, 0x5b8c10)
NFS4_AT(DAT_005b8c28, 0x5b8c28)
NFS4_AT(g_slot_x, 0x5b9256)
NFS4_AT(g_anchor_x, 0x5b9258)
NFS4_AT(g_slot_alpha_y, 0x5b926c)
NFS4_AT(g_anchor_y, 0x5b926e)
NFS4_AT(DAT_005b9276, 0x5b9276)
NFS4_AT(DAT_005b9284, 0x5b9284)
NFS4_AT(DAT_005b92a4, 0x5b92a4)
NFS4_AT(DAT_005b92c4, 0x5b92c4)
NFS4_AT(DAT_005b92e4, 0x5b92e4)
NFS4_AT(DAT_005b9304, 0x5b9304)
NFS4_AT(DAT_005b9308, 0x5b9308)
NFS4_AT(DAT_005b930c, 0x5b930c)
NFS4_AT(g_last_rand_car, 0x5b9310)
NFS4_AT(g_exh_mode_fmt, 0x5b9314)
NFS4_AT(DAT_005b9318, 0x5b9318)
NFS4_AT(DAT_005b935c, 0x5b935c)
NFS4_AT(DAT_005b93e8, 0x5b93e8)
NFS4_AT(DAT_005b93f4, 0x5b93f4)
NFS4_AT(DAT_005b9400, 0x5b9400)
NFS4_AT(DAT_005b9414, 0x5b9414)
NFS4_AT(g_part_count, 0x5b9460)
NFS4_AT(DAT_005b9680, 0x5b9680)
NFS4_AT(DAT_005b9920, 0x5b9920)
NFS4_AT(DAT_005b99c8, 0x5b99c8)
NFS4_AT(DAT_005b9a00, 0x5b9a00)
NFS4_AT(g_hdr_tbl, 0x5b9a38)
NFS4_AT(g_drv, 0x5b9a48)
NFS4_AT(g_ffb_lastgear, 0x5b9a4c)
NFS4_AT(DAT_005b9a50, 0x5b9a50)
NFS4_AT(DAT_005b9a54, 0x5b9a54)
NFS4_AT(DAT_005b9a58, 0x5b9a58)
NFS4_AT(DAT_005b9a68, 0x5b9a68)
NFS4_AT(DAT_005b9ac8, 0x5b9ac8)
NFS4_AT(DAT_005b9bc8, 0x5b9bc8)
NFS4_AT(DAT_005b9be0, 0x5b9be0)
NFS4_AT(DAT_005b9bf4, 0x5b9bf4)
NFS4_AT(DAT_005b9c14, 0x5b9c14)
NFS4_AT(DAT_005b9c28, 0x5b9c28)
NFS4_AT(DAT_005b9c3c, 0x5b9c3c)
NFS4_AT(DAT_005b9c46, 0x5b9c46)
NFS4_AT(DAT_005b9c50, 0x5b9c50)
NFS4_AT(DAT_005b9c60, 0x5b9c60)
NFS4_AT(DAT_005b9c68, 0x5b9c68)
NFS4_AT(DAT_005b9c7c, 0x5b9c7c)
NFS4_AT(DAT_005b9c90, 0x5b9c90)
NFS4_AT(DAT_005b9ca4, 0x5b9ca4)
NFS4_AT(DAT_005b9cb0, 0x5b9cb0)
NFS4_AT(DAT_005b9cbc, 0x5b9cbc)
NFS4_AT(DAT_005b9cc8, 0x5b9cc8)
NFS4_AT(DAT_005b9cd8, 0x5b9cd8)
NFS4_AT(DAT_005b9ce4, 0x5b9ce4)
NFS4_AT(DAT_005b9d00, 0x5b9d00)
NFS4_AT(DAT_005b9d10, 0x5b9d10)
NFS4_AT(DAT_005b9d18, 0x5b9d18)
NFS4_AT(DAT_005b9d20, 0x5b9d20)
NFS4_AT(DAT_005b9d28, 0x5b9d28)
NFS4_AT(DAT_005b9d30, 0x5b9d30)
NFS4_AT(DAT_005b9d38, 0x5b9d38)
NFS4_AT(DAT_005b9d40, 0x5b9d40)
NFS4_AT(DAT_005b9d48, 0x5b9d48)
NFS4_AT(DAT_005b9d50, 0x5b9d50)
NFS4_AT(DAT_005b9d58, 0x5b9d58)
NFS4_AT(DAT_005b9d60, 0x5b9d60)
NFS4_AT(DAT_005b9d68, 0x5b9d68)
NFS4_AT(DAT_005b9d70, 0x5b9d70)
NFS4_AT(DAT_005b9d78, 0x5b9d78)
NFS4_AT(DAT_005b9d80, 0x5b9d80)
NFS4_AT(g_ko_tab_a, 0x5b9d8c)
NFS4_AT(DAT_005b9d90, 0x5b9d90)
NFS4_AT(DAT_005b9d94, 0x5b9d94)
NFS4_AT(DAT_005b9d98, 0x5b9d98)
NFS4_AT(DAT_005b9d9c, 0x5b9d9c)
NFS4_AT(DAT_005b9da0, 0x5b9da0)
NFS4_AT(DAT_005b9da4, 0x5b9da4)
NFS4_AT(g_ko_tab_cmp, 0x5b9e18)
NFS4_AT(g_ko_tab_b, 0x5b9f84)
NFS4_AT(DAT_005b9f88, 0x5b9f88)
NFS4_AT(DAT_005b9f8c, 0x5b9f8c)
NFS4_AT(DAT_005b9f90, 0x5b9f90)
NFS4_AT(DAT_005b9f94, 0x5b9f94)
NFS4_AT(DAT_005b9f98, 0x5b9f98)
NFS4_AT(DAT_005b9f9c, 0x5b9f9c)
NFS4_AT(g_hp_tab_b, 0x5ba010)
NFS4_AT(g_hp_tab_a, 0x5ba02c)
NFS4_AT(g_slide_names, 0x5ba1d0)
NFS4_AT(g_track_dir_names, 0x5ba21c)
NFS4_AT(g_default_data, 0x5ba268)
NFS4_AT(DAT_005ba26c, 0x5ba26c)
NFS4_AT(DAT_005ba270, 0x5ba270)
NFS4_AT(DAT_005ba274, 0x5ba274)
NFS4_AT(DAT_005ba278, 0x5ba278)
NFS4_AT(DAT_005ba27c, 0x5ba27c)
NFS4_AT(DAT_005ba280, 0x5ba280)
NFS4_AT(DAT_005ba284, 0x5ba284)
NFS4_AT(DAT_005ba288, 0x5ba288)
NFS4_AT(DAT_005ba28c, 0x5ba28c)
NFS4_AT(DAT_005ba290, 0x5ba290)
NFS4_AT(DAT_005ba294, 0x5ba294)
NFS4_AT(DAT_005ba298, 0x5ba298)
NFS4_AT(DAT_005ba29c, 0x5ba29c)
NFS4_AT(DAT_005ba2a0, 0x5ba2a0)
NFS4_AT(DAT_005ba2a4, 0x5ba2a4)
NFS4_AT(DAT_005ba2a8, 0x5ba2a8)
NFS4_AT(DAT_005ba2ac, 0x5ba2ac)
NFS4_AT(DAT_005ba2b0, 0x5ba2b0)
NFS4_AT(DAT_005ba2b4, 0x5ba2b4)
NFS4_AT(DAT_005ba2b8, 0x5ba2b8)
NFS4_AT(g_locale_strings, 0x5ba2bc)
NFS4_AT(DAT_005ba2d8, 0x5ba2d8)
NFS4_AT(DAT_005ba2dc, 0x5ba2dc)
NFS4_AT(DAT_005ba2e0, 0x5ba2e0)
NFS4_AT(DAT_005ba2e4, 0x5ba2e4)
NFS4_AT(DAT_005ba2e8, 0x5ba2e8)
NFS4_AT(DAT_005ba2ec, 0x5ba2ec)
NFS4_AT(DAT_005ba2f0, 0x5ba2f0)
NFS4_AT(DAT_005ba2f4, 0x5ba2f4)
NFS4_AT(DAT_005ba2f8, 0x5ba2f8)
NFS4_AT(g_light_vec, 0x5ba2fc)
NFS4_AT(DAT_005ba308, 0x5ba308)
NFS4_AT(DAT_005ba30c, 0x5ba30c)
NFS4_AT(DAT_005ba334, 0x5ba334)
NFS4_AT(DAT_005ba338, 0x5ba338)
NFS4_AT(DAT_005ba354, 0x5ba354)
NFS4_AT(DAT_005ba358, 0x5ba358)
NFS4_AT(DAT_005ba374, 0x5ba374)
NFS4_AT(DAT_005ba378, 0x5ba378)
NFS4_AT(DAT_005ba394, 0x5ba394)
NFS4_AT(DAT_005ba398, 0x5ba398)
NFS4_AT(DAT_005ba3b4, 0x5ba3b4)
NFS4_AT(DAT_005ba3b8, 0x5ba3b8)
NFS4_AT(DAT_005ba3c4, 0x5ba3c4)
NFS4_AT(DAT_005ba3d4, 0x5ba3d4)
NFS4_AT(DAT_005ba3d8, 0x5ba3d8)
NFS4_AT(DAT_005ba3f4, 0x5ba3f4)
NFS4_AT(DAT_005ba3f8, 0x5ba3f8)
NFS4_AT(DAT_005ba414, 0x5ba414)
NFS4_AT(DAT_005ba418, 0x5ba418)
NFS4_AT(DAT_005ba434, 0x5ba434)
NFS4_AT(DAT_005ba438, 0x5ba438)
NFS4_AT(DAT_005ba454, 0x5ba454)
NFS4_AT(DAT_005ba458, 0x5ba458)
NFS4_AT(DAT_005ba474, 0x5ba474)
NFS4_AT(DAT_005ba478, 0x5ba478)
NFS4_AT(DAT_005ba494, 0x5ba494)
NFS4_AT(DAT_005ba498, 0x5ba498)
NFS4_AT(DAT_005ba4b4, 0x5ba4b4)
NFS4_AT(DAT_005ba4b8, 0x5ba4b8)
NFS4_AT(DAT_005ba4d4, 0x5ba4d4)
NFS4_AT(DAT_005ba4d8, 0x5ba4d8)
NFS4_AT(DAT_005ba4f4, 0x5ba4f4)
NFS4_AT(DAT_005ba4f8, 0x5ba4f8)
NFS4_AT(DAT_005ba504, 0x5ba504)
NFS4_AT(DAT_005ba514, 0x5ba514)
NFS4_AT(DAT_005ba518, 0x5ba518)
NFS4_AT(DAT_005ba534, 0x5ba534)
NFS4_AT(DAT_005ba538, 0x5ba538)
NFS4_AT(DAT_005ba554, 0x5ba554)
NFS4_AT(DAT_005ba558, 0x5ba558)
NFS4_AT(DAT_005ba574, 0x5ba574)
NFS4_AT(DAT_005ba578, 0x5ba578)
NFS4_AT(DAT_005ba594, 0x5ba594)
NFS4_AT(DAT_005ba598, 0x5ba598)
NFS4_AT(DAT_005ba5b4, 0x5ba5b4)
NFS4_AT(DAT_005ba5d4, 0x5ba5d4)
NFS4_AT(DAT_005ba654, 0x5ba654)
NFS4_AT(DAT_005ba658, 0x5ba658)
NFS4_AT(DAT_005ba664, 0x5ba664)
NFS4_AT(DAT_005ba674, 0x5ba674)
NFS4_AT(DAT_005ba678, 0x5ba678)
NFS4_AT(DAT_005ba684, 0x5ba684)
NFS4_AT(DAT_005ba694, 0x5ba694)
NFS4_AT(DAT_005ba698, 0x5ba698)
NFS4_AT(DAT_005ba6a4, 0x5ba6a4)
NFS4_AT(DAT_005ba6b4, 0x5ba6b4)
NFS4_AT(DAT_005ba6b8, 0x5ba6b8)
NFS4_AT(DAT_005ba6c4, 0x5ba6c4)
NFS4_AT(DAT_005ba6d4, 0x5ba6d4)
NFS4_AT(DAT_005ba6d8, 0x5ba6d8)
NFS4_AT(DAT_005ba6f4, 0x5ba6f4)
NFS4_AT(DAT_005ba6f8, 0x5ba6f8)
NFS4_AT(DAT_005ba714, 0x5ba714)
NFS4_AT(DAT_005ba718, 0x5ba718)
NFS4_AT(DAT_005ba734, 0x5ba734)
NFS4_AT(DAT_005ba738, 0x5ba738)
NFS4_AT(DAT_005ba754, 0x5ba754)
NFS4_AT(DAT_005ba758, 0x5ba758)
NFS4_AT(DAT_005ba774, 0x5ba774)
NFS4_AT(DAT_005ba778, 0x5ba778)
NFS4_AT(DAT_005ba794, 0x5ba794)
NFS4_AT(DAT_005ba798, 0x5ba798)
NFS4_AT(DAT_005ba7b4, 0x5ba7b4)
NFS4_AT(DAT_005ba7b8, 0x5ba7b8)
NFS4_AT(DAT_005ba7d4, 0x5ba7d4)
NFS4_AT(DAT_005ba7d8, 0x5ba7d8)
NFS4_AT(DAT_005ba7f4, 0x5ba7f4)
NFS4_AT(DAT_005ba7f8, 0x5ba7f8)
NFS4_AT(DAT_005ba814, 0x5ba814)
NFS4_AT(DAT_005ba818, 0x5ba818)
NFS4_AT(DAT_005ba834, 0x5ba834)
NFS4_AT(DAT_005ba838, 0x5ba838)
NFS4_AT(DAT_005ba854, 0x5ba854)
NFS4_AT(DAT_005ba858, 0x5ba858)
NFS4_AT(DAT_005ba874, 0x5ba874)
NFS4_AT(DAT_005ba878, 0x5ba878)
NFS4_AT(DAT_005ba894, 0x5ba894)
NFS4_AT(DAT_005ba898, 0x5ba898)
NFS4_AT(DAT_005ba8b4, 0x5ba8b4)
NFS4_AT(DAT_005ba8b8, 0x5ba8b8)
NFS4_AT(DAT_005ba8d4, 0x5ba8d4)
NFS4_AT(DAT_005ba8d8, 0x5ba8d8)
NFS4_AT(DAT_005ba8f4, 0x5ba8f4)
NFS4_AT(DAT_005ba8f8, 0x5ba8f8)
NFS4_AT(DAT_005ba914, 0x5ba914)
NFS4_AT(DAT_005ba918, 0x5ba918)
NFS4_AT(DAT_005ba934, 0x5ba934)
NFS4_AT(DAT_005ba938, 0x5ba938)
NFS4_AT(DAT_005ba954, 0x5ba954)
NFS4_AT(DAT_005ba958, 0x5ba958)
NFS4_AT(DAT_005ba974, 0x5ba974)
NFS4_AT(DAT_005ba978, 0x5ba978)
NFS4_AT(DAT_005ba994, 0x5ba994)
NFS4_AT(DAT_005ba998, 0x5ba998)
NFS4_AT(DAT_005ba9b4, 0x5ba9b4)
NFS4_AT(DAT_005ba9b8, 0x5ba9b8)
NFS4_AT(DAT_005ba9d4, 0x5ba9d4)
NFS4_AT(DAT_005ba9d8, 0x5ba9d8)
NFS4_AT(DAT_005ba9f4, 0x5ba9f4)
NFS4_AT(DAT_005ba9f8, 0x5ba9f8)
NFS4_AT(DAT_005baa14, 0x5baa14)
NFS4_AT(DAT_005baa18, 0x5baa18)
NFS4_AT(DAT_005baa34, 0x5baa34)
NFS4_AT(DAT_005baa38, 0x5baa38)
NFS4_AT(DAT_005baa54, 0x5baa54)
NFS4_AT(DAT_005baa58, 0x5baa58)
NFS4_AT(DAT_005baa74, 0x5baa74)
NFS4_AT(DAT_005baa78, 0x5baa78)
NFS4_AT(DAT_005baa94, 0x5baa94)
NFS4_AT(DAT_005baa98, 0x5baa98)
NFS4_AT(DAT_005baab4, 0x5baab4)
NFS4_AT(DAT_005baab8, 0x5baab8)
NFS4_AT(DAT_005baad4, 0x5baad4)
NFS4_AT(DAT_005baad8, 0x5baad8)
NFS4_AT(DAT_005baaf4, 0x5baaf4)
NFS4_AT(DAT_005baaf8, 0x5baaf8)
NFS4_AT(DAT_005bab14, 0x5bab14)
NFS4_AT(DAT_005bab18, 0x5bab18)
NFS4_AT(DAT_005bab34, 0x5bab34)
NFS4_AT(DAT_005bab38, 0x5bab38)
NFS4_AT(DAT_005bab54, 0x5bab54)
NFS4_AT(DAT_005bab58, 0x5bab58)
NFS4_AT(DAT_005bab74, 0x5bab74)
NFS4_AT(DAT_005bab78, 0x5bab78)
NFS4_AT(DAT_005bab94, 0x5bab94)
NFS4_AT(DAT_005bab98, 0x5bab98)
NFS4_AT(DAT_005babb4, 0x5babb4)
NFS4_AT(DAT_005babb8, 0x5babb8)
NFS4_AT(DAT_005babd4, 0x5babd4)
NFS4_AT(DAT_005babd8, 0x5babd8)
NFS4_AT(DAT_005babf4, 0x5babf4)
NFS4_AT(DAT_005babf8, 0x5babf8)
NFS4_AT(DAT_005bac14, 0x5bac14)
NFS4_AT(DAT_005bac18, 0x5bac18)
NFS4_AT(DAT_005bac34, 0x5bac34)
NFS4_AT(DAT_005bac38, 0x5bac38)
NFS4_AT(DAT_005bac54, 0x5bac54)
NFS4_AT(DAT_005bac94, 0x5bac94)
NFS4_AT(DAT_005bac98, 0x5bac98)
NFS4_AT(DAT_005baca4, 0x5baca4)
NFS4_AT(DAT_005bacb4, 0x5bacb4)
NFS4_AT(DAT_005bacb8, 0x5bacb8)
NFS4_AT(DAT_005bacc4, 0x5bacc4)
NFS4_AT(DAT_005bacd4, 0x5bacd4)
NFS4_AT(DAT_005bacd8, 0x5bacd8)
NFS4_AT(DAT_005bace4, 0x5bace4)
NFS4_AT(DAT_005bacf4, 0x5bacf4)
NFS4_AT(DAT_005bacf8, 0x5bacf8)
NFS4_AT(DAT_005bad04, 0x5bad04)
NFS4_AT(DAT_005bad14, 0x5bad14)
NFS4_AT(DAT_005bad18, 0x5bad18)
NFS4_AT(DAT_005bad34, 0x5bad34)
NFS4_AT(DAT_005bad38, 0x5bad38)
NFS4_AT(DAT_005bad54, 0x5bad54)
NFS4_AT(DAT_005bad58, 0x5bad58)
NFS4_AT(DAT_005bad74, 0x5bad74)
NFS4_AT(DAT_005bad78, 0x5bad78)
NFS4_AT(DAT_005bad94, 0x5bad94)
NFS4_AT(DAT_005bad98, 0x5bad98)
NFS4_AT(DAT_005badb4, 0x5badb4)
NFS4_AT(DAT_005badb8, 0x5badb8)
NFS4_AT(DAT_005badd4, 0x5badd4)
NFS4_AT(DAT_005badd8, 0x5badd8)
NFS4_AT(DAT_005badf4, 0x5badf4)
NFS4_AT(DAT_005badf8, 0x5badf8)
NFS4_AT(DAT_005bae14, 0x5bae14)
NFS4_AT(DAT_005bae18, 0x5bae18)
NFS4_AT(DAT_005bae34, 0x5bae34)
NFS4_AT(DAT_005bae38, 0x5bae38)
NFS4_AT(DAT_005bae54, 0x5bae54)
NFS4_AT(DAT_005bae58, 0x5bae58)
NFS4_AT(DAT_005bae74, 0x5bae74)
NFS4_AT(DAT_005bae78, 0x5bae78)
NFS4_AT(DAT_005bae94, 0x5bae94)
NFS4_AT(DAT_005baec4, 0x5baec4)
NFS4_AT(DAT_005baee4, 0x5baee4)
NFS4_AT(DAT_005baee8, 0x5baee8)
NFS4_AT(DAT_005baefc, 0x5baefc)
NFS4_AT(DAT_005baf00, 0x5baf00)
NFS4_AT(DAT_005baf04, 0x5baf04)
NFS4_AT(DAT_005baf08, 0x5baf08)
NFS4_AT(DAT_005baf1c, 0x5baf1c)
NFS4_AT(DAT_005baf20, 0x5baf20)
NFS4_AT(DAT_005baf24, 0x5baf24)
NFS4_AT(DAT_005baf28, 0x5baf28)
NFS4_AT(DAT_005baf3c, 0x5baf3c)
NFS4_AT(DAT_005baf40, 0x5baf40)
NFS4_AT(DAT_005baf44, 0x5baf44)
NFS4_AT(DAT_005baf48, 0x5baf48)
NFS4_AT(DAT_005baf5c, 0x5baf5c)
NFS4_AT(DAT_005baf60, 0x5baf60)
NFS4_AT(DAT_005baf64, 0x5baf64)
NFS4_AT(DAT_005bafc4, 0x5bafc4)
NFS4_AT(DAT_005bafc8, 0x5bafc8)
NFS4_AT(DAT_005bafe4, 0x5bafe4)
NFS4_AT(DAT_005bafe8, 0x5bafe8)
NFS4_AT(DAT_005bb004, 0x5bb004)
NFS4_AT(DAT_005bb008, 0x5bb008)
NFS4_AT(DAT_005bb024, 0x5bb024)
NFS4_AT(DAT_005bb028, 0x5bb028)
NFS4_AT(DAT_005bb044, 0x5bb044)
NFS4_AT(DAT_005bb0a4, 0x5bb0a4)
NFS4_AT(DAT_005bb0a8, 0x5bb0a8)
NFS4_AT(DAT_005bb0bc, 0x5bb0bc)
NFS4_AT(DAT_005bb0c0, 0x5bb0c0)
NFS4_AT(DAT_005bb0c4, 0x5bb0c4)
NFS4_AT(DAT_005bb0c8, 0x5bb0c8)
NFS4_AT(DAT_005bb0dc, 0x5bb0dc)
NFS4_AT(DAT_005bb0e0, 0x5bb0e0)
NFS4_AT(DAT_005bb0e4, 0x5bb0e4)
NFS4_AT(DAT_005bb0e8, 0x5bb0e8)
NFS4_AT(DAT_005bb0fc, 0x5bb0fc)
NFS4_AT(DAT_005bb100, 0x5bb100)
NFS4_AT(DAT_005bb104, 0x5bb104)
NFS4_AT(DAT_005bb108, 0x5bb108)
NFS4_AT(DAT_005bb11c, 0x5bb11c)
NFS4_AT(DAT_005bb120, 0x5bb120)
NFS4_AT(DAT_005bb124, 0x5bb124)
NFS4_AT(DAT_005bb128, 0x5bb128)
NFS4_AT(DAT_005bb144, 0x5bb144)
NFS4_AT(DAT_005bb148, 0x5bb148)
NFS4_AT(DAT_005bb164, 0x5bb164)
NFS4_AT(DAT_005bb168, 0x5bb168)
NFS4_AT(DAT_005bb184, 0x5bb184)
NFS4_AT(DAT_005bb188, 0x5bb188)
NFS4_AT(DAT_005bb1a4, 0x5bb1a4)
NFS4_AT(DAT_005bb1a8, 0x5bb1a8)
NFS4_AT(DAT_005bb1c4, 0x5bb1c4)
NFS4_AT(DAT_005bb1c8, 0x5bb1c8)
NFS4_AT(DAT_005bb1e4, 0x5bb1e4)
NFS4_AT(DAT_005bb1e8, 0x5bb1e8)
NFS4_AT(DAT_005bb204, 0x5bb204)
NFS4_AT(DAT_005bb208, 0x5bb208)
NFS4_AT(DAT_005bb224, 0x5bb224)
NFS4_AT(DAT_005bb228, 0x5bb228)
NFS4_AT(DAT_005bb244, 0x5bb244)
NFS4_AT(DAT_005bb248, 0x5bb248)
NFS4_AT(DAT_005bb264, 0x5bb264)
NFS4_AT(DAT_005bb268, 0x5bb268)
NFS4_AT(DAT_005bb284, 0x5bb284)
NFS4_AT(DAT_005bb288, 0x5bb288)
NFS4_AT(DAT_005bb2a4, 0x5bb2a4)
NFS4_AT(DAT_005bb304, 0x5bb304)
NFS4_AT(DAT_005bb364, 0x5bb364)
NFS4_AT(DAT_005bb37c, 0x5bb37c)
NFS4_AT(DAT_005bb380, 0x5bb380)
NFS4_AT(DAT_005bb38c, 0x5bb38c)
NFS4_AT(DAT_005bb39c, 0x5bb39c)
NFS4_AT(DAT_005bb3a0, 0x5bb3a0)
NFS4_AT(DAT_005bb3ac, 0x5bb3ac)
NFS4_AT(DAT_005bb3bc, 0x5bb3bc)
NFS4_AT(DAT_005bb3c0, 0x5bb3c0)
NFS4_AT(DAT_005bb3cc, 0x5bb3cc)
NFS4_AT(DAT_005bb3dc, 0x5bb3dc)
NFS4_AT(DAT_005bb3e0, 0x5bb3e0)
NFS4_AT(DAT_005bb3ec, 0x5bb3ec)
NFS4_AT(DAT_005bb3fc, 0x5bb3fc)
NFS4_AT(DAT_005bb400, 0x5bb400)
NFS4_AT(DAT_005bb40c, 0x5bb40c)
NFS4_AT(DAT_005bb41c, 0x5bb41c)
NFS4_AT(DAT_005bb420, 0x5bb420)
NFS4_AT(DAT_005bb43c, 0x5bb43c)
NFS4_AT(DAT_005bb440, 0x5bb440)
NFS4_AT(DAT_005bb45c, 0x5bb45c)
NFS4_AT(DAT_005bb460, 0x5bb460)
NFS4_AT(DAT_005bb47c, 0x5bb47c)
NFS4_AT(DAT_005bb480, 0x5bb480)
NFS4_AT(DAT_005bb49c, 0x5bb49c)
NFS4_AT(DAT_005bb4a0, 0x5bb4a0)
NFS4_AT(DAT_005bb4bc, 0x5bb4bc)
NFS4_AT(DAT_005bb4c0, 0x5bb4c0)
NFS4_AT(DAT_005bb4dc, 0x5bb4dc)
NFS4_AT(DAT_005bb4e0, 0x5bb4e0)
NFS4_AT(DAT_005bb4fc, 0x5bb4fc)
NFS4_AT(DAT_005bb500, 0x5bb500)
NFS4_AT(DAT_005bb51c, 0x5bb51c)
NFS4_AT(DAT_005bb520, 0x5bb520)
NFS4_AT(DAT_005bb53c, 0x5bb53c)
NFS4_AT(DAT_005bb540, 0x5bb540)
NFS4_AT(DAT_005bb54c, 0x5bb54c)
NFS4_AT(DAT_005bb55c, 0x5bb55c)
NFS4_AT(DAT_005bb560, 0x5bb560)
NFS4_AT(DAT_005bb57c, 0x5bb57c)
NFS4_AT(DAT_005bb580, 0x5bb580)
NFS4_AT(DAT_005bb59c, 0x5bb59c)
NFS4_AT(DAT_005bb5a0, 0x5bb5a0)
NFS4_AT(DAT_005bb5bc, 0x5bb5bc)
NFS4_AT(DAT_005bb5dc, 0x5bb5dc)
NFS4_AT(DAT_005bb5e0, 0x5bb5e0)
NFS4_AT(DAT_005bb5fc, 0x5bb5fc)
NFS4_AT(DAT_005bb600, 0x5bb600)
NFS4_AT(DAT_005bb61c, 0x5bb61c)
NFS4_AT(DAT_005bb620, 0x5bb620)
NFS4_AT(DAT_005bb63c, 0x5bb63c)
NFS4_AT(DAT_005bb640, 0x5bb640)
NFS4_AT(DAT_005bb65c, 0x5bb65c)
NFS4_AT(DAT_005bb660, 0x5bb660)
NFS4_AT(DAT_005bb67c, 0x5bb67c)
NFS4_AT(DAT_005bb680, 0x5bb680)
NFS4_AT(DAT_005bb69c, 0x5bb69c)
NFS4_AT(DAT_005bb6a0, 0x5bb6a0)
NFS4_AT(DAT_005bb6bc, 0x5bb6bc)
NFS4_AT(DAT_005bb6c0, 0x5bb6c0)
NFS4_AT(DAT_005bb6dc, 0x5bb6dc)
NFS4_AT(DAT_005bb6e0, 0x5bb6e0)
NFS4_AT(DAT_005bb6fc, 0x5bb6fc)
NFS4_AT(DAT_005bb700, 0x5bb700)
NFS4_AT(DAT_005bb71c, 0x5bb71c)
NFS4_AT(DAT_005bb720, 0x5bb720)
NFS4_AT(DAT_005bb73c, 0x5bb73c)
NFS4_AT(DAT_005bb740, 0x5bb740)
NFS4_AT(DAT_005bb75c, 0x5bb75c)
NFS4_AT(DAT_005bb760, 0x5bb760)
NFS4_AT(DAT_005bb77c, 0x5bb77c)
NFS4_AT(DAT_005bb780, 0x5bb780)
NFS4_AT(DAT_005bb79c, 0x5bb79c)
NFS4_AT(DAT_005bb7a0, 0x5bb7a0)
NFS4_AT(DAT_005bb7bc, 0x5bb7bc)
NFS4_AT(DAT_005bb7c0, 0x5bb7c0)
NFS4_AT(DAT_005bb7dc, 0x5bb7dc)
NFS4_AT(DAT_005bb7e0, 0x5bb7e0)
NFS4_AT(DAT_005bb7fc, 0x5bb7fc)
NFS4_AT(DAT_005bb800, 0x5bb800)
NFS4_AT(DAT_005bb81c, 0x5bb81c)
NFS4_AT(DAT_005bb820, 0x5bb820)
NFS4_AT(DAT_005bb83c, 0x5bb83c)
NFS4_AT(DAT_005bb840, 0x5bb840)
NFS4_AT(DAT_005bb85c, 0x5bb85c)
NFS4_AT(DAT_005bb860, 0x5bb860)
NFS4_AT(DAT_005bb87c, 0x5bb87c)
NFS4_AT(DAT_005bb880, 0x5bb880)
NFS4_AT(DAT_005bb89c, 0x5bb89c)
NFS4_AT(DAT_005bb8a0, 0x5bb8a0)
NFS4_AT(DAT_005bb8bc, 0x5bb8bc)
NFS4_AT(DAT_005bb8c0, 0x5bb8c0)
NFS4_AT(DAT_005bb8dc, 0x5bb8dc)
NFS4_AT(DAT_005bb8e0, 0x5bb8e0)
NFS4_AT(DAT_005bb8fc, 0x5bb8fc)
NFS4_AT(DAT_005bb900, 0x5bb900)
NFS4_AT(DAT_005bb91c, 0x5bb91c)
NFS4_AT(DAT_005bb920, 0x5bb920)
NFS4_AT(DAT_005bb93c, 0x5bb93c)
NFS4_AT(DAT_005bb940, 0x5bb940)
NFS4_AT(DAT_005bb95c, 0x5bb95c)
NFS4_AT(DAT_005bb960, 0x5bb960)
NFS4_AT(DAT_005bb97c, 0x5bb97c)
NFS4_AT(DAT_005bb980, 0x5bb980)
NFS4_AT(DAT_005bb99c, 0x5bb99c)
NFS4_AT(DAT_005bb9a0, 0x5bb9a0)
NFS4_AT(DAT_005bb9bc, 0x5bb9bc)
NFS4_AT(DAT_005bb9c0, 0x5bb9c0)
NFS4_AT(DAT_005bb9dc, 0x5bb9dc)
NFS4_AT(DAT_005bba1c, 0x5bba1c)
NFS4_AT(DAT_005bba2c, 0x5bba2c)
NFS4_AT(DAT_005bbc5c, 0x5bbc5c)
NFS4_AT(DAT_005bbc60, 0x5bbc60)
NFS4_AT(DAT_005bbc7c, 0x5bbc7c)
NFS4_AT(DAT_005bbc80, 0x5bbc80)
NFS4_AT(DAT_005bbc9c, 0x5bbc9c)
NFS4_AT(DAT_005bbca0, 0x5bbca0)
NFS4_AT(DAT_005bbcbc, 0x5bbcbc)
NFS4_AT(DAT_005bbcc0, 0x5bbcc0)
NFS4_AT(DAT_005bbcdc, 0x5bbcdc)
NFS4_AT(DAT_005bbce0, 0x5bbce0)
NFS4_AT(DAT_005bbcfc, 0x5bbcfc)
NFS4_AT(DAT_005bbd00, 0x5bbd00)
NFS4_AT(DAT_005bbd1c, 0x5bbd1c)
NFS4_AT(DAT_005bbd20, 0x5bbd20)
NFS4_AT(DAT_005bbd2c, 0x5bbd2c)
NFS4_AT(DAT_005bbd3c, 0x5bbd3c)
NFS4_AT(DAT_005bbd40, 0x5bbd40)
NFS4_AT(DAT_005bbd4c, 0x5bbd4c)
NFS4_AT(DAT_005bbd5c, 0x5bbd5c)
NFS4_AT(DAT_005bbd60, 0x5bbd60)
NFS4_AT(DAT_005bbd6c, 0x5bbd6c)
NFS4_AT(DAT_005bbd7c, 0x5bbd7c)
NFS4_AT(DAT_005bbd80, 0x5bbd80)
NFS4_AT(DAT_005bbd8c, 0x5bbd8c)
NFS4_AT(DAT_005bbd9c, 0x5bbd9c)
NFS4_AT(DAT_005bbda0, 0x5bbda0)
NFS4_AT(DAT_005bbdac, 0x5bbdac)
NFS4_AT(DAT_005bbdbc, 0x5bbdbc)
NFS4_AT(DAT_005bbdc0, 0x5bbdc0)
NFS4_AT(DAT_005bbdcc, 0x5bbdcc)
NFS4_AT(DAT_005bbddc, 0x5bbddc)
NFS4_AT(DAT_005bbe5c, 0x5bbe5c)
NFS4_AT(DAT_005bbe6c, 0x5bbe6c)
NFS4_AT(DAT_005bbe7c, 0x5bbe7c)
NFS4_AT(DAT_005bbe80, 0x5bbe80)
NFS4_AT(DAT_005bbe9c, 0x5bbe9c)
NFS4_AT(DAT_005bbea0, 0x5bbea0)
NFS4_AT(DAT_005bbebc, 0x5bbebc)
NFS4_AT(DAT_005bbec0, 0x5bbec0)
NFS4_AT(DAT_005bbedc, 0x5bbedc)
NFS4_AT(DAT_005bbee0, 0x5bbee0)
NFS4_AT(DAT_005bbefc, 0x5bbefc)
NFS4_AT(DAT_005bbf00, 0x5bbf00)
NFS4_AT(DAT_005bbf0c, 0x5bbf0c)
NFS4_AT(DAT_005bbf1c, 0x5bbf1c)
NFS4_AT(DAT_005bbf20, 0x5bbf20)
NFS4_AT(DAT_005bbf2c, 0x5bbf2c)
NFS4_AT(DAT_005bbf3c, 0x5bbf3c)
NFS4_AT(DAT_005bbf40, 0x5bbf40)
NFS4_AT(DAT_005bbf4c, 0x5bbf4c)
NFS4_AT(DAT_005bbf5c, 0x5bbf5c)
NFS4_AT(DAT_005bbf60, 0x5bbf60)
NFS4_AT(DAT_005bbf6c, 0x5bbf6c)
NFS4_AT(DAT_005bbf7c, 0x5bbf7c)
NFS4_AT(DAT_005bbf80, 0x5bbf80)
NFS4_AT(DAT_005bbf8c, 0x5bbf8c)
NFS4_AT(DAT_005bbf9c, 0x5bbf9c)
NFS4_AT(DAT_005bbfa0, 0x5bbfa0)
NFS4_AT(DAT_005bbfac, 0x5bbfac)
NFS4_AT(DAT_005bbfbc, 0x5bbfbc)
NFS4_AT(DAT_005bbfc0, 0x5bbfc0)
NFS4_AT(DAT_005bbfcc, 0x5bbfcc)
NFS4_AT(DAT_005bbfdc, 0x5bbfdc)
NFS4_AT(DAT_005bbfe0, 0x5bbfe0)
NFS4_AT(DAT_005bbfec, 0x5bbfec)
NFS4_AT(DAT_005bbffc, 0x5bbffc)
NFS4_AT(DAT_005bc000, 0x5bc000)
NFS4_AT(DAT_005bc004, 0x5bc004)
NFS4_AT(DAT_005bc008, 0x5bc008)
NFS4_AT(DAT_005bc00c, 0x5bc00c)
NFS4_AT(DAT_005bc01c, 0x5bc01c)
NFS4_AT(DAT_005bc020, 0x5bc020)
NFS4_AT(DAT_005bc02c, 0x5bc02c)
NFS4_AT(DAT_005bc03c, 0x5bc03c)
NFS4_AT(DAT_005bc040, 0x5bc040)
NFS4_AT(DAT_005bc04c, 0x5bc04c)
NFS4_AT(DAT_005bc05c, 0x5bc05c)
NFS4_AT(DAT_005bc060, 0x5bc060)
NFS4_AT(DAT_005bc06c, 0x5bc06c)
NFS4_AT(DAT_005bc07c, 0x5bc07c)
NFS4_AT(DAT_005bc09c, 0x5bc09c)
NFS4_AT(DAT_005bc0bc, 0x5bc0bc)
NFS4_AT(DAT_005bc0dc, 0x5bc0dc)
NFS4_AT(DAT_005bc0fc, 0x5bc0fc)
NFS4_AT(DAT_005bc100, 0x5bc100)
NFS4_AT(DAT_005bc11c, 0x5bc11c)
NFS4_AT(DAT_005bc120, 0x5bc120)
NFS4_AT(DAT_005bc13c, 0x5bc13c)
NFS4_AT(DAT_005bc140, 0x5bc140)
NFS4_AT(DAT_005bc15c, 0x5bc15c)
NFS4_AT(DAT_005bc160, 0x5bc160)
NFS4_AT(DAT_005bc17c, 0x5bc17c)
NFS4_AT(DAT_005bc1fc, 0x5bc1fc)
NFS4_AT(DAT_005bc27c, 0x5bc27c)
NFS4_AT(DAT_005bc280, 0x5bc280)
NFS4_AT(DAT_005bc29c, 0x5bc29c)
NFS4_AT(DAT_005bc2a0, 0x5bc2a0)
NFS4_AT(DAT_005bc2bc, 0x5bc2bc)
NFS4_AT(DAT_005bc2c0, 0x5bc2c0)
NFS4_AT(DAT_005bc2dc, 0x5bc2dc)
NFS4_AT(DAT_005bc2e0, 0x5bc2e0)
NFS4_AT(DAT_005bc2fc, 0x5bc2fc)
NFS4_AT(DAT_005bc37c, 0x5bc37c)
NFS4_AT(DAT_005bc3fc, 0x5bc3fc)
NFS4_AT(DAT_005bc400, 0x5bc400)
NFS4_AT(DAT_005bc41c, 0x5bc41c)
NFS4_AT(DAT_005bc420, 0x5bc420)
NFS4_AT(DAT_005bc43c, 0x5bc43c)
NFS4_AT(DAT_005bc440, 0x5bc440)
NFS4_AT(DAT_005bc45c, 0x5bc45c)
NFS4_AT(DAT_005bc460, 0x5bc460)
NFS4_AT(DAT_005bc47c, 0x5bc47c)
NFS4_AT(DAT_005bc480, 0x5bc480)
NFS4_AT(DAT_005bc49c, 0x5bc49c)
NFS4_AT(DAT_005bc4a0, 0x5bc4a0)
NFS4_AT(DAT_005bc4bc, 0x5bc4bc)
NFS4_AT(DAT_005bc4c0, 0x5bc4c0)
NFS4_AT(DAT_005bc4dc, 0x5bc4dc)
NFS4_AT(DAT_005bc4e0, 0x5bc4e0)
NFS4_AT(DAT_005bc4fc, 0x5bc4fc)
NFS4_AT(DAT_005bc55c, 0x5bc55c)
NFS4_AT(DAT_005bc5bc, 0x5bc5bc)
NFS4_AT(DAT_005bc5cc, 0x5bc5cc)
NFS4_AT(DAT_005bc5f4, 0x5bc5f4)
NFS4_AT(DAT_005bc5f8, 0x5bc5f8)
NFS4_AT(DAT_005bc604, 0x5bc604)
NFS4_AT(DAT_005bc614, 0x5bc614)
NFS4_AT(DAT_005bc618, 0x5bc618)
NFS4_AT(DAT_005bc624, 0x5bc624)
NFS4_AT(DAT_005bc634, 0x5bc634)
NFS4_AT(DAT_005bc638, 0x5bc638)
NFS4_AT(DAT_005bc644, 0x5bc644)
NFS4_AT(DAT_005bc654, 0x5bc654)
NFS4_AT(DAT_005bc658, 0x5bc658)
NFS4_AT(DAT_005bc664, 0x5bc664)
NFS4_AT(DAT_005bc674, 0x5bc674)
NFS4_AT(DAT_005bc6a4, 0x5bc6a4)
NFS4_AT(DAT_005bc704, 0x5bc704)
NFS4_AT(DAT_005bc734, 0x5bc734)
NFS4_AT(DAT_005bc764, 0x5bc764)
NFS4_AT(DAT_005bc794, 0x5bc794)
NFS4_AT(mm_saved_zoom, 0x5bc894)
NFS4_AT(DAT_005bc898, 0x5bc898)
NFS4_AT(DAT_005bc89c, 0x5bc89c)
NFS4_AT(DAT_005bc8b0, 0x5bc8b0)
NFS4_AT(DAT_005bc8b4, 0x5bc8b4)
NFS4_AT(DAT_005bc8b8, 0x5bc8b8)
NFS4_AT(DAT_005bc8bc, 0x5bc8bc)
NFS4_AT(DAT_005bc8d0, 0x5bc8d0)
NFS4_AT(DAT_005bc8d4, 0x5bc8d4)
NFS4_AT(DAT_005bc8d8, 0x5bc8d8)
NFS4_AT(DAT_005bc8dc, 0x5bc8dc)
NFS4_AT(DAT_005bc8f0, 0x5bc8f0)
NFS4_AT(DAT_005bc8f4, 0x5bc8f4)
NFS4_AT(DAT_005bc8f8, 0x5bc8f8)
NFS4_AT(DAT_005bc8fc, 0x5bc8fc)
NFS4_AT(DAT_005bc910, 0x5bc910)
NFS4_AT(DAT_005bc914, 0x5bc914)
NFS4_AT(g_named_tbl, 0x5bc9a4)
NFS4_AT(g_default_1p, 0x5bca14)
NFS4_AT(g_default_2p, 0x5bca60)
NFS4_AT(g_glow_defaults, 0x5bcaf8)
NFS4_AT(DAT_005bcdf8, 0x5bcdf8)
NFS4_AT(DAT_005bce48, 0x5bce48)
NFS4_AT(DAT_005bce98, 0x5bce98)
NFS4_AT(g_life_max, 0x5bcee8)
NFS4_AT(g_len_scale, 0x5bceec)
NFS4_AT(DAT_005bcef0, 0x5bcef0)
NFS4_AT(g_size_scale, 0x5bcef4)
NFS4_AT(g_spread, 0x5bcef8)
NFS4_AT(g_p0, 0x5bcefc)
NFS4_AT(g_p1, 0x5bcf00)
NFS4_AT(g_p2, 0x5bcf04)
NFS4_AT(g_p3, 0x5bcf08)
NFS4_AT(g_p4, 0x5bcf0c)
NFS4_AT(g_prog_base_5, 0x5bcf10)
NFS4_AT(g_prog_scale, 0x5bcf14)
NFS4_AT(DAT_005bcf18, 0x5bcf18)
NFS4_AT(DAT_005bcf1c, 0x5bcf1c)
NFS4_AT(DAT_005bcf20, 0x5bcf20)
NFS4_AT(DAT_005bcf24, 0x5bcf24)
NFS4_AT(DAT_005bcf28, 0x5bcf28)
NFS4_AT(DAT_005bcf2c, 0x5bcf2c)
NFS4_AT(DAT_005bcf30, 0x5bcf30)
NFS4_AT(g_menucom_car_transfer, 0x5bcfb0)
NFS4_AT(g_wheel_enabled, 0x5bcfc4)
NFS4_AT(g_mrc_texture_mem_limit, 0x5bcfc8)
NFS4_AT(g_mrc_light_dir, 0x5bcfcc)
NFS4_AT(DAT_005bcfd0, 0x5bcfd0)
NFS4_AT(DAT_005bcfd4, 0x5bcfd4)
NFS4_AT(m_amb_r, 0x5bcfd8)
NFS4_AT(m_amb_g, 0x5bcfdc)
NFS4_AT(m_amb_b, 0x5bcfe0)
NFS4_AT(m_amb_max_r, 0x5bcfe4)
NFS4_AT(m_amb_max_g, 0x5bcfe8)
NFS4_AT(m_amb_max_b, 0x5bcfec)
NFS4_AT(m_amb_rng_r, 0x5bcff0)
NFS4_AT(m_amb_rng_g, 0x5bcff4)
NFS4_AT(m_amb_rng_b, 0x5bcff8)
NFS4_AT(m_env_color, 0x5bcffc)
NFS4_AT(m_flat_color, 0x5bd000)
NFS4_AT(m_dark_color, 0x5bd004)
NFS4_AT(m_env_color_alt, 0x5bd008)
NFS4_AT(m_alpha_a, 0x5bd00c)
NFS4_AT(m_alpha_b, 0x5bd010)
NFS4_AT(DAT_005bd014, 0x5bd014)
NFS4_AT(g_mrc_env_matrix, 0x5bd018)
NFS4_AT(DAT_005bd01c, 0x5bd01c)
NFS4_AT(DAT_005bd020, 0x5bd020)
NFS4_AT(DAT_005bd024, 0x5bd024)
NFS4_AT(DAT_005bd028, 0x5bd028)
NFS4_AT(DAT_005bd02c, 0x5bd02c)
NFS4_AT(DAT_005bd030, 0x5bd030)
NFS4_AT(DAT_005bd034, 0x5bd034)
NFS4_AT(DAT_005bd038, 0x5bd038)
NFS4_AT(DAT_005bd03c, 0x5bd03c)
NFS4_AT(DAT_005bd04c, 0x5bd04c)
NFS4_AT(DAT_005bd05c, 0x5bd05c)
NFS4_AT(DAT_005bd05d, 0x5bd05d)
NFS4_AT(DAT_005bd05e, 0x5bd05e)
NFS4_AT(DAT_005bd060, 0x5bd060)
NFS4_AT(DAT_005bd064, 0x5bd064)
NFS4_AT(DAT_005bd070, 0x5bd070)
NFS4_AT(DAT_005bd084, 0x5bd084)
NFS4_AT(g_local_version, 0x5bd110)
NFS4_AT(DAT_005bd118, 0x5bd118)
NFS4_AT(DAT_005bd11c, 0x5bd11c)
NFS4_AT(g_autoplay_changed, 0x5bd14c)
NFS4_AT(g_autoplay_key, 0x5bd150)
NFS4_AT(g_autoplay_saved, 0x5bd158)
NFS4_AT(DAT_005bd160, 0x5bd160)
NFS4_AT(DAT_005bd198, 0x5bd198)
NFS4_AT(g_dll_names, 0x5bd1b0)
NFS4_AT(g_dll_default, 0x5bd1c8)
NFS4_AT(g_peer_version, 0x5bd250)
NFS4_AT(DAT_005bd284, 0x5bd284)
NFS4_AT(DAT_005bd2dc, 0x5bd2dc)
NFS4_AT(DAT_005bd35c, 0x5bd35c)
NFS4_AT(DAT_005bd3dc, 0x5bd3dc)
NFS4_AT(g_cfg_elem_size, 0x5bd3fc)
NFS4_AT(g_cfg_tbl, 0x5bd414)
NFS4_AT(g_cfg_defaults1, 0x5bdee0)
NFS4_AT(g_cfg_defaults, 0x5be344)
NFS4_AT(DAT_005be7d8, 0x5be7d8)
NFS4_AT(DAT_005be7f8, 0x5be7f8)
NFS4_AT(DAT_005be810, 0x5be810)
NFS4_AT(DAT_005be828, 0x5be828)
NFS4_AT(DAT_005be840, 0x5be840)
NFS4_AT(DAT_005be858, 0x5be858)
NFS4_AT(DAT_005be870, 0x5be870)
NFS4_AT(DAT_005be888, 0x5be888)
NFS4_AT(DAT_005be8a0, 0x5be8a0)
NFS4_AT(DAT_005be8b8, 0x5be8b8)
NFS4_AT(DAT_005be8d0, 0x5be8d0)
NFS4_AT(DAT_005be8e8, 0x5be8e8)
NFS4_AT(DAT_005be92e, 0x5be92e)
NFS4_AT(g_ev_panel_x, 0x5be930)
NFS4_AT(g_ev_panel_y, 0x5be932)
NFS4_AT(DAT_005be934, 0x5be934)
NFS4_AT(g_page_flags, 0x5be938)
NFS4_AT(DAT_005be93a, 0x5be93a)
NFS4_AT(g_cache_tier, 0x5be94c)
NFS4_AT(g_cache_event, 0x5be950)
NFS4_AT(g_cache_car, 0x5be954)
NFS4_AT(g_pages, 0x5beb50)
NFS4_AT(DAT_005beb64, 0x5beb64)
NFS4_AT(DAT_005beb68, 0x5beb68)
NFS4_AT(DAT_005beb6c, 0x5beb6c)
NFS4_AT(DAT_005beb70, 0x5beb70)
NFS4_AT(DAT_005beb74, 0x5beb74)
NFS4_AT(DAT_005beb78, 0x5beb78)
NFS4_AT(g_series_coef, 0x5bec28)
NFS4_AT(g_idx_fx, 0x5bec50)
NFS4_AT(g_idx_fl, 0x5bec5c)
NFS4_AT(DAT_005bec68, 0x5bec68)
NFS4_AT(DAT_005bec69, 0x5bec69)
NFS4_AT(DAT_005bec6a, 0x5bec6a)
NFS4_AT(DAT_005bec6b, 0x5bec6b)
NFS4_AT(DAT_005bec6c, 0x5bec6c)
NFS4_AT(DAT_005bec70, 0x5bec70)
NFS4_AT(DAT_005bec74, 0x5bec74)
NFS4_AT(DAT_005bec78, 0x5bec78)
NFS4_AT(DAT_005beccc, 0x5beccc)
NFS4_AT(DAT_005becd0, 0x5becd0)
NFS4_AT(DAT_005becfc, 0x5becfc)
NFS4_AT(DAT_005bed00, 0x5bed00)
NFS4_AT(DAT_005bed04, 0x5bed04)
NFS4_AT(DAT_005bed08, 0x5bed08)
NFS4_AT(DAT_005bed0c, 0x5bed0c)
NFS4_AT(DAT_005bed10, 0x5bed10)
NFS4_AT(DAT_005bed11, 0x5bed11)
NFS4_AT(DAT_005bed14, 0x5bed14)
NFS4_AT(DAT_005bed24, 0x5bed24)
NFS4_AT(DAT_005bed34, 0x5bed34)
NFS4_AT(DAT_005bed44, 0x5bed44)
NFS4_AT(DAT_005bed54, 0x5bed54)
NFS4_AT(DAT_005bed64, 0x5bed64)
NFS4_AT(DAT_005bed74, 0x5bed74)
NFS4_AT(DAT_005bed84, 0x5bed84)
NFS4_AT(DAT_005bed94, 0x5bed94)
NFS4_AT(DAT_005beda4, 0x5beda4)
NFS4_AT(DAT_005bedb4, 0x5bedb4)
NFS4_AT(DAT_005bedc4, 0x5bedc4)
NFS4_AT(DAT_005bedd4, 0x5bedd4)
NFS4_AT(DAT_005bede4, 0x5bede4)
NFS4_AT(DAT_005bedf4, 0x5bedf4)
NFS4_AT(DAT_005bee04, 0x5bee04)
NFS4_AT(DAT_005bee14, 0x5bee14)
NFS4_AT(DAT_005bee24, 0x5bee24)
NFS4_AT(DAT_005bee34, 0x5bee34)
NFS4_AT(DAT_005bee44, 0x5bee44)
NFS4_AT(DAT_005bee54, 0x5bee54)
NFS4_AT(DAT_005bee58, 0x5bee58)
NFS4_AT(g_cam_tab_menu, 0x5bee60)
NFS4_AT(g_cam_tab_auto, 0x5bee84)
NFS4_AT(g_autologon_b, 0x5beed8)
NFS4_AT(DAT_005beee0, 0x5beee0)
NFS4_AT(DAT_005bef04, 0x5bef04)
NFS4_AT(npsq_handlers, 0x5bef08)
NFS4_AT(g_mode_cur, 0x5bef94)
NFS4_AT(DAT_005bef98, 0x5bef98)
NFS4_AT(DAT_005bef9c, 0x5bef9c)
NFS4_AT(DAT_005befa0, 0x5befa0)
NFS4_AT(g_vmem, 0x5befa4)
NFS4_AT(DAT_005befa8, 0x5befa8)
NFS4_AT(DAT_005bf128, 0x5bf128)
NFS4_AT(DAT_005bf168, 0x5bf168)
NFS4_AT(DAT_005bf1e8, 0x5bf1e8)
NFS4_AT(g_idle_count, 0x5bf268)
NFS4_AT(g_no_send, 0x5bf26c)
NFS4_AT(g_flag_5bf270, 0x5bf270)
NFS4_AT(g_prop_defs, 0x5bf274)
NFS4_AT(DAT_005bf2ac, 0x5bf2ac)
NFS4_AT(DAT_005bf2b0, 0x5bf2b0)
NFS4_AT(DAT_005bf2b4, 0x5bf2b4)
NFS4_AT(DAT_005bf2b8, 0x5bf2b8)
NFS4_AT(g_stream_names, 0x5bf2d4)
NFS4_AT(g_up_vec, 0x5bf2f4)
NFS4_AT(DAT_005bf300, 0x5bf300)
NFS4_AT(DAT_005bf310, 0x5bf310)
NFS4_AT(DAT_005bf4c0, 0x5bf4c0)
NFS4_AT(DAT_005bf4c4, 0x5bf4c4)
NFS4_AT(DAT_005bf700, 0x5bf700)
NFS4_AT(DAT_005bf750, 0x5bf750)
NFS4_AT(DAT_005bf751, 0x5bf751)
NFS4_AT(DAT_005bf752, 0x5bf752)
NFS4_AT(DAT_005bf753, 0x5bf753)
NFS4_AT(DAT_005bf754, 0x5bf754)
NFS4_AT(DAT_005bf755, 0x5bf755)
NFS4_AT(DAT_005bf756, 0x5bf756)
NFS4_AT(DAT_005bf757, 0x5bf757)
NFS4_AT(DAT_005bf790, 0x5bf790)
NFS4_AT(DAT_005bf820, 0x5bf820)
NFS4_AT(DAT_005bfa28, 0x5bfa28)
NFS4_AT(DAT_005bfa29, 0x5bfa29)
NFS4_AT(DAT_005bfa2a, 0x5bfa2a)
NFS4_AT(DAT_005bfa2b, 0x5bfa2b)
NFS4_AT(DAT_005bfb80, 0x5bfb80)
NFS4_AT(g_sep1, 0x5bfc10)
NFS4_AT(g_sep2, 0x5bfc18)
NFS4_AT(g_surface_restitution, 0x5bfc80)
NFS4_AT(DAT_005bfce0, 0x5bfce0)
NFS4_AT(DAT_005bfe00, 0x5bfe00)
NFS4_AT(DAT_005bfe0c, 0x5bfe0c)
NFS4_AT(DAT_005c0820, 0x5c0820)
NFS4_AT(g_grip_table, 0x5c0880)
NFS4_AT(g_font_color, 0x5c09a0)
NFS4_AT(DAT_005c09a4, 0x5c09a4)
NFS4_AT(DAT_005c09a8, 0x5c09a8)
NFS4_AT(DAT_005c2e94, 0x5c2e94)
NFS4_AT(g_tex_palette, 0x5c2eac)
NFS4_AT(g_clut_ptr, 0x5c2eb0)
NFS4_AT(g_draw_f_a, 0x5c2eb4)
NFS4_AT(g_draw_f_b, 0x5c2eb8)
NFS4_AT(g_thrashed_quad_verts, 0x5c2ebc)
NFS4_AT(DAT_005c2f3c, 0x5c2f3c)
NFS4_AT(DAT_005c2fbc, 0x5c2fbc)
NFS4_AT(DAT_005c3244, 0x5c3244)
NFS4_AT(DAT_005c3245, 0x5c3245)
NFS4_AT(DAT_005c3246, 0x5c3246)
NFS4_AT(DAT_005c3247, 0x5c3247)
NFS4_AT(g_emitter_slots, 0x5c339c)
NFS4_AT(cl_tab_enabled, 0x5c33cc)
NFS4_AT(cl_coltab, 0x5c33dc)
NFS4_AT(DAT_005c34a0, 0x5c34a0)
NFS4_AT(DAT_005c3568, 0x5c3568)
NFS4_AT(g_movie_names, 0x5c3618)
NFS4_AT(g_wall_movie_tbl, 0x5c3638)
NFS4_AT(g_wall_panel_idx, 0x5c3758)
NFS4_AT(DAT_005c375c, 0x5c375c)
NFS4_AT(DAT_005c3760, 0x5c3760)
NFS4_AT(DAT_005c3764, 0x5c3764)
NFS4_AT(DAT_005c3768, 0x5c3768)
NFS4_AT(DAT_005c376c, 0x5c376c)
NFS4_AT(DAT_005c3770, 0x5c3770)
NFS4_AT(DAT_005c3780, 0x5c3780)
NFS4_AT(DAT_005c3784, 0x5c3784)
NFS4_AT(DAT_005c3788, 0x5c3788)
NFS4_AT(DAT_005c378c, 0x5c378c)
NFS4_AT(DAT_005c3790, 0x5c3790)
NFS4_AT(DAT_005c37a0, 0x5c37a0)
NFS4_AT(DAT_005c37a4, 0x5c37a4)
NFS4_AT(DAT_005c37a8, 0x5c37a8)
NFS4_AT(DAT_005c37ac, 0x5c37ac)
NFS4_AT(DAT_005c37b0, 0x5c37b0)
NFS4_AT(DAT_005c37c0, 0x5c37c0)
NFS4_AT(DAT_005c37c4, 0x5c37c4)
NFS4_AT(DAT_005c37c8, 0x5c37c8)
NFS4_AT(DAT_005c37cc, 0x5c37cc)
NFS4_AT(DAT_005c37d0, 0x5c37d0)
NFS4_AT(g_wall_layout, 0x5c37e0)
NFS4_AT(g_wall_rows, 0x5c37e4)
NFS4_AT(g_wall_height, 0x5c37e8)
NFS4_AT(g_wall_fade_on, 0x5c37ec)
NFS4_AT(g_wall_mode, 0x5c37f0)
NFS4_AT(g_cam_loaded1, 0x5c3804)
NFS4_AT(g_cam_loaded2, 0x5c3808)
NFS4_AT(g_cam_loaded3, 0x5c380c)
NFS4_AT(g_cam_loaded4, 0x5c3810)
NFS4_AT(DAT_005c3814, 0x5c3814)
NFS4_AT(DAT_005c3818, 0x5c3818)
NFS4_AT(DAT_005c3824, 0x5c3824)
NFS4_AT(DAT_005c3828, 0x5c3828)
NFS4_AT(DAT_005c3830, 0x5c3830)
NFS4_AT(DAT_005c383c, 0x5c383c)
NFS4_AT(g_heap_block, 0x5c38e4)
NFS4_AT(g_vid_state, 0x5c3908)
NFS4_AT(DAT_005c390c, 0x5c390c)
NFS4_AT(DAT_005c3910, 0x5c3910)
NFS4_AT(DAT_005c3914, 0x5c3914)
NFS4_AT(DAT_005c3918, 0x5c3918)
NFS4_AT(g_disp_w, 0x5c3928)
NFS4_AT(g_disp_h, 0x5c392c)
NFS4_AT(g_default_bpp, 0x5c3930)
NFS4_AT(g_config, 0x5c3934)
NFS4_AT(g_num_pages, 0x5c3938)
NFS4_AT(DAT_005c393c, 0x5c393c)
NFS4_AT(g_clip_x, 0x5c3940)
NFS4_AT(g_clip_y, 0x5c3944)
NFS4_AT(g_view_w, 0x5c3948)
NFS4_AT(g_view_h, 0x5c394c)
NFS4_AT(g_fpu_flag, 0x5c3950)
NFS4_AT(g_cpu_family6, 0x5c3954)
NFS4_AT(g_mmx_flag, 0x5c3958)
NFS4_AT(g_cpu_3dnow, 0x5c395c)
NFS4_AT(g_cpu_tsc, 0x5c3960)
NFS4_AT(g_cpu_cmov, 0x5c3964)
NFS4_AT(g_cpu_is_intel, 0x5c3968)
NFS4_AT(g_cpu_is_cyrix, 0x5c396c)
NFS4_AT(g_cpu_is_amd, 0x5c3970)
NFS4_AT(g_timer_rate_hz, 0x5c397c)
NFS4_AT(g_page_surf, 0x5c3984)
NFS4_AT(g_commit_count, 0x5c3988)
NFS4_AT(DAT_005c398c, 0x5c398c)
NFS4_AT(DAT_005c3990, 0x5c3990)
NFS4_AT(g_dummy_surf, 0x5c3994)
NFS4_AT(g_heap_default_flags, 0x5c3998)
NFS4_AT(g_last_read_size, 0x5c399c)
NFS4_AT(g_dbg_output, 0x5c39a0)
NFS4_AT(g_alloc_fail_cnt, 0x5c39a4)
NFS4_AT(g_loc_info, 0x5c39ac)
NFS4_AT(g_quiet_flag, 0x5c39b0)
NFS4_AT(g_thrash_is_fx, 0x5c39b4)
NFS4_AT(g_abort_filter, 0x5c39b8)
NFS4_AT(g_abort_cb2, 0x5c39bc)
NFS4_AT(g_abort_cb3, 0x5c39c0)
NFS4_AT(g_abort_cb1, 0x5c39c4)
NFS4_AT(g_proj_half_w, 0x5c39c8)
NFS4_AT(g_proj_half_h, 0x5c39cc)
NFS4_AT(g_proj_org_x, 0x5c39d0)
NFS4_AT(g_proj_org_y, 0x5c39d4)
NFS4_AT(DAT_005c39d8, 0x5c39d8)
NFS4_AT(DAT_005c39dc, 0x5c39dc)
NFS4_AT(g_proj_scale_x, 0x5c39e0)
NFS4_AT(g_proj_scale_y, 0x5c39e4)
NFS4_AT(DAT_005c39e8, 0x5c39e8)
NFS4_AT(g_proj_hfov, 0x5c39ec)
NFS4_AT(g_proj_vfov, 0x5c39f0)
NFS4_AT(g_proj_aspect, 0x5c39f4)
NFS4_AT(g_serial_flag, 0x5c39fc)
NFS4_AT(g_mouse_cb0, 0x5c3a00)
NFS4_AT(g_mouse_cb1, 0x5c3a04)
NFS4_AT(g_mouse_cb2, 0x5c3a08)
NFS4_AT(g_mouse_cb3, 0x5c3a0c)
NFS4_AT(g_mouse_cb, 0x5c3a10)
NFS4_AT(g_thread_create_cs, 0x5c3a24)
NFS4_AT(g_zero_vec, 0x5c3a30)
NFS4_AT(DAT_005c3a34, 0x5c3a34)
NFS4_AT(DAT_005c3a38, 0x5c3a38)
NFS4_AT(g_identity3, 0x5c3a3c)
NFS4_AT(DAT_005c3a68, 0x5c3a68)
NFS4_AT(g_late_ticks, 0x5c3a88)
NFS4_AT(g_timer_pause_count, 0x5c3a8c)
NFS4_AT(g_cpu_vendor, 0x5c3a90)
NFS4_AT(g_cpu_family, 0x5c3aa0)
NFS4_AT(g_cpu_model, 0x5c3aa4)
NFS4_AT(g_cpu_stepping, 0x5c3aa8)
NFS4_AT(g_audio_quality, 0x5c3aac)
NFS4_AT(g_reg_busy, 0x5c3ab4)
NFS4_AT(DAT_005c3ab8, 0x5c3ab8)
NFS4_AT(g_find_handle, 0x5c3ac0)
NFS4_AT(DAT_005c3ac4, 0x5c3ac4)
NFS4_AT(g_esc_exits, 0x5c3ac8)
NFS4_AT(g_caps_lock, 0x5c3acc)
NFS4_AT(g_key_state, 0x5c3ad0)
NFS4_AT(g_key_abort, 0x5c3ad1)
NFS4_AT(DAT_005c3ae9, 0x5c3ae9)
NFS4_AT(g_ctrl, 0x5c3aed)
NFS4_AT(DAT_005c3af2, 0x5c3af2)
NFS4_AT(g_shift_l, 0x5c3afa)
NFS4_AT(DAT_005c3b06, 0x5c3b06)
NFS4_AT(g_key_flag, 0x5c3b07)
NFS4_AT(DAT_005c3b08, 0x5c3b08)
NFS4_AT(DAT_005c3b50, 0x5c3b50)
NFS4_AT(DAT_005c3bab, 0x5c3bab)
NFS4_AT(DAT_005c3c06, 0x5c3c06)
NFS4_AT(DAT_005c3c61, 0x5c3c61)
NFS4_AT(DAT_005c3cbc, 0x5c3cbc)
NFS4_AT(g_thrash_dll, 0x5c3d18)
NFS4_AT(g_thrash_slot, 0x5c3d1c)
NFS4_AT(DAT_005c3d20, 0x5c3d20)
NFS4_AT(g_ctype_tbl, 0x5c4180)
NFS4_AT(DAT_005c4284, 0x5c4284)
NFS4_AT(DAT_005c4304, 0x5c4304)
NFS4_AT(DAT_005c4308, 0x5c4308)
NFS4_AT(DAT_005c430c, 0x5c430c)
NFS4_AT(DAT_005c4310, 0x5c4310)
NFS4_AT(g_recip_done, 0x5c4314)
NFS4_AT(g_msg_count, 0x5c431c)
NFS4_AT(DAT_005c4320, 0x5c4320)
NFS4_AT(g_quit_flag, 0x5c4324)
NFS4_AT(g_screensaver, 0x5c4328)
NFS4_AT(g_lowpower, 0x5c432c)
NFS4_AT(g_hook_handle, 0x5c4330)
NFS4_AT(g_hook_enabled, 0x5c4334)
NFS4_AT(g_hook_filter, 0x5c4338)
NFS4_AT(g_hook_cb, 0x5c433c)
NFS4_AT(DAT_005c4340, 0x5c4340)
NFS4_AT(DAT_005c4344, 0x5c4344)
NFS4_AT(g_activate_cb, 0x5c4348)
NFS4_AT(DAT_005c434c, 0x5c434c)
NFS4_AT(g_mouse_cs, 0x5c4350)
NFS4_AT(g_scan_remap, 0x5c4358)
NFS4_AT(DAT_005c435c, 0x5c435c)
NFS4_AT(g_mutex_name, 0x5c4360)
NFS4_AT(DAT_005c4364, 0x5c4364)
NFS4_AT(g_activated, 0x5c4368)
NFS4_AT(DAT_005c436c, 0x5c436c)
NFS4_AT(DAT_005c4374, 0x5c4374)
NFS4_AT(DAT_005c4375, 0x5c4375)
NFS4_AT(DAT_005c4378, 0x5c4378)
NFS4_AT(DAT_005c437c, 0x5c437c)
NFS4_AT(DAT_005c4380, 0x5c4380)
NFS4_AT(DAT_005c4384, 0x5c4384)
NFS4_AT(DAT_005c4388, 0x5c4388)
NFS4_AT(g_blitter_idx, 0x5c441c)
NFS4_AT(DAT_005c4420, 0x5c4420)
NFS4_AT(DAT_005c4430, 0x5c4430)
NFS4_AT(g_blit_hook, 0x5c4448)
NFS4_AT(g_blit_key, 0x5c4450)
NFS4_AT(g_poll_cb, 0x5c4454)
NFS4_AT(g_deadline, 0x5c4458)
NFS4_AT(DAT_005c445c, 0x5c445c)
NFS4_AT(g_sfont_index_count, 0x5c4460)
NFS4_AT(g_sfont_index_table, 0x5c4464)
NFS4_AT(g_sfont_batch_flag, 0x5c4468)
NFS4_AT(g_sfont_bound_texture, 0x5c446c)
NFS4_AT(g_vidwnd_main, 0x5c4470)
NFS4_AT(DAT_005c4474, 0x5c4474)
NFS4_AT(g_clip_y_org, 0x5c4478)
NFS4_AT(g_clip_left, 0x5c447c)
NFS4_AT(g_clip_top, 0x5c4480)
NFS4_AT(g_clip_right, 0x5c4484)
NFS4_AT(g_clip_bottom, 0x5c4488)
NFS4_AT(g_surface_bpp, 0x5c448c)
NFS4_AT(g_surface_flags, 0x5c448d)
NFS4_AT(g_fd_nofast, 0x5c448e)
NFS4_AT(g_fb_base, 0x5c4490)
NFS4_AT(g_fd_pitch, 0x5c4498)
NFS4_AT(g_fd_rowtab, 0x5c449c)
NFS4_AT(g_fd_coltab, 0x5c44a0)
NFS4_AT(DAT_005c44a4, 0x5c44a4)
NFS4_AT(g_vidwnd_static_a, 0x5c44a8)
NFS4_AT(DAT_005c44ac, 0x5c44ac)
NFS4_AT(DAT_005c44b0, 0x5c44b0)
NFS4_AT(DAT_005c44c4, 0x5c44c4)
NFS4_AT(DAT_005c44c5, 0x5c44c5)
NFS4_AT(DAT_005c44d4, 0x5c44d4)
NFS4_AT(DAT_005c44d8, 0x5c44d8)
NFS4_AT(g_vidwnd_static_b, 0x5c44e0)
NFS4_AT(g_tbl_a, 0x5c450c)
NFS4_AT(g_tbl_b, 0x5c4510)
NFS4_AT(g_async_next_id, 0x5c4518)
NFS4_AT(g_font_obj, 0x5c451c)
NFS4_AT(g_cs_pool_count, 0x5c474c)
NFS4_AT(g_cs_free_list, 0x5c4750)
NFS4_AT(g_invmap, 0x5c4754)
NFS4_AT(g_used_flags, 0x5c4758)
NFS4_AT(DAT_005c4858, 0x5c4858)
NFS4_AT(g_timer_quit, 0x5c487c)
NFS4_AT(g_event, 0x5c4880)
NFS4_AT(DAT_005c4884, 0x5c4884)
NFS4_AT(DAT_005c4e74, 0x5c4e74)
NFS4_AT(g_mad_quant, 0x5c5674)
NFS4_AT(g_sess_member_tmo, 0x5c5774)
NFS4_AT(g_sess_keepalive, 0x5c5778)
NFS4_AT(g_nt_timeout, 0x5c577c)
NFS4_AT(g_ntrans_provider_count, 0x5c5784)
NFS4_AT(g_nt_init, 0x5c5788)
NFS4_AT(g_net_timeout, 0x5c5790)
NFS4_AT(g_nc_init, 0x5c5794)
NFS4_AT(g_nc_pollref, 0x5c5798)
NFS4_AT(g_nc_regcs, 0x5c579c)
NFS4_AT(g_nc_nreg, 0x5c57a0)
NFS4_AT(DAT_005c57a4, 0x5c57a4)
NFS4_AT(g_nc_scale, 0x5c57c0)
NFS4_AT(DAT_005c57c4, 0x5c57c4)
NFS4_AT(DAT_005c57e0, 0x5c57e0)
NFS4_AT(DAT_005c57e4, 0x5c57e4)
NFS4_AT(g_ptr_queue_send, 0x5c5814)
NFS4_AT(DAT_005c5824, 0x5c5824)
NFS4_AT(g_wsa_refs, 0x5c5828)
NFS4_AT(DAT_005c582c, 0x5c582c)
NFS4_AT(DAT_005c5844, 0x5c5844)
NFS4_AT(DAT_005c5890, 0x5c5890)
NFS4_AT(DAT_005c5894, 0x5c5894)
NFS4_AT(g_tcp_result, 0x5c58f0)
NFS4_AT(g_tcp_registered, 0x5c58f4)
NFS4_AT(g_vid_counter, 0x5c596c)
NFS4_AT(g_lock_flag, 0x5c5970)
NFS4_AT(g_mode2_handler, 0x5c5974)
NFS4_AT(g_exit_if_running, 0x5c5978)
NFS4_AT(g_th_curtex, 0x5c597c)
NFS4_AT(g_th_fmtcode, 0x5c5980)
NFS4_AT(g_th_fmtbits, 0x5c59a4)
NFS4_AT(g_th_vramtab, 0x5c59c8)
NFS4_AT(g_th_textab, 0x5c59f0)
NFS4_AT(DAT_005c59f4, 0x5c59f4)
NFS4_AT(DAT_005c5a18, 0x5c5a18)
NFS4_AT(DAT_005c5a1c, 0x5c5a1c)
NFS4_AT(g_req_status, 0x5c5a20)
NFS4_AT(g_req_error, 0x5c5a24)
NFS4_AT(DAT_005c5a28, 0x5c5a28)
NFS4_AT(g_state_init, 0x5c5d28)
NFS4_AT(DAT_005c5d2c, 0x5c5d2c)
NFS4_AT(g_aio_quit, 0x5c5dac)
NFS4_AT(g_tail_size, 0x5c5db0)
NFS4_AT(g_strict, 0x5c5db4)
NFS4_AT(g_sqrt_mul, 0x5c5db8)
NFS4_AT(g_sqrt_add, 0x5c5e3c)
NFS4_AT(DAT_005c5ec0, 0x5c5ec0)
NFS4_AT(g_sel_dev, 0x5c5ecc)
NFS4_AT(g_conn_event, 0x5c5ed0)
NFS4_AT(g_rx_callback, 0x5c5ed4)
NFS4_AT(DAT_005c5ed8, 0x5c5ed8)
NFS4_AT(g_serial_ops_table, 0x5c5ef8)
NFS4_AT(g_span_hook_ok, 0x5c5f18)
NFS4_AT(DAT_005c5f1c, 0x5c5f1c)
NFS4_AT(g_span_hook, 0x5c5f34)
NFS4_AT(g_yuv_counter, 0x5c5f40)
NFS4_AT(g_yuv_prev, 0x5c5f44)
NFS4_AT(DAT_005c5f50, 0x5c5f50)
NFS4_AT(DAT_005c5f54, 0x5c5f54)
NFS4_AT(DAT_005c5f9c, 0x5c5f9c)
NFS4_AT(DAT_005c5fd0, 0x5c5fd0)
NFS4_AT(DAT_005c5fd8, 0x5c5fd8)
NFS4_AT(DAT_005c61c8, 0x5c61c8)
NFS4_AT(DAT_005c61f8, 0x5c61f8)
NFS4_AT(DAT_005c61fc, 0x5c61fc)
NFS4_AT(g_voice_generation, 0x5c6204)
NFS4_AT(g_callback_done, 0x5c6208)
NFS4_AT(g_callback_event, 0x5c6210)
NFS4_AT(g_load_hook, 0x5c6214)
NFS4_AT(g_voice_serial, 0x5c6218)
NFS4_AT(DAT_005c6220, 0x5c6220)
NFS4_AT(DAT_005c6224, 0x5c6224)
NFS4_AT(DAT_005c6228, 0x5c6228)
NFS4_AT(DAT_005c622c, 0x5c622c)
NFS4_AT(DAT_005c6230, 0x5c6230)
NFS4_AT(DAT_005c6234, 0x5c6234)
NFS4_AT(g_fio_cs, 0x5c623c)
NFS4_AT(g_fio_nslots, 0x5c6240)
NFS4_AT(g_fio_tab, 0x5c6244)
NFS4_AT(DAT_005c6248, 0x5c6248)
NFS4_AT(g_ratio_frac_up, 0x5c634c)
NFS4_AT(g_ratio_frac_down, 0x5c644c)
NFS4_AT(g_mixer_mono_vol_scale, 0x5c6450)
NFS4_AT(g_atan_tbl, 0x5c6454)
NFS4_AT(g_hook_shutdown, 0x5c685c)
NFS4_AT(g_hook_set_mode, 0x5c6860)
NFS4_AT(g_hook_update, 0x5c6864)
NFS4_AT(g_hook_5c6868, 0x5c6868)
NFS4_AT(g_hook_5c686c, 0x5c686c)
NFS4_AT(g_sin_tbl, 0x5c6884)
NFS4_AT(g_rowtbl_pool_size, 0x5c6cf4)
NFS4_AT(g_rowtbl_pool, 0x5c6cf8)
NFS4_AT(g_bpp_tbl, 0x5c6cfc)
NFS4_AT(DAT_005c6d80, 0x5c6d80)
NFS4_AT(DAT_005c6d88, 0x5c6d88)
NFS4_AT(g_conv_tbl_alpha, 0x5c6d8c)
NFS4_AT(g_conv_tbl_plain, 0x5c6e8c)
NFS4_AT(g_compat_tbl, 0x5c6f8c)
NFS4_AT(DAT_005c70a0, 0x5c70a0)
NFS4_AT(g_fd_mode, 0x5c70b4)
NFS4_AT(g_fd_flag, 0x5c70b8)
NFS4_AT(DAT_005c70c4, 0x5c70c4)
NFS4_AT(g_fd_color, 0x5c70cc)
NFS4_AT(g_fd_pal16, 0x5c70d4)
NFS4_AT(g_fd_ramp, 0x5c712c)
NFS4_AT(g_fd_rampsize, 0x5c7130)
NFS4_AT(g_fd_blitfn, 0x5c7134)
NFS4_AT(g_fd_clr1, 0x5c7138)
NFS4_AT(g_fd_clr2, 0x5c713c)
NFS4_AT(g_fd_havepal, 0x5c7150)
NFS4_AT(g_page_size, 0x5c7158)
NFS4_AT(g_mad_dststride, 0x5c7160)
NFS4_AT(g_mad_dst, 0x5c7164)
NFS4_AT(g_mad_t68, 0x5c7168)
NFS4_AT(g_mad_t6c, 0x5c716c)
NFS4_AT(g_mad_t70, 0x5c7170)
NFS4_AT(g_mad_t74, 0x5c7174)
NFS4_AT(g_idct_mul, 0x5c7178)
NFS4_AT(g_idct_c1, 0x5c717c)
NFS4_AT(g_idct_c2, 0x5c7180)
NFS4_AT(g_idct_c3, 0x5c7184)
NFS4_AT(g_idct_magic, 0x5c7188)
NFS4_AT(g_idct_tmp, 0x5c718c)
NFS4_AT(g_idct_coef, 0x5c72ac)
NFS4_AT(g_mad_scale, 0x5c73ac)
NFS4_AT(g_mad_zigzag, 0x5c74ac)
NFS4_AT(g_sess_seq, 0x5c7638)
NFS4_AT(g_sess_deadline, 0x5c763c)
NFS4_AT(g_sess_refs, 0x5c7640)
NFS4_AT(DAT_005c7644, 0x5c7644)
NFS4_AT(p_RasEnumConnectionsA, 0x5c7690)
NFS4_AT(p_RasGetProjectionInfoA, 0x5c7694)
NFS4_AT(DAT_005c7698, 0x5c7698)
NFS4_AT(crc16_table, 0x5c76a0)
NFS4_AT(g_poll_ticks, 0x5c78a0)
NFS4_AT(g_cmd_attn, 0x5c78a4)
NFS4_AT(DAT_005c78a8, 0x5c78a8)
NFS4_AT(g_echo_match, 0x5c7998)
NFS4_AT(g_last_msg, 0x5c799c)
NFS4_AT(g_result_count, 0x5c79a0)
NFS4_AT(g_result_alt_used, 0x5c79a4)
NFS4_AT(g_port_count, 0x5c79a8)
NFS4_AT(g_wake_event, 0x5c79ac)
NFS4_AT(g_serial_cs, 0x5c79b0)
NFS4_AT(g_baud_tbl, 0x5c79b4)
NFS4_AT(DAT_005c79f4, 0x5c79f4)
NFS4_AT(g_serial_prov_a, 0x5c79f8)
NFS4_AT(DAT_005c7a10, 0x5c7a10)
NFS4_AT(g_serial_prov_b, 0x5c7a14)
NFS4_AT(DAT_005c7ae8, 0x5c7ae8)
NFS4_AT(DAT_005c7af0, 0x5c7af0)
NFS4_AT(g_mix_f32_vol_scale, 0x5c7b00)
NFS4_AT(g_mix_nn32_last, 0x5c7b10)
NFS4_AT(g_mix_nn64_esp_save, 0x5c7b20)
NFS4_AT(g_mix_nn64_last_a, 0x5c7b24)
NFS4_AT(g_mix_nn64_last_b, 0x5c7b28)
NFS4_AT(DAT_005c7b30, 0x5c7b30)
NFS4_AT(DAT_005c7b40, 0x5c7b40)
NFS4_AT(g_adpcm_coef_a, 0x5c7b50)
NFS4_AT(g_adpcm_coef_b, 0x5c7b60)
NFS4_AT(DAT_005c7b74, 0x5c7b74)
NFS4_AT(DAT_005c7b7c, 0x5c7b7c)
NFS4_AT(g_dl_gain, 0x5c7b80)
NFS4_AT(DAT_005c7b84, 0x5c7b84)
NFS4_AT(DAT_005c7b8c, 0x5c7b8c)
NFS4_AT(g_dl_gain_inv, 0x5c7b90)
NFS4_AT(DAT_005c7b94, 0x5c7b94)
NFS4_AT(DAT_005c7b9c, 0x5c7b9c)
NFS4_AT(DAT_005c7ba0, 0x5c7ba0)
NFS4_AT(DAT_005c7ba4, 0x5c7ba4)
NFS4_AT(DAT_005c7ba8, 0x5c7ba8)
NFS4_AT(DAT_005c7bac, 0x5c7bac)
NFS4_AT(g_pal_idx_tbl, 0x5c7bb0)
NFS4_AT(DAT_005c8e54, 0x5c8e54)
NFS4_AT(DAT_005c8e58, 0x5c8e58)
NFS4_AT(g_thrash_running, 0x5c8e78)
NFS4_AT(g_exit_registered, 0x5c8e79)
NFS4_AT(g_locked_surf, 0x5c8e7c)
NFS4_AT(DAT_005c8e80, 0x5c8e80)
NFS4_AT(DAT_005c8e84, 0x5c8e84)
NFS4_AT(DAT_005c8ef8, 0x5c8ef8)
NFS4_AT(g_rs_f32s_one, 0x5c8f00)
NFS4_AT(g_rs_f32s_frac_scale, 0x5c8f04)
NFS4_AT(g_rs_f32s_frac, 0x5c8f08)
NFS4_AT(DAT_005c8f0a, 0x5c8f0a)
NFS4_AT(g_rs_f32m_one, 0x5c8f10)
NFS4_AT(g_rs_f32m_frac_scale, 0x5c8f14)
NFS4_AT(g_rs_f32m_frac, 0x5c8f18)
NFS4_AT(DAT_005c8f1a, 0x5c8f1a)
NFS4_AT(g_adpcm_refill, 0x5c8f8c)
NFS4_AT(g_bit_mask, 0x5c8f90)
NFS4_AT(g_coef_tbl_a, 0x5c8fb4)
NFS4_AT(g_coef_tbl_b, 0x5c8ff4)
NFS4_AT(g_code_next, 0x5c90b4)
NFS4_AT(g_code_row, 0x5c92b4)
NFS4_AT(DAT_005c95b0, 0x5c95b0)
NFS4_AT(DAT_005c95c0, 0x5c95c0)
NFS4_AT(DAT_005c9690, 0x5c9690)
NFS4_AT(DAT_005c96a0, 0x5c96a0)
NFS4_AT(DAT_005c96e0, 0x5c96e0)
NFS4_AT(s_tapi32_dll, 0x5c9740)
NFS4_AT(DAT_005c974c, 0x5c974c)
NFS4_AT(s_tapi_lineAnswer, 0x5c97b8)
NFS4_AT(DAT_005c97c4, 0x5c97c4)
NFS4_AT(s_tapi_lineClose, 0x5c9800)
NFS4_AT(s_tapi_lineDeallocateCall, 0x5c98d0)
NFS4_AT(s_tapi_lineDrop, 0x5c9930)
NFS4_AT(s_tapi_lineGetDevCaps, 0x5c9c3c)
NFS4_AT(s_tapi_lineGetDevConfig, 0x5c9c6c)
NFS4_AT(s_tapi_lineGetID, 0x5c9ce4)
NFS4_AT(s_tapi_lineGetLineDevStatus, 0x5c9d08)
NFS4_AT(s_tapi_lineInitialize, 0x5c9e7c)
NFS4_AT(DAT_005c9e8c, 0x5c9e8c)
NFS4_AT(s_tapi_lineMakeCall, 0x5c9eb4)
NFS4_AT(s_tapi_lineNegotiateAPIVersion, 0x5c9f20)
NFS4_AT(s_tapi_lineOpen, 0x5c9f50)
NFS4_AT(s_tapi_lineSetDevConfig, 0x5ca210)
NFS4_AT(DAT_005ca224, 0x5ca224)
NFS4_AT(s_tapi_lineSetStatusMessages, 0x5ca29c)
NFS4_AT(s_tapi_lineShutdown, 0x5ca37c)
NFS4_AT(s_tapi_lineTranslateAddress, 0x5ca39c)
NFS4_AT(DAT_005ca890, 0x5ca890)
NFS4_AT(DAT_005ca8a0, 0x5ca8a0)
NFS4_AT(DAT_005ca8c0, 0x5ca8c0)
NFS4_AT(DAT_005ca8ca, 0x5ca8ca)
NFS4_AT(DAT_005ca8d4, 0x5ca8d4)
NFS4_AT(DAT_005ca8d8, 0x5ca8d8)
NFS4_AT(DAT_005ca8dc, 0x5ca8dc)
NFS4_AT(DAT_005ca8e6, 0x5ca8e6)
NFS4_AT(DAT_005ca8f0, 0x5ca8f0)
NFS4_AT(DAT_005ca8fa, 0x5ca8fa)
NFS4_AT(DAT_005ca904, 0x5ca904)
NFS4_AT(DAT_005ca90e, 0x5ca90e)
NFS4_AT(DAT_005ca918, 0x5ca918)
NFS4_AT(DAT_005caa44, 0x5caa44)
NFS4_AT(g_tapi_module, 0x5cab44)
NFS4_AT(DAT_005cab4c, 0x5cab4c)
NFS4_AT(g_tapi_pfn_lineAnswer, 0x5cab64)
NFS4_AT(DAT_005cab68, 0x5cab68)
NFS4_AT(g_tapi_pfn_lineClose, 0x5cab74)
NFS4_AT(g_tapi_pfn_lineDeallocateCall, 0x5cab9c)
NFS4_AT(g_tapi_pfn_lineDrop, 0x5cabb4)
NFS4_AT(g_tapi_pfn_lineGetDevCaps, 0x5cac50)
NFS4_AT(g_tapi_pfn_lineGetDevConfig, 0x5cac5c)
NFS4_AT(g_tapi_pfn_lineGetID, 0x5cac78)
NFS4_AT(g_tapi_pfn_lineGetLineDevStatus, 0x5cac84)
NFS4_AT(g_tapi_pfn_lineInitialize, 0x5cacd0)
NFS4_AT(DAT_005cacd4, 0x5cacd4)
NFS4_AT(g_tapi_pfn_lineMakeCall, 0x5cacdc)
NFS4_AT(g_tapi_pfn_lineNegotiateAPIVersion, 0x5cacf4)
NFS4_AT(g_tapi_pfn_lineOpen, 0x5cacfc)
NFS4_AT(g_tapi_pfn_lineSetDevConfig, 0x5cad8c)
NFS4_AT(DAT_005cad90, 0x5cad90)
NFS4_AT(g_tapi_pfn_lineSetStatusMessages, 0x5cada8)
NFS4_AT(g_tapi_pfn_lineShutdown, 0x5cadd4)
NFS4_AT(g_tapi_pfn_lineTranslateAddress, 0x5caddc)
NFS4_AT(DAT_005cb010, 0x5cb010)
NFS4_AT(g_fatal_file, 0x5cb410)
NFS4_AT(DAT_005cb414, 0x5cb414)
NFS4_AT(DAT_005cb418, 0x5cb418)
NFS4_AT(DAT_005cb41c, 0x5cb41c)
NFS4_AT(DAT_005cb420, 0x5cb420)
NFS4_AT(DAT_005cb424, 0x5cb424)
NFS4_AT(DAT_005cb428, 0x5cb428)
NFS4_AT(g_saved_orders, 0x5cb4c8)
NFS4_AT(g_prio_masks, 0x5cb568)
NFS4_AT(DAT_005cb588, 0x5cb588)
NFS4_AT(DAT_005cbc08, 0x5cbc08)
NFS4_AT(DAT_005cbc0c, 0x5cbc0c)
NFS4_AT(DAT_005cbc14, 0x5cbc14)
NFS4_AT(DAT_005cbc30, 0x5cbc30)
NFS4_AT(DAT_005cbc34, 0x5cbc34)
NFS4_AT(DAT_005cbc38, 0x5cbc38)
NFS4_AT(DAT_005cbc3c, 0x5cbc3c)
NFS4_AT(DAT_005cbc40, 0x5cbc40)
NFS4_AT(DAT_005cbc44, 0x5cbc44)
NFS4_AT(DAT_005cbc50, 0x5cbc50)
NFS4_AT(DAT_005cbc54, 0x5cbc54)
NFS4_AT(DAT_005cbc58, 0x5cbc58)
NFS4_AT(g_event_bit, 0x5cbc5c)
NFS4_AT(DAT_005cbc94, 0x5cbc94)
NFS4_AT(DAT_005cbc98, 0x5cbc98)
NFS4_AT(DAT_005cbc9c, 0x5cbc9c)
NFS4_AT(DAT_005cbca0, 0x5cbca0)
NFS4_AT(DAT_005cbca4, 0x5cbca4)
NFS4_AT(DAT_005cbca8, 0x5cbca8)
NFS4_AT(DAT_005cbcbc, 0x5cbcbc)
NFS4_AT(DAT_005cbcc8, 0x5cbcc8)
NFS4_AT(DAT_005cbccc, 0x5cbccc)
NFS4_AT(g_heli_event_bit, 0x5cbcd4)
NFS4_AT(g_racer_event_bit, 0x5cbd00)
NFS4_AT(DAT_005cbd0c, 0x5cbd0c)
NFS4_AT(DAT_005cbd14, 0x5cbd14)
NFS4_AT(DAT_005cbd1c, 0x5cbd1c)
NFS4_AT(g_owners, 0x5cbd4c)
NFS4_AT(g_ai_car_params, 0x5cc58c)
NFS4_AT(DAT_005cc590, 0x5cc590)
NFS4_AT(g_pool_a_nodes, 0x5cc70c)
NFS4_AT(g_pool_a_head, 0x5cc88c)
NFS4_AT(g_pool_b_nodes, 0x5cc890)
NFS4_AT(g_pool_b_head, 0x5cca10)
NFS4_AT(g_leader, 0x5cca14)
NFS4_AT(DAT_005cca18, 0x5cca18)
NFS4_AT(DAT_005cca1c, 0x5cca1c)
NFS4_AT(g_focus_cop, 0x5cca20)
NFS4_AT(g_focus_timer, 0x5cca28)
NFS4_AT(g_slot_pos0, 0x5cca30)
NFS4_AT(g_aicar_traffic_removed_count, 0x5cca3c)
NFS4_AT(ai_dt, 0x5cca40)
NFS4_AT(ai_substeps, 0x5cca44)
NFS4_AT(DAT_005cca48, 0x5cca48)
NFS4_AT(DAT_005cca4c, 0x5cca4c)
NFS4_AT(DAT_005cca50, 0x5cca50)
NFS4_AT(DAT_005cca54, 0x5cca54)
NFS4_AT(DAT_005cca58, 0x5cca58)
NFS4_AT(DAT_005cca5c, 0x5cca5c)
NFS4_AT(DAT_005cca60, 0x5cca60)
NFS4_AT(DAT_005cca64, 0x5cca64)
NFS4_AT(DAT_005cca68, 0x5cca68)
NFS4_AT(DAT_005cca6c, 0x5cca6c)
NFS4_AT(DAT_005cca70, 0x5cca70)
NFS4_AT(DAT_005cca74, 0x5cca74)
NFS4_AT(DAT_005cca7c, 0x5cca7c)
NFS4_AT(DAT_005cca80, 0x5cca80)
NFS4_AT(DAT_005cca84, 0x5cca84)
NFS4_AT(DAT_005cca88, 0x5cca88)
NFS4_AT(DAT_005cca8c, 0x5cca8c)
NFS4_AT(DAT_005cca90, 0x5cca90)
NFS4_AT(DAT_005cca94, 0x5cca94)
NFS4_AT(DAT_005cca9c, 0x5cca9c)
NFS4_AT(DAT_005ccaa0, 0x5ccaa0)
NFS4_AT(DAT_005ccaa8, 0x5ccaa8)
NFS4_AT(DAT_005ccaac, 0x5ccaac)
NFS4_AT(DAT_005ccab0, 0x5ccab0)
NFS4_AT(DAT_005ccab4, 0x5ccab4)
NFS4_AT(DAT_005ccab8, 0x5ccab8)
NFS4_AT(DAT_005ccabc, 0x5ccabc)
NFS4_AT(DAT_005ccac0, 0x5ccac0)
NFS4_AT(DAT_005ccac8, 0x5ccac8)
NFS4_AT(DAT_005ccacc, 0x5ccacc)
NFS4_AT(DAT_005ccad4, 0x5ccad4)
NFS4_AT(DAT_005ccad8, 0x5ccad8)
NFS4_AT(DAT_005ccadc, 0x5ccadc)
NFS4_AT(DAT_005ccae0, 0x5ccae0)
NFS4_AT(DAT_005ccae4, 0x5ccae4)
NFS4_AT(DAT_005ccae8, 0x5ccae8)
NFS4_AT(DAT_005ccaec, 0x5ccaec)
NFS4_AT(DAT_005ccaf4, 0x5ccaf4)
NFS4_AT(DAT_005ccaf8, 0x5ccaf8)
NFS4_AT(DAT_005ccb00, 0x5ccb00)
NFS4_AT(DAT_005ccb04, 0x5ccb04)
NFS4_AT(DAT_005ccb08, 0x5ccb08)
NFS4_AT(DAT_005ccb0c, 0x5ccb0c)
NFS4_AT(DAT_005ccb10, 0x5ccb10)
NFS4_AT(DAT_005ccb14, 0x5ccb14)
NFS4_AT(DAT_005ccb18, 0x5ccb18)
NFS4_AT(DAT_005ccb20, 0x5ccb20)
NFS4_AT(DAT_005ccb24, 0x5ccb24)
NFS4_AT(DAT_005ccb28, 0x5ccb28)
NFS4_AT(ai_heading_cur, 0x5ccb2c)
NFS4_AT(ai_heading_err, 0x5ccb30)
NFS4_AT(ai_heading_want, 0x5ccb34)
NFS4_AT(ai_damp, 0x5ccb38)
NFS4_AT(ai_force, 0x5ccb3c)
NFS4_AT(DAT_005ccb40, 0x5ccb40)
NFS4_AT(DAT_005ccb44, 0x5ccb44)
NFS4_AT(DAT_005ccb48, 0x5ccb48)
NFS4_AT(g_behind_count, 0x5ccb4c)
NFS4_AT(g_ahead_count, 0x5ccb4e)
NFS4_AT(g_behind_list, 0x5ccb50)
NFS4_AT(g_ahead_list, 0x5ccb70)
NFS4_AT(g_cop_dist_min, 0x5ccb90)
NFS4_AT(DAT_005ccb94, 0x5ccb94)
NFS4_AT(DAT_005ccb98, 0x5ccb98)
NFS4_AT(g_ar_voice, 0x5ccdd8)
NFS4_AT(DAT_005ccdf8, 0x5ccdf8)
NFS4_AT(DAT_005ccdfc, 0x5ccdfc)
NFS4_AT(g_ar_lastloc, 0x5cce00)
NFS4_AT(DAT_005cce20, 0x5cce20)
NFS4_AT(DAT_005cce22, 0x5cce22)
NFS4_AT(DAT_005cce24, 0x5cce24)
NFS4_AT(g_prev_sync_state, 0x5cce28)
NFS4_AT(g_aicar_lane_car_ahead, 0x5cce2c)
NFS4_AT(g_ahead_mid, 0x5cce30)
NFS4_AT(g_aicar_lane_dist_ahead, 0x5cce38)
NFS4_AT(g_ahead_mid_dist, 0x5cce3c)
NFS4_AT(g_aicar_lane_car_behind, 0x5cce44)
NFS4_AT(g_blocker_car, 0x5cce48)
NFS4_AT(DAT_005cce4c, 0x5cce4c)
NFS4_AT(g_aicar_lane_dist_behind, 0x5cce50)
NFS4_AT(DAT_005cce54, 0x5cce54)
NFS4_AT(g_lane_ahead_flag, 0x5cce5c)
NFS4_AT(g_lane_behind_flag, 0x5cce62)
NFS4_AT(g_aicar_target_lane, 0x5cce68)
NFS4_AT(g_lane_shift, 0x5cce6c)
NFS4_AT(g_behind_is_cop, 0x5cce70)
NFS4_AT(g_aicar_lane_score_rows, 0x5cce74)
NFS4_AT(g_lane_pen_c, 0x5cce80)
NFS4_AT(DAT_005cce88, 0x5cce88)
NFS4_AT(DAT_005cce8c, 0x5cce8c)
NFS4_AT(DAT_005cce94, 0x5cce94)
NFS4_AT(g_score_edge, 0x5cce98)
NFS4_AT(DAT_005cce9c, 0x5cce9c)
NFS4_AT(DAT_005ccea0, 0x5ccea0)
NFS4_AT(g_score_blocked, 0x5ccea4)
NFS4_AT(g_score_hazard, 0x5cceb0)
NFS4_AT(g_score_obstacle, 0x5ccebc)
NFS4_AT(g_score_speed_opp, 0x5ccec8)
NFS4_AT(g_score_speed_same, 0x5cced4)
NFS4_AT(g_lane_pen_ee0, 0x5ccee0)
NFS4_AT(g_lane_pen_eec, 0x5cceec)
NFS4_AT(g_lane_pen_b, 0x5ccef8)
NFS4_AT(g_blk_left, 0x5ccf04)
NFS4_AT(g_blk_mid, 0x5ccf08)
NFS4_AT(g_blk_right, 0x5ccf0c)
NFS4_AT(g_lane_pen_f10, 0x5ccf10)
NFS4_AT(g_vote_b, 0x5ccf1c)
NFS4_AT(DAT_005ccf28, 0x5ccf28)
NFS4_AT(g_aicar_flag_tracks_7_9, 0x5ccf34)
NFS4_AT(g_cop_cmp_speed, 0x5ccf38)
NFS4_AT(g_aicar_speedfile_disabled, 0x5ccf3c)
NFS4_AT(g_aicar_track_param_a, 0x5ccf40)
NFS4_AT(g_aicar_track_param_b, 0x5ccf44)
NFS4_AT(g_aicar_difficulty_scale, 0x5ccf48)
NFS4_AT(g_aicar_start_segment, 0x5ccf4c)
NFS4_AT(g_aicar_recip_table, 0x5ccf50)
NFS4_AT(g_aicar_speedfile_speed, 0x5cd090)
NFS4_AT(g_aicar_speedfile_lane, 0x5cd094)
NFS4_AT(g_aicar_speedfile_lateral, 0x5cd098)
NFS4_AT(g_aicar_section_table, 0x5cd09c)
NFS4_AT(g_anim_files, 0x5cd0a0)
NFS4_AT(g_anim_inst, 0x5cd0bc)
NFS4_AT(g_audio_rnd_tab, 0x5ce8c0)
NFS4_AT(g_audio_rnd_left, 0x5cea4c)
NFS4_AT(g_audio_rnd_ntracks, 0x5cea50)
NFS4_AT(g_audio_cd_poll_last, 0x5cea54)
NFS4_AT(g_audio_cd_open, 0x5cea5c)
NFS4_AT(g_audio_cd_door_open, 0x5cea60)
NFS4_AT(g_audio_cd_nodrive, 0x5cea64)
NFS4_AT(g_audio_cd_flag68, 0x5cea68)
NFS4_AT(g_audio_cd_flag6c, 0x5cea6c)
NFS4_AT(g_audio_music_src, 0x5cea70)
NFS4_AT(g_audio_3d_flag, 0x5cea74)
NFS4_AT(g_audio_cd_ntracks, 0x5cea78)
NFS4_AT(g_audio_stream_buf, 0x5cea7c)
NFS4_AT(g_audio_stream_info, 0x5cea80)
NFS4_AT(g_audio_stream_name, 0x5cea90)
NFS4_AT(g_audio_stream, 0x5ceb90)
NFS4_AT(g_audio_cd_tick_cnt, 0x5ceb94)
NFS4_AT(g_audio_menu_str, 0x5ceb98)
NFS4_AT(DAT_005cebb0, 0x5cebb0)
NFS4_AT(DAT_005cebb4, 0x5cebb4)
NFS4_AT(DAT_005cebb8s, 0x5cebb8)
NFS4_AT(DAT_005cebbc_i, 0x5cebbc)
NFS4_AT(g_amb, 0x5cebc0)
NFS4_AT(DAT_005ceca0, 0x5ceca0)
NFS4_AT(rs_ann_a, 0x5cecc0)
NFS4_AT(rs_ann_b, 0x5cecc8)
NFS4_AT(rs_ann_c, 0x5cecd0)
NFS4_AT(zl_cnt, 0x5cecd8)
NFS4_AT(zl_tgt, 0x5cecf8)
NFS4_AT(DAT_005ced18, 0x5ced18)
NFS4_AT(DAT_005ced1c, 0x5ced1c)
NFS4_AT(DAT_005ced20, 0x5ced20)
NFS4_AT(DAT_005ced30, 0x5ced30)
NFS4_AT(g_airpm, 0x5ced48)
NFS4_AT(DAT_005ced4c, 0x5ced4c)
NFS4_AT(DAT_005ced9c, 0x5ced9c)
NFS4_AT(DAT_005cedf0, 0x5cedf0)
NFS4_AT(DAT_005cee04, 0x5cee04)
NFS4_AT(DAT_005cee08, 0x5cee08)
NFS4_AT(DAT_005cee58, 0x5cee58)
NFS4_AT(g_racesnd_listener, 0x5cef24)
NFS4_AT(DAT_005cef84, 0x5cef84)
NFS4_AT(DAT_005cef90, 0x5cef90)
NFS4_AT(g_racesnd_voice_state, 0x5cef98)
NFS4_AT(DAT_005cefc0, 0x5cefc0)
NFS4_AT(pb_bridge_pitch, 0x5cefd0)
NFS4_AT(pb_scrape_counter, 0x5cefd4)
NFS4_AT(pb_last_speed, 0x5cefd8)
NFS4_AT(pc_paused, 0x5cefdc)
NFS4_AT(pb_engine_vol0, 0x5cefe0)
NFS4_AT(pb_engine_vol1, 0x5cefe4)
NFS4_AT(rs_engine_id_c, 0x5cefe8)
NFS4_AT(pc_bank_gain, 0x5cefec)
NFS4_AT(rs_ann_lap, 0x5ceff8)
NFS4_AT(rs_ann_gap, 0x5cf000)
NFS4_AT(rs_ann_time, 0x5cf020)
NFS4_AT(pb_throttle_smooth, 0x5cf040)
NFS4_AT(DAT_005cf060, 0x5cf060)
NFS4_AT(rs_slot_flag_cf087, 0x5cf087)
NFS4_AT(rs_ann_interval, 0x5cf088)
NFS4_AT(pc_cur_layer, 0x5cf08c)
NFS4_AT(pc_play_count, 0x5cf090)
NFS4_AT(pb_layers_on, 0x5cf094)
NFS4_AT(g_racesnd_bank_table, 0x5cf098)
NFS4_AT(DAT_005cf0a0, 0x5cf0a0)
NFS4_AT(DAT_005cf0a4, 0x5cf0a4)
NFS4_AT(DAT_005cf0ac, 0x5cf0ac)
NFS4_AT(pb_engine_bank, 0x5cf0b0)
NFS4_AT(DAT_005cf0b8, 0x5cf0b8)
NFS4_AT(pc_bank_ambient, 0x5cf0bc)
NFS4_AT(DAT_005cf0c8, 0x5cf0c8)
NFS4_AT(g_siren_bank, 0x5cf0d4)
NFS4_AT(g_sfx_bank, 0x5cf0e0)
NFS4_AT(rs_ann_bank, 0x5cf0ec)
NFS4_AT(DAT_005cf0f8, 0x5cf0f8)
NFS4_AT(DAT_005cf110, 0x5cf110)
NFS4_AT(DAT_005cf140, 0x5cf140)
NFS4_AT(DAT_005cf1d0, 0x5cf1d0)
NFS4_AT(DAT_005cf1dc, 0x5cf1dc)
NFS4_AT(DAT_005cf1e8, 0x5cf1e8)
NFS4_AT(g_racesnd_voice_slots, 0x5cf1f4)
NFS4_AT(DAT_005cf1f8, 0x5cf1f8)
NFS4_AT(pb_loop_voice0, 0x5cf254)
NFS4_AT(DAT_005cf258, 0x5cf258)
NFS4_AT(pb_loop_voice1, 0x5cf25c)
NFS4_AT(DAT_005cf260, 0x5cf260)
NFS4_AT(g_voice4, 0x5cf274)
NFS4_AT(g_voice5, 0x5cf27c)
NFS4_AT(g_voice_n, 0x5cf2cc)
NFS4_AT(g_beep_handle, 0x5cf32c)
NFS4_AT(g_beep_count, 0x5cf334)
NFS4_AT(g_beep_target, 0x5cf33c)
NFS4_AT(g_siren_active, 0x5cf348)
NFS4_AT(g_siren_phase, 0x5cf360)
NFS4_AT(g_siren_ticks, 0x5cf378)
NFS4_AT(g_audioeng_state, 0x5cf390)
NFS4_AT(ae_tables, 0x5cf398)
NFS4_AT(g_flare_mrc, 0x5cf3a8)
NFS4_AT(g_flare_art, 0x5cf3ac)
NFS4_AT(g_dyn_bodies, 0x5cf3b0)
NFS4_AT(DAT_005cf58c, 0x5cf58c)
NFS4_AT(DAT_005d4b90, 0x5d4b90)
NFS4_AT(g_dyn_count, 0x5e05b0)
NFS4_AT(g_sector_base, 0x5e05b4)
NFS4_AT(DAT_005e05e0, 0x5e05e0)
NFS4_AT(DAT_005e060c, 0x5e060c)
NFS4_AT(DAT_005e0624, 0x5e0624)
NFS4_AT(DAT_005e0628, 0x5e0628)
NFS4_AT(g_skid_first_pos, 0x5e062c)
NFS4_AT(g_skid_cells, 0x5e0668)
NFS4_AT(DAT_005e0b18, 0x5e0b18)
NFS4_AT(DAT_005e0b20, 0x5e0b20)
NFS4_AT(DAT_005e0b28, 0x5e0b28)
NFS4_AT(DAT_005e0b30, 0x5e0b30)
NFS4_AT(DAT_005e0b38, 0x5e0b38)
NFS4_AT(DAT_005e0b54, 0x5e0b54)
NFS4_AT(DAT_005e0b5c, 0x5e0b5c)
NFS4_AT(DAT_005e0b60, 0x5e0b60)
NFS4_AT(DAT_005e0b64, 0x5e0b64)
NFS4_AT(DAT_005e0b68, 0x5e0b68)
NFS4_AT(DAT_005e0b6c, 0x5e0b6c)
NFS4_AT(DAT_005e0b70, 0x5e0b70)
NFS4_AT(DAT_005e0b74, 0x5e0b74)
NFS4_AT(DAT_005e0b78, 0x5e0b78)
NFS4_AT(DAT_006300a8, 0x6300a8)
NFS4_AT(g_obj_tbl_count, 0x64f194)
NFS4_AT(g_obj_tbl_entries, 0x64f198)
NFS4_AT(g_prop_tbl_count, 0x64f19c)
NFS4_AT(g_prop_tbl_entries, 0x64f1a0)
NFS4_AT(g_track_nodes, 0x64f1a4)
NFS4_AT(g_moving_objs, 0x64f1a8)
NFS4_AT(g_load_cursor, 0x64f1ac)
NFS4_AT(g_track_blob, 0x64f1b0)
NFS4_AT(g_quad_tex, 0x64f1b4)
NFS4_AT(DAT_0064f1c0, 0x64f1c0)
NFS4_AT(DAT_0064f2c0, 0x64f2c0)
NFS4_AT(DAT_0064f3c0, 0x64f3c0)
NFS4_AT(g_anim_slots, 0x64f3c8)
NFS4_AT(g_qfs0, 0x64f9c8)
NFS4_AT(g_tex_table, 0x64f9d0)
NFS4_AT(DAT_0064f9d8, 0x64f9d8)
NFS4_AT(g_world_flag, 0x655a48)
NFS4_AT(g_view_magic, 0x655a4c)
NFS4_AT(DAT_00655a50, 0x655a50)
NFS4_AT(DAT_00655a54, 0x655a54)
NFS4_AT(DAT_00655a78, 0x655a78)
NFS4_AT(DAT_00655a88, 0x655a88)
NFS4_AT(DAT_00655a8c, 0x655a8c)
NFS4_AT(DAT_00655ac8, 0x655ac8)
NFS4_AT(DAT_00655ad8, 0x655ad8)
NFS4_AT(DAT_00655adc, 0x655adc)
NFS4_AT(DAT_00655b94, 0x655b94)
NFS4_AT(g_max_sector, 0x655b9c)
NFS4_AT(g_proj_buf, 0x655ba0)
NFS4_AT(g_xform_buf, 0x659250)
NFS4_AT(DAT_0065a9c0, 0x65a9c0)
NFS4_AT(g_node_heights, 0x65a9cc)
NFS4_AT(g_track_node_count, 0x65a9d0)
NFS4_AT(g_cam_busy, 0x65a9d4)
NFS4_AT(DAT_0065a9d8, 0x65a9d8)
NFS4_AT(DAT_0065a9ec, 0x65a9ec)
NFS4_AT(DAT_0065a9f0, 0x65a9f0)
NFS4_AT(DAT_0065f810, 0x65f810)
NFS4_AT(g_cam_objs, 0x660df0)
NFS4_AT(DAT_00660e08, 0x660e08)
NFS4_AT(g_cam_e30, 0x660e30)
NFS4_AT(DAT_00660e40, 0x660e40)
NFS4_AT(DAT_00660e78, 0x660e78)
NFS4_AT(g_cam_e80, 0x660e80)
NFS4_AT(g_cam_e88, 0x660e88)
NFS4_AT(g_cam_e98, 0x660e98)
NFS4_AT(g_cam_ec8, 0x660ec8)
NFS4_AT(g_mode_next, 0x660ef0)
NFS4_AT(g_cam_dirty, 0x660f70)
NFS4_AT(DAT_00660f78, 0x660f78)
NFS4_AT(g_fly_cnt, 0x660f80)
NFS4_AT(DAT_00660f84, 0x660f84)
NFS4_AT(g_fly_node, 0x660f88)
NFS4_AT(DAT_00660f8c, 0x660f8c)
NFS4_AT(g_fly_seg, 0x660f90)
NFS4_AT(DAT_00660f94, 0x660f94)
NFS4_AT(DAT_00660f98, 0x660f98)
NFS4_AT(DAT_00660f9c, 0x660f9c)
NFS4_AT(DAT_00660fa0, 0x660fa0)
NFS4_AT(DAT_00660fa4, 0x660fa4)
NFS4_AT(DAT_00660fa8, 0x660fa8)
NFS4_AT(DAT_00660fac, 0x660fac)
NFS4_AT(DAT_00660fb0, 0x660fb0)
NFS4_AT(DAT_00660fb4, 0x660fb4)
NFS4_AT(DAT_00660fb8, 0x660fb8)
NFS4_AT(DAT_00660fbc, 0x660fbc)
NFS4_AT(DAT_0066183c, 0x66183c)
NFS4_AT(DAT_00661848, 0x661848)
NFS4_AT(DAT_0066189c, 0x66189c)
NFS4_AT(DAT_006618a8, 0x6618a8)
NFS4_AT(DAT_006618fc, 0x6618fc)
NFS4_AT(g_mode_iter, 0x66194c)
NFS4_AT(g_cam_active, 0x661950)
NFS4_AT(g_cam_obj_a, 0x661958)
NFS4_AT(DAT_00661960, 0x661960)
NFS4_AT(DAT_00661964, 0x661964)
NFS4_AT(g_look_dir, 0x661968)
NFS4_AT(g_dbg_flag, 0x661970)
NFS4_AT(g_dbg_val, 0x661974)
NFS4_AT(DAT_00661978, 0x661978)
NFS4_AT(g_flag_66197c, 0x66197c)
NFS4_AT(g_cfg_661980, 0x661980)
NFS4_AT(DAT_00661984, 0x661984)
NFS4_AT(DAT_00661988, 0x661988)
NFS4_AT(DAT_0066198c, 0x66198c)
NFS4_AT(DAT_006619dc, 0x6619dc)
NFS4_AT(DAT_00661a04, 0x661a04)
NFS4_AT(DAT_00661a08, 0x661a08)
NFS4_AT(DAT_00661a0c, 0x661a0c)
NFS4_AT(DAT_00661a10, 0x661a10)
NFS4_AT(DAT_00661a14, 0x661a14)
NFS4_AT(DAT_00661a18, 0x661a18)
NFS4_AT(DAT_00661a1c, 0x661a1c)
NFS4_AT(DAT_00661a20, 0x661a20)
NFS4_AT(DAT_00661a24, 0x661a24)
NFS4_AT(DAT_00661a28, 0x661a28)
NFS4_AT(DAT_00661a2c, 0x661a2c)
NFS4_AT(DAT_00661a30, 0x661a30)
NFS4_AT(DAT_00661a34, 0x661a34)
NFS4_AT(DAT_00661a38, 0x661a38)
NFS4_AT(DAT_00661a3c, 0x661a3c)
NFS4_AT(DAT_00661a40, 0x661a40)
NFS4_AT(DAT_00661a44, 0x661a44)
NFS4_AT(DAT_00661a48, 0x661a48)
NFS4_AT(DAT_00661a4c, 0x661a4c)
NFS4_AT(DAT_00661a50, 0x661a50)
NFS4_AT(DAT_00661a54, 0x661a54)
NFS4_AT(DAT_00661a5c, 0x661a5c)
NFS4_AT(g_all_car_count, 0x661a60)
NFS4_AT(g_661a64, 0x661a64)
NFS4_AT(g_cops_a, 0x661a68)
NFS4_AT(DAT_00661a6c, 0x661a6c)
NFS4_AT(g_ai_car_base, 0x661a70)
NFS4_AT(g_ai_racer_count, 0x661a74)
NFS4_AT(DAT_00661a78, 0x661a78)
NFS4_AT(g_num_cops, 0x661a7c)
NFS4_AT(g_racers_active, 0x661a80)
NFS4_AT(g_flag_661a84, 0x661a84)
NFS4_AT(g_car_ptrs_all, 0x661a88)
NFS4_AT(g_car_ptrs_racers, 0x661ac8)
NFS4_AT(g_car_ptrs_ai, 0x661b08)
NFS4_AT(DAT_00661b48, 0x661b48)
NFS4_AT(g_car_ptrs_setup_racers, 0x661b88)
NFS4_AT(g_car_ptrs_ai_racers, 0x661bc8)
NFS4_AT(g_car_ptrs_traffic, 0x661c08)
NFS4_AT(g_car_ptrs_cops, 0x661c48)
NFS4_AT(g_car_ptrs_racers_nontraffic, 0x661c88)
NFS4_AT(g_car_ptrs_cop_racers, 0x661cc8)
NFS4_AT(DAT_00661d08p, 0x661d08)
NFS4_AT(DAT_00661d0c, 0x661d0c)
NFS4_AT(DAT_00661d10p, 0x661d10)
NFS4_AT(DAT_00661d14, 0x661d14)
NFS4_AT(g_car_ptrs_all_b, 0x661d18)
NFS4_AT(g_car_ptrs_all_c, 0x661d58)
NFS4_AT(g_cars, 0x661d98)
NFS4_AT(g_carsetup_perf, 0x66cad8)
NFS4_AT(g_grid_slots, 0x671118)
NFS4_AT(g_start_pos, 0x671178)
NFS4_AT(DAT_00671184, 0x671184)
NFS4_AT(DAT_00671188, 0x671188)
NFS4_AT(DAT_0067118c, 0x67118c)
NFS4_AT(DAT_00671190, 0x671190)
NFS4_AT(DAT_00671194, 0x671194)
NFS4_AT(DAT_00671198, 0x671198)
NFS4_AT(DAT_0067119c, 0x67119c)
NFS4_AT(DAT_006711a0, 0x6711a0)
NFS4_AT(DAT_006711a4, 0x6711a4)
NFS4_AT(DAT_006711a8, 0x6711a8)
NFS4_AT(DAT_006711ac, 0x6711ac)
NFS4_AT(DAT_006711b0, 0x6711b0)
NFS4_AT(DAT_006711b4, 0x6711b4)
NFS4_AT(DAT_006711b8, 0x6711b8)
NFS4_AT(DAT_006711bc, 0x6711bc)
NFS4_AT(DAT_006711c0, 0x6711c0)
NFS4_AT(DAT_006711c4, 0x6711c4)
NFS4_AT(DAT_006711c8, 0x6711c8)
NFS4_AT(DAT_006711cc, 0x6711cc)
NFS4_AT(DAT_006711d0, 0x6711d0)
NFS4_AT(DAT_006711d4, 0x6711d4)
NFS4_AT(DAT_006711d8, 0x6711d8)
NFS4_AT(DAT_006711dc, 0x6711dc)
NFS4_AT(DAT_006711e0, 0x6711e0)
NFS4_AT(DAT_006711e4, 0x6711e4)
NFS4_AT(DAT_006711e8, 0x6711e8)
NFS4_AT(DAT_006711ec, 0x6711ec)
NFS4_AT(DAT_006711f0, 0x6711f0)
NFS4_AT(DAT_006711f4, 0x6711f4)
NFS4_AT(DAT_006723f4, 0x6723f4)
NFS4_AT(DAT_006753f4, 0x6753f4)
NFS4_AT(DAT_006756f4, 0x6756f4)
NFS4_AT(DAT_006759f4, 0x6759f4)
NFS4_AT(DAT_00675cf4, 0x675cf4)
NFS4_AT(g_lamp_color, 0x675ff4)
NFS4_AT(g_lamp_level, 0x676054)
NFS4_AT(g_cs_obj, 0x6760b4)
NFS4_AT(DAT_006760b8, 0x6760b8)
NFS4_AT(DAT_006760bc, 0x6760bc)
NFS4_AT(DAT_006760c0, 0x6760c0)
NFS4_AT(g_blend_a, 0x6760c4)
NFS4_AT(g_blend_b, 0x6760c8)
NFS4_AT(g_blend_idx, 0x6760cc)
NFS4_AT(DAT_006760e0, 0x6760e0)
NFS4_AT(g_seq_table, 0x6760f0)
NFS4_AT(g_seq_last, 0x6760f4)
NFS4_AT(g_seq_idx, 0x6760f8)
NFS4_AT(DAT_006760fc, 0x6760fc)
NFS4_AT(DAT_00676100, 0x676100)
NFS4_AT(DAT_00676104, 0x676104)
NFS4_AT(DAT_00676108, 0x676108)
NFS4_AT(DAT_0067610c, 0x67610c)
NFS4_AT(DAT_00676110, 0x676110)
NFS4_AT(DAT_00676114, 0x676114)
NFS4_AT(DAT_00676118, 0x676118)
NFS4_AT(DAT_0067611c, 0x67611c)
NFS4_AT(DAT_00676120, 0x676120)
NFS4_AT(DAT_00676124, 0x676124)
NFS4_AT(DAT_00676128, 0x676128)
NFS4_AT(g_spot_height, 0x67612c)
NFS4_AT(DAT_00676130, 0x676130)
NFS4_AT(DAT_00676134, 0x676134)
NFS4_AT(DAT_00676138, 0x676138)
NFS4_AT(DAT_0067613c, 0x67613c)
NFS4_AT(DAT_00676140, 0x676140)
NFS4_AT(DAT_00676144, 0x676144)
NFS4_AT(DAT_00676148, 0x676148)
NFS4_AT(g_chat_cursor_blink, 0x676154)
NFS4_AT(g_chat_pending_list, 0x676158)
NFS4_AT(g_chat_line_list, 0x67615c)
NFS4_AT(DAT_00676160, 0x676160)
NFS4_AT(DAT_00676164, 0x676164)
NFS4_AT(g_chat_scroll_pos, 0x676168)
NFS4_AT(g_chat_follow_bottom, 0x67616c)
NFS4_AT(g_cdb_pending_flag, 0x676170)
NFS4_AT(g_pend_circuit, 0x676174)
NFS4_AT(g_cdb_pending_178, 0x676178)
NFS4_AT(g_cdb_pending_17c, 0x67617c)
NFS4_AT(g_cdb_pending_180, 0x676180)
NFS4_AT(g_cdb_pending_184, 0x676184)
NFS4_AT(g_cdb_pending_188, 0x676188)
NFS4_AT(g_cdb_pending_18c, 0x67618c)
NFS4_AT(g_cdb_list_names, 0x676190)
NFS4_AT(g_cdb_list_ids, 0x679390)
NFS4_AT(g_cdb_list_flags, 0x6793f6)
NFS4_AT(g_cdb_list_colors, 0x67945c)
NFS4_AT(g_garage_carids, 0x679524)
NFS4_AT(g_cdb_list_cars, 0x679588)
NFS4_AT(g_cdb_file_players, 0x679650)
NFS4_AT(g_cdb_hdr_buf, 0x67966c)
NFS4_AT(g_cdb_path_buf, 0x67bc70)
NFS4_AT(g_cdb_car_cache, 0x67be70)
NFS4_AT(g_cdb_mam_table, 0x67eac0)
NFS4_AT(g_cdb_man_lines, 0x67eb44)
NFS4_AT(g_cdb_man_text, 0x67ec0c)
NFS4_AT(g_cdb_man_line_count, 0x67ec10)
NFS4_AT(g_exc_msg, 0x67ec20)
NFS4_AT(g_exc_name_buf, 0x67f020)
NFS4_AT(DAT_0067f060, 0x67f060)
NFS4_AT(DAT_0067f0cc, 0x67f0cc)
NFS4_AT(DAT_0067f138, 0x67f138)
NFS4_AT(DAT_0067f158, 0x67f158)
NFS4_AT(DAT_0067f178, 0x67f178)
NFS4_AT(DAT_0067f198, 0x67f198)
NFS4_AT(g_clip_vptr, 0x67f2b0)
NFS4_AT(DAT_0067f3c8, 0x67f3c8)
NFS4_AT(DAT_0067fda0, 0x67fda0)
NFS4_AT(DAT_0067fdb4, 0x67fdb4)
NFS4_AT(DAT_00680660, 0x680660)
NFS4_AT(g_clip_codes, 0x680f20)
NFS4_AT(g_win_x0, 0x680f68)
NFS4_AT(g_win_x1, 0x680f6c)
NFS4_AT(g_win_y0, 0x680f70)
NFS4_AT(g_win_y1, 0x680f74)
NFS4_AT(g_oc_xmin, 0x680f78)
NFS4_AT(g_oc_xmax, 0x680f7c)
NFS4_AT(g_oc_ymin, 0x680f80)
NFS4_AT(g_oc_ymax, 0x680f84)
NFS4_AT(g_zfar, 0x680f88)
NFS4_AT(g_znear, 0x680f8c)
NFS4_AT(g_izfar, 0x680f90)
NFS4_AT(g_clip_zmax, 0x680f94)
NFS4_AT(g_proj_ox, 0x680f98)
NFS4_AT(g_proj_oy, 0x680f9c)
NFS4_AT(g_one, 0x680fa0)
NFS4_AT(g_recip_tab, 0x680fa4)
NFS4_AT(g_tick_count_a, 0x6813ac)
NFS4_AT(g_tick_b0, 0x6813b0)
NFS4_AT(g_tick_b4, 0x6813b4)
NFS4_AT(g_tick_active, 0x6813b8)
NFS4_AT(g_tick_total, 0x6813bc)
NFS4_AT(g_tick_event, 0x6813c0)
NFS4_AT(g_pt, 0x6813c4)
NFS4_AT(g_dots, 0x6813d0)
NFS4_AT(g_bext, 0x6813f4)
NFS4_AT(DAT_006813f8, 0x6813f8)
NFS4_AT(DAT_006813fc, 0x6813fc)
NFS4_AT(DAT_00681400, 0x681400)
NFS4_AT(DAT_00681404, 0x681404)
NFS4_AT(DAT_00681408, 0x681408)
NFS4_AT(DAT_0068140c, 0x68140c)
NFS4_AT(DAT_00681410, 0x681410)
NFS4_AT(DAT_00681414, 0x681414)
NFS4_AT(g_aext, 0x681418)
NFS4_AT(DAT_0068141c, 0x68141c)
NFS4_AT(DAT_00681420, 0x681420)
NFS4_AT(DAT_00681424, 0x681424)
NFS4_AT(DAT_00681428, 0x681428)
NFS4_AT(DAT_0068142c, 0x68142c)
NFS4_AT(DAT_00681430, 0x681430)
NFS4_AT(DAT_00681434, 0x681434)
NFS4_AT(DAT_00681438, 0x681438)
NFS4_AT(g_rel_a, 0x68143c)
NFS4_AT(g_rel_b, 0x681448)
NFS4_AT(g_normal, 0x681454)
NFS4_AT(g_contact, 0x681460)
NFS4_AT(DAT_0068146c, 0x68146c)
NFS4_AT(DAT_006816d4, 0x6816d4)
NFS4_AT(g_blob_handle, 0x6816e8)
NFS4_AT(g_blob_hdr, 0x6816ec)
NFS4_AT(g_blob_version, 0x6816f0)
NFS4_AT(g_blob_size, 0x6816f4)
NFS4_AT(g_blob_field8, 0x6816f8)
NFS4_AT(g_anim_last, 0x681700)
NFS4_AT(g_notify_cur, 0x681704)
NFS4_AT(g_notify_base, 0x681708)
NFS4_AT(g_notify_flags, 0x68170c)
NFS4_AT(g_spin_angle, 0x681710)
NFS4_AT(g_visible, 0x681714)
NFS4_AT(g_anim_dirty, 0x681718)
NFS4_AT(g_lobby_done, 0x68171c)
NFS4_AT(g_xoff, 0x681720)
NFS4_AT(DAT_00681724, 0x681724)
NFS4_AT(DAT_00681726, 0x681726)
NFS4_AT(DAT_00681728, 0x681728)
NFS4_AT(DAT_0068172a, 0x68172a)
NFS4_AT(DAT_0068172c, 0x68172c)
NFS4_AT(DAT_0068172e, 0x68172e)
NFS4_AT(DAT_00681730, 0x681730)
NFS4_AT(DAT_00681736, 0x681736)
NFS4_AT(DAT_00681738, 0x681738)
NFS4_AT(DAT_0068173a, 0x68173a)
NFS4_AT(DAT_00681740, 0x681740)
NFS4_AT(DAT_00681742, 0x681742)
NFS4_AT(DAT_00681744, 0x681744)
NFS4_AT(DAT_0068174a, 0x68174a)
NFS4_AT(DAT_0068174c, 0x68174c)
NFS4_AT(DAT_00681754, 0x681754)
NFS4_AT(DAT_00681756, 0x681756)
NFS4_AT(DAT_0068175e, 0x68175e)
NFS4_AT(DAT_00681760, 0x681760)
NFS4_AT(DAT_00681768, 0x681768)
NFS4_AT(DAT_0068176a, 0x68176a)
NFS4_AT(DAT_00681772, 0x681772)
NFS4_AT(DAT_00681774, 0x681774)
NFS4_AT(DAT_0068177c, 0x68177c)
NFS4_AT(DAT_0068177e, 0x68177e)
NFS4_AT(DAT_00681786, 0x681786)
NFS4_AT(DAT_00681788, 0x681788)
NFS4_AT(DAT_00681792, 0x681792)
NFS4_AT(DAT_0068179a, 0x68179a)
NFS4_AT(DAT_0068179c, 0x68179c)
NFS4_AT(DAT_006817a0, 0x6817a0)
NFS4_AT(DAT_006817a4, 0x6817a4)
NFS4_AT(DAT_006817a6, 0x6817a6)
NFS4_AT(DAT_006817aa, 0x6817aa)
NFS4_AT(DAT_006817ae, 0x6817ae)
NFS4_AT(DAT_006817b0, 0x6817b0)
NFS4_AT(DAT_006817ba, 0x6817ba)
NFS4_AT(DAT_006817c2, 0x6817c2)
NFS4_AT(DAT_006817c4, 0x6817c4)
NFS4_AT(DAT_006817cc, 0x6817cc)
NFS4_AT(DAT_006817ce, 0x6817ce)
NFS4_AT(DAT_006817d8, 0x6817d8)
NFS4_AT(DAT_006817e0, 0x6817e0)
NFS4_AT(DAT_006817e2, 0x6817e2)
NFS4_AT(DAT_006817ea, 0x6817ea)
NFS4_AT(g_hover, 0x6817ec)
NFS4_AT(g_win_l, 0x6817f0)
NFS4_AT(g_win_t, 0x6817f4)
NFS4_AT(g_win_r, 0x6817f8)
NFS4_AT(g_win_b, 0x6817fc)
NFS4_AT(g_input_buf, 0x681808)
NFS4_AT(g_buttons, 0x681884)
NFS4_AT(g_version_str, 0x681898)
NFS4_AT(DAT_006818cc, 0x6818cc)
NFS4_AT(g_heli_cars, 0x681dd4)
NFS4_AT(g_copter_count, 0x681dd8)
NFS4_AT(g_copter_viv, 0x681ddc)
NFS4_AT(DAT_00681de0, 0x681de0)
NFS4_AT(DAT_00681de4, 0x681de4)
NFS4_AT(DAT_00681de8, 0x681de8)
NFS4_AT(DAT_00681dec, 0x681dec)
NFS4_AT(DAT_00681df0, 0x681df0)
NFS4_AT(DAT_00681df8, 0x681df8)
NFS4_AT(DAT_00681dfc, 0x681dfc)
NFS4_AT(DAT_00681e00, 0x681e00)
NFS4_AT(DAT_00681e04, 0x681e04)
NFS4_AT(DAT_00681e08, 0x681e08)
NFS4_AT(DAT_00681e0c, 0x681e0c)
NFS4_AT(DAT_00681e10, 0x681e10)
NFS4_AT(g_cash_buf, 0x681e60)
NFS4_AT(g_msg_text, 0x681ee0)
NFS4_AT(DAT_00681ee8, 0x681ee8)
NFS4_AT(DAT_00681f68, 0x681f68)
NFS4_AT(DAT_00681fe8, 0x681fe8)
NFS4_AT(DAT_00682068, 0x682068)
NFS4_AT(DAT_006820b8, 0x6820b8)
NFS4_AT(DAT_00682108, 0x682108)
NFS4_AT(g_speech_q, 0x68210c)
NFS4_AT(g_msg_strs, 0x682190)
NFS4_AT(DAT_00682198, 0x682198)
NFS4_AT(g_value_text, 0x6821a0)
NFS4_AT(g_upgrade_text, 0x6821e0)
NFS4_AT(g_sell_text, 0x682220)
NFS4_AT(DAT_006822a0, 0x6822a0)
NFS4_AT(DAT_006822a4, 0x6822a4)
NFS4_AT(DAT_006822a8, 0x6822a8)
NFS4_AT(DAT_006822ac, 0x6822ac)
NFS4_AT(DAT_006822b0, 0x6822b0)
NFS4_AT(DAT_006822b8, 0x6822b8)
NFS4_AT(DAT_00682308, 0x682308)
NFS4_AT(DAT_0068230c, 0x68230c)
NFS4_AT(DAT_00682310, 0x682310)
NFS4_AT(DAT_00682318, 0x682318)
NFS4_AT(g_crcirc_circdef, 0x682368)
NFS4_AT(g_sel_screen, 0x6824b8)
NFS4_AT(DAT_006824c0, 0x6824c0)
NFS4_AT(DAT_006824c4, 0x6824c4)
NFS4_AT(DAT_006824c8, 0x6824c8)
NFS4_AT(DAT_006824cc, 0x6824cc)
NFS4_AT(DAT_006824d0, 0x6824d0)
NFS4_AT(g_level, 0x682520)
NFS4_AT(DAT_00682528, 0x682528)
NFS4_AT(DAT_00682728, 0x682728)
NFS4_AT(DAT_00682b28, 0x682b28)
NFS4_AT(g_nav_bits, 0x682b80)
NFS4_AT(g_joy_state, 0x682b84)
NFS4_AT(g_dev_list, 0x6833c8)
NFS4_AT(g_err_buf, 0x6833e0)
NFS4_AT(g_err_msgptr, 0x683444)
NFS4_AT(g_spinner_recs, 0x683448)
NFS4_AT(g_spinner_back, 0x683608)
NFS4_AT(DAT_00683628, 0x683628)
NFS4_AT(DAT_00683728, 0x683728)
NFS4_AT(DAT_00683828, 0x683828)
NFS4_AT(DAT_00683a28, 0x683a28)
NFS4_AT(g_dlg_mode, 0x684a28)
NFS4_AT(g_dlg_x, 0x684a2c)
NFS4_AT(g_dlg_y, 0x684a30)
NFS4_AT(g_dlg_w, 0x684a3c)
NFS4_AT(g_dlg_h, 0x684a40)
NFS4_AT(g_dlg_nitems, 0x684a44)
NFS4_AT(g_dlg_focus, 0x684a48)
NFS4_AT(g_dlg_caret, 0x684a4c)
NFS4_AT(g_dlg_hot, 0x684a50)
NFS4_AT(DAT_00684a54, 0x684a54)
NFS4_AT(g_draw_cb, 0x686034)
NFS4_AT(g_key_cb, 0x686038)
NFS4_AT(g_status_ptr, 0x68603c)
NFS4_AT(g_done_cb, 0x686040)
NFS4_AT(g_open_dx, 0x686054)
NFS4_AT(g_open_dy, 0x686058)
NFS4_AT(g_t_start, 0x68605c)
NFS4_AT(g_t_spin, 0x686060)
NFS4_AT(g_spin_frame, 0x686064)
NFS4_AT(g_patch_path, 0x686068)
NFS4_AT(g_restart_cmd, 0x686168)
NFS4_AT(g_start_pending, 0x686268)
NFS4_AT(g_backface, 0x686370)
NFS4_AT(g_snd_frame, 0x686378)
NFS4_AT(g_shade_dummy, 0x68637c)
NFS4_AT(g_shade_tab_a, 0x68638c)
NFS4_AT(g_shade_tab_b, 0x686b8c)
NFS4_AT(g_shade_ptr_b, 0x687b8c)
NFS4_AT(g_shade_ptr_g, 0x687b90)
NFS4_AT(g_shade_ptr_r, 0x687b94)
NFS4_AT(g_render_draw_handler_table, 0x687b98)
NFS4_AT(g_sample_x, 0x687bb4)
NFS4_AT(g_sample_y, 0x687bb8)
NFS4_AT(g_render_sampled_pixel_rgb, 0x687bbc)
NFS4_AT(g_sample_pend, 0x687bc0)
NFS4_AT(g_sample_en, 0x687bc4)
NFS4_AT(g_sample_buf16a, 0x687bc8)
NFS4_AT(g_sample_buf16b, 0x687be8)
NFS4_AT(g_sample_buf32, 0x687c08)
NFS4_AT(g_joy_enumerated, 0x687c48)
NFS4_AT(g_joy_prev_btn, 0x687c4c)
NFS4_AT(g_effect_table, 0x68844c)
NFS4_AT(g_dinput, 0x68943c)
NFS4_AT(g_mouse_dev, 0x689440)
NFS4_AT(g_kbd_dev, 0x689444)
NFS4_AT(g_joy_dev, 0x689448)
NFS4_AT(g_effect_obj, 0x689488)
NFS4_AT(g_mouse_minx, 0x689500)
NFS4_AT(g_mouse_miny, 0x689504)
NFS4_AT(g_mouse_maxx, 0x689508)
NFS4_AT(g_mouse_maxy, 0x68950c)
NFS4_AT(DAT_00689510, 0x689510)
NFS4_AT(DAT_00689514, 0x689514)
NFS4_AT(DAT_00689518, 0x689518)
NFS4_AT(DAT_0068951c, 0x68951c)
NFS4_AT(g_mouse_swapped, 0x689520)
NFS4_AT(g_mouse_event, 0x689524)
NFS4_AT(g_cursor_hook, 0x689528)
NFS4_AT(g_dev_table, 0x68952c)
NFS4_AT(g_joy_count, 0x689dac)
NFS4_AT(g_effect_count, 0x689db0)
NFS4_AT(g_axes_scratch, 0x689db4)
NFS4_AT(g_rand_prod, 0x689dbc)
NFS4_AT(g_saved_a, 0x689dc4)
NFS4_AT(g_saved_c, 0x689dc8)
NFS4_AT(g_saved_b, 0x689dcc)
NFS4_AT(g_focus_dd0, 0x689dd0)
NFS4_AT(g_focus_dd4, 0x689dd4)
NFS4_AT(g_focus_dd8, 0x689dd8)
NFS4_AT(g_focus_ddc, 0x689ddc)
NFS4_AT(g_focus_de0, 0x689de0)
NFS4_AT(g_focus_de4, 0x689de4)
NFS4_AT(g_music_restart_de8, 0x689de8)
NFS4_AT(g_audiotest_active, 0x689dec)
NFS4_AT(g_audiotest_voice, 0x689df0)
NFS4_AT(g_audiotest_step, 0x689df4)
NFS4_AT(g_preview_voice, 0x689df8)
NFS4_AT(g_bak_music_b, 0x689dfc)
NFS4_AT(g_bak_music_a, 0x689e00)
NFS4_AT(g_bak_music_d, 0x689e04)
NFS4_AT(g_bak_music_c, 0x689e08)
NFS4_AT(g_bak_out_mode, 0x689e0c)
NFS4_AT(g_bak_audiotest, 0x689e10)
NFS4_AT(g_audio_cd_pref, 0x689e14)
NFS4_AT(DAT_00689e18, 0x689e18)
NFS4_AT(g_bak_alt_d04, 0x689e64)
NFS4_AT(g_bak_alt_d00, 0x689e68)
NFS4_AT(DAT_00689e6c, 0x689e6c)
NFS4_AT(DAT_00689e70, 0x689e70)
NFS4_AT(DAT_00689e74, 0x689e74)
NFS4_AT(g_bak_slot0, 0x689e78)
NFS4_AT(g_bak_slot1, 0x689e7c)
NFS4_AT(g_bak_slot2, 0x689e80)
NFS4_AT(g_bak_slot3, 0x689e84)
NFS4_AT(g_plac_path, 0x689e90)
NFS4_AT(rs_car_skip, 0x689fbc)
NFS4_AT(DAT_00689fc0, 0x689fc0)
NFS4_AT(DAT_00689fc4, 0x689fc4)
NFS4_AT(DAT_0068a022, 0x68a022)
NFS4_AT(DAT_0068a024, 0x68a024)
NFS4_AT(DAT_0068a026, 0x68a026)
NFS4_AT(DAT_0068a028, 0x68a028)
NFS4_AT(DAT_0068a02a, 0x68a02a)
NFS4_AT(DAT_0068a02c, 0x68a02c)
NFS4_AT(DAT_0068a02e, 0x68a02e)
NFS4_AT(g_cardb_car_count, 0x68a090)
NFS4_AT(g_cardb_index_cache, 0x68a094)
NFS4_AT(g_cardb_id_to_index, 0x68a15c)
NFS4_AT(g_cardb_car_list, 0x68a224)
NFS4_AT(g_cardb_cur_car, 0x68a228)
NFS4_AT(g_cardb_subdir_find_data, 0x68a22c)
NFS4_AT(g_subdir_name, 0x68a258)
NFS4_AT(g_cardb_subdir_find_handle, 0x68a36c)
NFS4_AT(g_cardb_file_find_data, 0x68a370)
NFS4_AT(g_file_name, 0x68a39c)
NFS4_AT(g_cardb_file_find_handle, 0x68a4b0)
NFS4_AT(g_cardb_list_cursor, 0x68a4b4)
NFS4_AT(g_cardb_dir_path_buf, 0x68a4b8)
NFS4_AT(DAT_0068a5bc, 0x68a5bc)
NFS4_AT(g_cardb_class_lists, 0x68a5c0)
NFS4_AT(g_class_count, 0x68a9a8)
NFS4_AT(g_entry_labels, 0x68a9c0)
NFS4_AT(g_cur_garage_sel, 0x68ab00)
NFS4_AT(DAT_0068ab04, 0x68ab04)
NFS4_AT(g_cur_event_sel, 0x68ab08)
NFS4_AT(g_cardb_event_count, 0x68ab0c)
NFS4_AT(g_cev_id_short, 0x68ab10)
NFS4_AT(g_cev_names, 0x68abe0)
NFS4_AT(g_cev_enabled, 0x68bba8)
NFS4_AT(g_cev_colors, 0x68bc74)
NFS4_AT(g_cardb_event_ids, 0x68be08)
NFS4_AT(g_cash_text, 0x68bfa0)
NFS4_AT(g_car_mode12, 0x68bfd4)
NFS4_AT(g_cardb_opponent_table, 0x68bfd8)
NFS4_AT(g_opp_seq_mode, 0x68c2f8)
NFS4_AT(g_opp_seq_pos, 0x68c2fc)
NFS4_AT(g_blink, 0x68c300)
NFS4_AT(g_hover_init, 0x68c304)
NFS4_AT(g_menu_strs, 0x68c308)
NFS4_AT(DAT_0068c314, 0x68c314)
NFS4_AT(DAT_0068c320, 0x68c320)
NFS4_AT(DAT_0068c32c, 0x68c32c)
NFS4_AT(DAT_0068c32e, 0x68c32e)
NFS4_AT(DAT_0068c330, 0x68c330)
NFS4_AT(DAT_0068c332, 0x68c332)
NFS4_AT(DAT_0068c334, 0x68c334)
NFS4_AT(DAT_0068c336, 0x68c336)
NFS4_AT(DAT_0068c338, 0x68c338)
NFS4_AT(DAT_0068c33a, 0x68c33a)
NFS4_AT(DAT_0068c33c, 0x68c33c)
NFS4_AT(g_ctrl_rows, 0x68c340)
NFS4_AT(DAT_0068c344, 0x68c344)
NFS4_AT(DAT_0068c3dc, 0x68c3dc)
NFS4_AT(DAT_0068c3de, 0x68c3de)
NFS4_AT(DAT_0068c3e8, 0x68c3e8)
NFS4_AT(DAT_0068c3ea, 0x68c3ea)
NFS4_AT(g_cancelled, 0x68c3f4)
NFS4_AT(g_axis_base, 0x68c3f8)
NFS4_AT(g_col_x0, 0x68c438)
NFS4_AT(g_col_x1, 0x68c43c)
NFS4_AT(g_col_x2, 0x68c440)
NFS4_AT(g_cap_saved, 0x68c444)
NFS4_AT(g_cap_key, 0x68c448)
NFS4_AT(g_confirm_col, 0x68c44c)
NFS4_AT(DAT_0068c450, 0x68c450)
NFS4_AT(g_hue_texture, 0x68c470)
NFS4_AT(DAT_0068c480, 0x68c480)
NFS4_AT(DAT_0068c4bc, 0x68c4bc)
NFS4_AT(DAT_0068c4f8, 0x68c4f8)
NFS4_AT(DAT_0068c534, 0x68c534)
NFS4_AT(DAT_0068c538, 0x68c538)
NFS4_AT(DAT_0068c53c, 0x68c53c)
NFS4_AT(DAT_0068c540, 0x68c540)
NFS4_AT(DAT_0068c544, 0x68c544)
NFS4_AT(DAT_0068c548, 0x68c548)
NFS4_AT(DAT_0068c54c, 0x68c54c)
NFS4_AT(DAT_0068c550, 0x68c550)
NFS4_AT(DAT_0068c554, 0x68c554)
NFS4_AT(DAT_0068c558, 0x68c558)
NFS4_AT(DAT_0068c55c, 0x68c55c)
NFS4_AT(DAT_0068c560, 0x68c560)
NFS4_AT(DAT_0068c564, 0x68c564)
NFS4_AT(DAT_0068c568, 0x68c568)
NFS4_AT(DAT_0068c570, 0x68c570)
NFS4_AT(DAT_0068c574, 0x68c574)
NFS4_AT(DAT_0068c57c, 0x68c57c)
NFS4_AT(DAT_0068c580, 0x68c580)
NFS4_AT(DAT_0068c584, 0x68c584)
NFS4_AT(DAT_0068c588, 0x68c588)
NFS4_AT(DAT_0068c590, 0x68c590)
NFS4_AT(DAT_0068c5b0, 0x68c5b0)
NFS4_AT(DAT_0068c5c4, 0x68c5c4)
NFS4_AT(DAT_0068c5c8, 0x68c5c8)
NFS4_AT(DAT_0068c5cc, 0x68c5cc)
NFS4_AT(DAT_0068c5d0, 0x68c5d0)
NFS4_AT(DAT_0068c5d8, 0x68c5d8)
NFS4_AT(DAT_0068c5dc, 0x68c5dc)
NFS4_AT(DAT_0068c5e0, 0x68c5e0)
NFS4_AT(DAT_0068c5e4, 0x68c5e4)
NFS4_AT(DAT_0068c5e8, 0x68c5e8)
NFS4_AT(DAT_0068c5ec, 0x68c5ec)
NFS4_AT(DAT_0068c5f0, 0x68c5f0)
NFS4_AT(DAT_0068c5f4, 0x68c5f4)
NFS4_AT(DAT_0068c5f8, 0x68c5f8)
NFS4_AT(DAT_0068c600, 0x68c600)
NFS4_AT(DAT_0068c60c, 0x68c60c)
NFS4_AT(DAT_0068c610, 0x68c610)
NFS4_AT(DAT_0068c614, 0x68c614)
NFS4_AT(DAT_0068c618, 0x68c618)
NFS4_AT(DAT_0068c61c, 0x68c61c)
NFS4_AT(g_gamelist, 0x68c620)
NFS4_AT(DAT_0068c624, 0x68c624)
NFS4_AT(DAT_0068c628, 0x68c628)
NFS4_AT(DAT_0068c62c, 0x68c62c)
NFS4_AT(DAT_0068c630, 0x68c630)
NFS4_AT(g_sess_timer, 0x68c634)
NFS4_AT(g_sess, 0x68c638)
NFS4_AT(g_nmodems, 0x68c63c)
NFS4_AT(g_modemnames, 0x68c640)
NFS4_AT(g_opt_mode, 0x68c804)
NFS4_AT(g_track_prev, 0x68c80c)
NFS4_AT(DAT_0068c810, 0x68c810)
NFS4_AT(g_opt_a, 0x68c814)
NFS4_AT(g_opt_b, 0x68c818)
NFS4_AT(g_mg_tick, 0x68c81c)
NFS4_AT(g_cr_timer, 0x68c820)
NFS4_AT(g_cr_slot, 0x68c824)
NFS4_AT(g_cr_xmul, 0x68c826)
NFS4_AT(g_cr_ymul, 0x68c828)
NFS4_AT(g_ui_minigame_state, 0x68c82c)
NFS4_AT(g_cr_click, 0x68c830)
NFS4_AT(g_cr_clicks, 0x68c834)
NFS4_AT(g_mg_active, 0x68c838)
NFS4_AT(g_ui_minigame_level, 0x68c83c)
NFS4_AT(g_mg_score, 0x68c840)
NFS4_AT(g_mg_high, 0x68c844)
NFS4_AT(g_mg_lives, 0x68c848)
NFS4_AT(g_mg_hits, 0x68c84c)
NFS4_AT(g_mg_hit, 0x68c850)
NFS4_AT(g_mg_timer, 0x68c854)
NFS4_AT(g_mg_px, 0x68c858)
NFS4_AT(g_mg_py, 0x68c85c)
NFS4_AT(g_mg_missx, 0x68c860)
NFS4_AT(g_mg_missy, 0x68c864)
NFS4_AT(g_menu_screens, 0x68c870)
NFS4_AT(g_menu_screen_count, 0x68db30)
NFS4_AT(g_menu_entries, 0x68db34)
NFS4_AT(g_cur_entry, 0x7166b4)
NFS4_AT(g_mnuload_string_pool, 0x7166b8)
NFS4_AT(g_pool_off, 0x7266b8)
NFS4_AT(g_sld, 0x7266c8)
NFS4_AT(DAT_007266e8, 0x7266e8)
NFS4_AT(g_joy_prev_dev, 0x726728)
NFS4_AT(DAT_0072672c, 0x72672c)
NFS4_AT(DAT_00726730, 0x726730)
NFS4_AT(DAT_00726780, 0x726780)
NFS4_AT(DAT_007267b4, 0x7267b4)
NFS4_AT(DAT_007267b8, 0x7267b8)
NFS4_AT(g_joy_cancel, 0x726bb4)
NFS4_AT(g_ui_cursor_tick, 0x726bc0)
NFS4_AT(DAT_00726bc4, 0x726bc4)
NFS4_AT(DAT_00726bc8, 0x726bc8)
NFS4_AT(DAT_00726bcc, 0x726bcc)
NFS4_AT(g_tip_kind, 0x726bd0)
NFS4_AT(g_tip_lastx, 0x726bd4)
NFS4_AT(g_tip_lasty, 0x726bd8)
NFS4_AT(g_tip_x, 0x726bdc)
NFS4_AT(g_tip_y, 0x726be0)
NFS4_AT(g_tip_w, 0x726be4)
NFS4_AT(g_tip_h, 0x726be8)
NFS4_AT(g_tip_delay, 0x726bec)
NFS4_AT(g_tip_alpha, 0x726bf0)
NFS4_AT(g_ui_tip_text, 0x726bf4)
NFS4_AT(g_ui_input_fresh, 0x726bf8)
NFS4_AT(DAT_00726bfc, 0x726bfc)
NFS4_AT(DAT_00726c00, 0x726c00)
NFS4_AT(DAT_00726c04, 0x726c04)
NFS4_AT(DAT_00726c08, 0x726c08)
NFS4_AT(DAT_00726c0c, 0x726c0c)
NFS4_AT(g_ui_active, 0x726c10)
NFS4_AT(g_ui_mode, 0x726c14)
NFS4_AT(g_ui_close_cb, 0x726c18)
NFS4_AT(DAT_00726c1c, 0x726c1c)
NFS4_AT(g_ui_msg_count, 0x726c20)
NFS4_AT(g_ui_msg_strs, 0x726c24)
NFS4_AT(g_ui_button_disabled, 0x726c28)
NFS4_AT(g_ui_rect, 0x726c50)
NFS4_AT(DAT_00726c60, 0x726c60)
NFS4_AT(DAT_00726c64, 0x726c64)
NFS4_AT(DAT_00726c68, 0x726c68)
NFS4_AT(DAT_00726c6c, 0x726c6c)
NFS4_AT(DAT_00726c70, 0x726c70)
NFS4_AT(DAT_00726c74, 0x726c74)
NFS4_AT(DAT_00726c78, 0x726c78)
NFS4_AT(DAT_00726c7c, 0x726c7c)
NFS4_AT(DAT_00726c80, 0x726c80)
NFS4_AT(DAT_00726c84, 0x726c84)
NFS4_AT(DAT_00726c88, 0x726c88)
NFS4_AT(DAT_00726c8c, 0x726c8c)
NFS4_AT(DAT_00726c90, 0x726c90)
NFS4_AT(DAT_00726c94, 0x726c94)
NFS4_AT(DAT_00726c98, 0x726c98)
NFS4_AT(g_ui_alpha, 0x726c9c)
NFS4_AT(g_ui_button_rects, 0x726ca0)
NFS4_AT(g_ui_button_count, 0x726cf0)
NFS4_AT(g_ui_button_texts, 0x726cf4)
NFS4_AT(g_ui_tip_btns, 0x726cf8)
NFS4_AT(g_ui_col_cx, 0x726cfc)
NFS4_AT(DAT_00726d00, 0x726d00)
NFS4_AT(DAT_00726d04, 0x726d04)
NFS4_AT(DAT_00726d08, 0x726d08)
NFS4_AT(g_ui_input_len, 0x726d0c)
NFS4_AT(g_ui_input_max, 0x726d10)
NFS4_AT(g_ui_input_buffer, 0x726d18)
NFS4_AT(g_ui_input_init, 0x726e18)
NFS4_AT(g_ui_extra_button_rects, 0x726e1c)
NFS4_AT(DAT_00726e20, 0x726e20)
NFS4_AT(g_ui_extra_button_count, 0x726e50)
NFS4_AT(g_ui_extra_texts, 0x726e54)
NFS4_AT(g_ui_extra_state, 0x726e58)
NFS4_AT(g_ui_tip_extra, 0x726e5c)
NFS4_AT(g_list_sel, 0x726e60)
NFS4_AT(g_list_count, 0x726e64)
NFS4_AT(g_list_rows, 0x726e68)
NFS4_AT(g_list_visible, 0x726e6c)
NFS4_AT(g_list_first, 0x726e70)
NFS4_AT(g_list_last, 0x726e74)
NFS4_AT(g_list_dragging, 0x726e78)
NFS4_AT(g_e7c, 0x726e7c)
NFS4_AT(g_e80, 0x726e80)
NFS4_AT(g_e84, 0x726e84)
NFS4_AT(g_e88, 0x726e88)
NFS4_AT(g_e8c, 0x726e8c)
NFS4_AT(g_e90, 0x726e90)
NFS4_AT(DAT_00726e94, 0x726e94)
NFS4_AT(g_e98, 0x726e98)
NFS4_AT(g_list_rowcb, 0x726e9c)
NFS4_AT(DAT_00726ea0, 0x726ea0)
NFS4_AT(DAT_00726ea4, 0x726ea4)
NFS4_AT(g_list_phase, 0x726ea8)
NFS4_AT(DAT_00726eb0, 0x726eb0)
NFS4_AT(DAT_00726eb4, 0x726eb4)
NFS4_AT(DAT_00726eb8, 0x726eb8)
NFS4_AT(DAT_00726ebc, 0x726ebc)
NFS4_AT(DAT_00726ec0, 0x726ec0)
NFS4_AT(DAT_00726ec4, 0x726ec4)
NFS4_AT(DAT_00726ec8, 0x726ec8)
NFS4_AT(DAT_00726ecc, 0x726ecc)
NFS4_AT(DAT_00726ed0, 0x726ed0)
NFS4_AT(DAT_00726ed4, 0x726ed4)
NFS4_AT(DAT_00726ed8, 0x726ed8)
NFS4_AT(DAT_00726edc, 0x726edc)
NFS4_AT(DAT_00726ee0, 0x726ee0)
NFS4_AT(DAT_00726ee4, 0x726ee4)
NFS4_AT(DAT_00726ee8, 0x726ee8)
NFS4_AT(DAT_00726eec, 0x726eec)
NFS4_AT(g_info_line0, 0x726ef0)
NFS4_AT(g_info_line1, 0x726f68)
NFS4_AT(g_info_line2, 0x726fe0)
NFS4_AT(g_info_line3, 0x727058)
NFS4_AT(g_ui_save_type, 0x7273a0)
NFS4_AT(g_save_type_shown, 0x7273a4)
NFS4_AT(g_ui_save_list, 0x7273a8)
NFS4_AT(g_save_path, 0x7273b0)
NFS4_AT(g_save_btn_delete, 0x7274b0)
NFS4_AT(g_save_btn_load, 0x7274b4)
NFS4_AT(g_save_fn_save, 0x7274b8)
NFS4_AT(g_save_fn_exists, 0x7274bc)
NFS4_AT(g_save_dlg_type, 0x7274c0)
NFS4_AT(g_saved, 0x7274c4)
NFS4_AT(g_saved_master, 0x7274d8)
NFS4_AT(DAT_007274dc, 0x7274dc)
NFS4_AT(DAT_007274e0, 0x7274e0)
NFS4_AT(DAT_007274e4, 0x7274e4)
NFS4_AT(DAT_007274e8, 0x7274e8)
NFS4_AT(DAT_007274ec, 0x7274ec)
NFS4_AT(g_gamma_applied, 0x7274f4)
NFS4_AT(g_mode_ids, 0x7274f8)
NFS4_AT(DAT_00727524, 0x727524)
NFS4_AT(DAT_00727528, 0x727528)
NFS4_AT(DAT_0072753c, 0x72753c)
NFS4_AT(DAT_00728ab8, 0x728ab8)
NFS4_AT(g_test_sortable, 0x728b04)
NFS4_AT(DAT_00728b08, 0x728b08)
NFS4_AT(g_sort_grid, 0x728b0c)
NFS4_AT(dlg_player, 0x728b10)
NFS4_AT(dlg_view, 0x728b14)
NFS4_AT(dlg_flag0, 0x728b18)
NFS4_AT(dlg_speedo, 0x728b1c)
NFS4_AT(dlg_tach, 0x728b20)
NFS4_AT(dlg_rear, 0x728b24)
NFS4_AT(dlg_map, 0x728b28)
NFS4_AT(dlg_opp, 0x728b2c)
NFS4_AT(dlg_cop, 0x728b30)
NFS4_AT(dlg_time, 0x728b34)
NFS4_AT(dlg_damage, 0x728b38)
NFS4_AT(bak_rec_a, 0x728b3c)
NFS4_AT(bak_rec_b, 0x728b9c)
NFS4_AT(dlg_copy, 0x728bfc)
NFS4_AT(DAT_00728c24, 0x728c24)
NFS4_AT(DAT_00728c28, 0x728c28)
NFS4_AT(DAT_00728c2c, 0x728c2c)
NFS4_AT(DAT_00728c30, 0x728c30)
NFS4_AT(DAT_00728c34, 0x728c34)
NFS4_AT(DAT_00728c38, 0x728c38)
NFS4_AT(DAT_00728c3c, 0x728c3c)
NFS4_AT(DAT_00728c40, 0x728c40)
NFS4_AT(DAT_00728c44, 0x728c44)
NFS4_AT(DAT_00728c48, 0x728c48)
NFS4_AT(DAT_00728c4c, 0x728c4c)
NFS4_AT(DAT_00728c50, 0x728c50)
NFS4_AT(DAT_00728c54, 0x728c54)
NFS4_AT(DAT_00728c58, 0x728c58)
NFS4_AT(DAT_00728c5c, 0x728c5c)
NFS4_AT(DAT_00728c60, 0x728c60)
NFS4_AT(DAT_00728c64, 0x728c64)
NFS4_AT(DAT_00728c68, 0x728c68)
NFS4_AT(DAT_00728c6c, 0x728c6c)
NFS4_AT(DAT_00728c70, 0x728c70)
NFS4_AT(DAT_00728c74, 0x728c74)
NFS4_AT(DAT_00728c78, 0x728c78)
NFS4_AT(DAT_00728c7c, 0x728c7c)
NFS4_AT(DAT_00728c80, 0x728c80)
NFS4_AT(DAT_00728c84, 0x728c84)
NFS4_AT(DAT_00728c88, 0x728c88)
NFS4_AT(DAT_00728c8c, 0x728c8c)
NFS4_AT(DAT_00728c90, 0x728c90)
NFS4_AT(DAT_00728c94, 0x728c94)
NFS4_AT(DAT_00728c98, 0x728c98)
NFS4_AT(DAT_00728c9c, 0x728c9c)
NFS4_AT(DAT_00728ca0, 0x728ca0)
NFS4_AT(DAT_00728ca4, 0x728ca4)
NFS4_AT(DAT_00728ca8, 0x728ca8)
NFS4_AT(DAT_00728cac, 0x728cac)
NFS4_AT(DAT_00728cb0, 0x728cb0)
NFS4_AT(DAT_00728cb4, 0x728cb4)
NFS4_AT(DAT_00728cb8, 0x728cb8)
NFS4_AT(DAT_00728cbc, 0x728cbc)
NFS4_AT(DAT_00728cc0, 0x728cc0)
NFS4_AT(g_lowres, 0x728cc4)
NFS4_AT(g_p1_has_cop, 0x728cc8)
NFS4_AT(g_p2_has_cop, 0x728ccc)
NFS4_AT(DAT_00728cd0, 0x728cd0)
NFS4_AT(g_seg, 0x728cd4)
NFS4_AT(g_playing, 0x728cd8)
NFS4_AT(g_last_playing, 0x728cdc)
NFS4_AT(DAT_00728ce0, 0x728ce0)
NFS4_AT(g_started, 0x728ce4)
NFS4_AT(DAT_00728cf0, 0x728cf0)
NFS4_AT(g_subtitle, 0x729200)
NFS4_AT(DAT_00729270, 0x729270)
NFS4_AT(DAT_0072927c, 0x72927c)
NFS4_AT(DAT_00729280, 0x729280)
NFS4_AT(g_fe_alt_render_mode, 0x729284)
NFS4_AT(g_demo, 0x729288)
NFS4_AT(DAT_0072928c, 0x72928c)
NFS4_AT(g_cached_qfs, 0x729290)
NFS4_AT(g_cached_file, 0x729294)
NFS4_AT(g_cached_name, 0x729298)
NFS4_AT(g_menu_result, 0x729398)
NFS4_AT(g_menu_current_screen, 0x72939c)
NFS4_AT(g_menu_screen_stack, 0x7293a0)
NFS4_AT(g_pump_result, 0x729430)
NFS4_AT(g_escape_disabled, 0x729434)
NFS4_AT(g_return_target, 0x729438)
NFS4_AT(g_hint_x, 0x72943c)
NFS4_AT(g_hint_y, 0x729440)
NFS4_AT(g_hint_w, 0x729444)
NFS4_AT(g_hint_h, 0x729448)
NFS4_AT(g_hint_delay, 0x72944c)
NFS4_AT(g_hint_text, 0x729450)
NFS4_AT(g_hover_suspended, 0x729454)
NFS4_AT(g_quit_confirmed, 0x729455)
NFS4_AT(g_panel_arg, 0x729458)
NFS4_AT(g_fxpart_particles, 0x72945c)
NFS4_AT(DAT_00729ce0, 0x729ce0)
NFS4_AT(DAT_00729ce4, 0x729ce4)
NFS4_AT(DAT_00729ce8, 0x729ce8)
NFS4_AT(DAT_00729cec, 0x729cec)
NFS4_AT(DAT_00729cf0, 0x729cf0)
NFS4_AT(DAT_00729cf4, 0x729cf4)
NFS4_AT(DAT_00729cf8, 0x729cf8)
NFS4_AT(DAT_00729cfc, 0x729cfc)
NFS4_AT(DAT_00729d00, 0x729d00)
NFS4_AT(DAT_00729d10, 0x729d10)
NFS4_AT(DAT_00729d14, 0x729d14)
NFS4_AT(DAT_00729d18, 0x729d18)
NFS4_AT(g_ctrl_ok, 0x729d34)
NFS4_AT(DAT_00729d38, 0x729d38)
NFS4_AT(DAT_00729d3c, 0x729d3c)
NFS4_AT(DAT_00729d40, 0x729d40)
NFS4_AT(DAT_00729d44, 0x729d44)
NFS4_AT(DAT_00729d48, 0x729d48)
NFS4_AT(DAT_00729d58, 0x729d58)
NFS4_AT(DAT_00729d5c, 0x729d5c)
NFS4_AT(DAT_00729d60, 0x729d60)
NFS4_AT(DAT_00729d64, 0x729d64)
NFS4_AT(DAT_00729d68, 0x729d68)
NFS4_AT(DAT_00729d78, 0x729d78)
NFS4_AT(DAT_00729e78, 0x729e78)
NFS4_AT(DAT_00729fc4, 0x729fc4)
NFS4_AT(g_img_bar_l, 0x72ad94)
NFS4_AT(g_img_bar_r, 0x72ad98)
NFS4_AT(g_img_bar_g, 0x72ad9c)
NFS4_AT(g_img_fill_a, 0x72ada0)
NFS4_AT(g_img_fill_b, 0x72ada4)
NFS4_AT(g_img_frame, 0x72ada8)
NFS4_AT(g_img_edge_bot, 0x72adac)
NFS4_AT(g_img_edge_top, 0x72adb0)
NFS4_AT(g_img_anim, 0x72adb4)
NFS4_AT(g_anim_frame, 0x72adf4)
NFS4_AT(g_bar_color2, 0x72adf8)
NFS4_AT(g_msg_ptrs, 0x72ae00)
NFS4_AT(DAT_0072ae04, 0x72ae04)
NFS4_AT(DAT_0072ae0c, 0x72ae0c)
NFS4_AT(DAT_0072ae10, 0x72ae10)
NFS4_AT(DAT_0072ae18, 0x72ae18)
NFS4_AT(DAT_0072ae20, 0x72ae20)
NFS4_AT(g_results_flag10, 0x72af20)
NFS4_AT(g_cur_sheet, 0x72af24)
NFS4_AT(g_career_msg_ptr, 0x72af28)
NFS4_AT(g_career_msg_end, 0x72af2c)
NFS4_AT(g_career_msg_buf, 0x72af50)
NFS4_AT(g_sheet_summary, 0x72b350)
NFS4_AT(g_sheet_toggle, 0x72b354)
NFS4_AT(g_sheet_cascade, 0x72b358)
NFS4_AT(g_sheet_hp, 0x72b35c)
NFS4_AT(g_sheet_records, 0x72b360)
NFS4_AT(g_sheet_tourn, 0x72b364)
NFS4_AT(g_sheet_cop, 0x72b368)
NFS4_AT(g_sheet_perf, 0x72b36c)
NFS4_AT(g_speech_flags, 0x72b370)
NFS4_AT(DAT_0072b3d8, 0x72b3d8)
NFS4_AT(DAT_0072b3e0, 0x72b3e0)
NFS4_AT(g_rec_file, 0x72b3e4)
NFS4_AT(g_rec_table, 0x72b3e8)
NFS4_AT(g_rec_best, 0x72b3ec)
NFS4_AT(g_img_weel, 0x72b3f0)
NFS4_AT(g_img_badg, 0x72b3f2)
NFS4_AT(g_rec_rank, 0x72b3f4)
NFS4_AT(g_rec_key, 0x72b408)
NFS4_AT(g_rec_track, 0x72b40c)
NFS4_AT(g_rec_variant, 0x72b410)
NFS4_AT(g_rec_delbtn, 0x72b418)
NFS4_AT(DAT_0072b420, 0x72b420)
NFS4_AT(DAT_0072b428, 0x72b428)
NFS4_AT(DAT_0072b448, 0x72b448)
NFS4_AT(DAT_0072b44c, 0x72b44c)
NFS4_AT(g_fe_repair_car_rec, 0x72b450)
NFS4_AT(DAT_0072b4f8, 0x72b4f8)
NFS4_AT(DAT_0072b508, 0x72b508)
NFS4_AT(DAT_0072b548, 0x72b548)
NFS4_AT(DAT_0072b54c, 0x72b54c)
NFS4_AT(DAT_0072b550, 0x72b550)
NFS4_AT(DAT_0072b554, 0x72b554)
NFS4_AT(DAT_0072b558, 0x72b558)
NFS4_AT(DAT_0072b55c, 0x72b55c)
NFS4_AT(DAT_0072b560, 0x72b560)
NFS4_AT(DAT_0072b564, 0x72b564)
NFS4_AT(DAT_0072b568, 0x72b568)
NFS4_AT(DAT_0072b56c, 0x72b56c)
NFS4_AT(DAT_0072b570, 0x72b570)
NFS4_AT(DAT_0072b574, 0x72b574)
NFS4_AT(DAT_0072b578, 0x72b578)
NFS4_AT(DAT_0072b57c, 0x72b57c)
NFS4_AT(DAT_0072b580, 0x72b580)
NFS4_AT(DAT_0072b584, 0x72b584)
NFS4_AT(DAT_0072b588, 0x72b588)
NFS4_AT(DAT_0072b58c, 0x72b58c)
NFS4_AT(DAT_0072b590, 0x72b590)
NFS4_AT(DAT_0072b594, 0x72b594)
NFS4_AT(DAT_0072b598, 0x72b598)
NFS4_AT(DAT_0072b59c, 0x72b59c)
NFS4_AT(DAT_0072b5a0, 0x72b5a0)
NFS4_AT(DAT_0072b5a4, 0x72b5a4)
NFS4_AT(DAT_0072b5a8, 0x72b5a8)
NFS4_AT(g_fe_last_scancode, 0x72b5ac)
NFS4_AT(g_fe_last_ascii, 0x72b5b0)
NFS4_AT(g_last_key, 0x72b5b4)
NFS4_AT(g_gl_dblclick, 0x72b5b8)
NFS4_AT(g_fe_cur_font, 0x72b5bc)
NFS4_AT(DAT_0072b5c0, 0x72b5c0)
NFS4_AT(DAT_0072b5c4, 0x72b5c4)
NFS4_AT(DAT_0072b5c8, 0x72b5c8)
NFS4_AT(DAT_0072b5cc, 0x72b5cc)
NFS4_AT(DAT_0072b5d0, 0x72b5d0)
NFS4_AT(g_fe_block_arrows, 0x72b5d4)
NFS4_AT(DAT_0072b5d8, 0x72b5d8)
NFS4_AT(DAT_0072b5dc, 0x72b5dc)
NFS4_AT(DAT_0072b640, 0x72b640)
NFS4_AT(DAT_0072b644, 0x72b644)
NFS4_AT(DAT_0072b64c, 0x72b64c)
NFS4_AT(DAT_0072b650, 0x72b650)
NFS4_AT(DAT_0072b654, 0x72b654)
NFS4_AT(DAT_0072b65c, 0x72b65c)
NFS4_AT(DAT_0072b664, 0x72b664)
NFS4_AT(DAT_0072b668, 0x72b668)
NFS4_AT(DAT_0072b66c, 0x72b66c)
NFS4_AT(DAT_0072b670, 0x72b670)
NFS4_AT(DAT_0072b674, 0x72b674)
NFS4_AT(DAT_0072b678, 0x72b678)
NFS4_AT(DAT_0072b680, 0x72b680)
NFS4_AT(DAT_0072b684, 0x72b684)
NFS4_AT(DAT_0072b68c, 0x72b68c)
NFS4_AT(DAT_0072b690, 0x72b690)
NFS4_AT(DAT_0072b698, 0x72b698)
NFS4_AT(DAT_0072b69c, 0x72b69c)
NFS4_AT(DAT_0072b6a4, 0x72b6a4)
NFS4_AT(DAT_0072b6a8, 0x72b6a8)
NFS4_AT(DAT_0072b6bc, 0x72b6bc)
NFS4_AT(DAT_0072b6d0, 0x72b6d0)
NFS4_AT(DAT_0072b6d4, 0x72b6d4)
NFS4_AT(DAT_0072b6dc, 0x72b6dc)
NFS4_AT(DAT_0072b6e0, 0x72b6e0)
NFS4_AT(DAT_0072b6e4, 0x72b6e4)
NFS4_AT(DAT_0072b6f0, 0x72b6f0)
NFS4_AT(DAT_0072b6f4, 0x72b6f4)
NFS4_AT(DAT_0072b6f8, 0x72b6f8)
NFS4_AT(DAT_0072b6fc, 0x72b6fc)
NFS4_AT(g_namebuf, 0x72b700)
NFS4_AT(DAT_0072b800, 0x72b800)
NFS4_AT(DAT_0072b810, 0x72b810)
NFS4_AT(DAT_0072b814, 0x72b814)
NFS4_AT(g_cmpclass, 0x72b818)
NFS4_AT(DAT_0072b81c, 0x72b81c)
NFS4_AT(DAT_0072b820, 0x72b820)
NFS4_AT(DAT_0072b824, 0x72b824)
NFS4_AT(g_fe_scene_name, 0x72b828)
NFS4_AT(g_scenecar, 0x72b82c)
NFS4_AT(g_scenecar2, 0x72b830)
NFS4_AT(g_statpage, 0x72b834)
NFS4_AT(DAT_0072b838, 0x72b838)
NFS4_AT(DAT_0072b83c, 0x72b83c)
NFS4_AT(DAT_0072b844, 0x72b844)
NFS4_AT(g_cmpcar1, 0x72b848)
NFS4_AT(g_cmpcar2, 0x72b84c)
NFS4_AT(DAT_0072b850, 0x72b850)
NFS4_AT(DAT_0072b854, 0x72b854)
NFS4_AT(DAT_0072b858, 0x72b858)
NFS4_AT(DAT_0072b85c, 0x72b85c)
NFS4_AT(DAT_0072b860, 0x72b860)
NFS4_AT(DAT_0072b864, 0x72b864)
NFS4_AT(DAT_0072b868, 0x72b868)
NFS4_AT(DAT_0072b86c, 0x72b86c)
NFS4_AT(DAT_0072b870, 0x72b870)
NFS4_AT(DAT_0072b874, 0x72b874)
NFS4_AT(DAT_0072b878, 0x72b878)
NFS4_AT(DAT_0072b880, 0x72b880)
NFS4_AT(DAT_0072b900, 0x72b900)
NFS4_AT(DAT_0072b980, 0x72b980)
NFS4_AT(g_fe_racers, 0x72b984)
NFS4_AT(g_fe_racer_count, 0x741404)
NFS4_AT(g_racer_count1, 0x741408)
NFS4_AT(g_hp_stage, 0x74140c)
NFS4_AT(g_msg_id, 0x741410)
NFS4_AT(DAT_00741414, 0x741414)
NFS4_AT(DAT_00741418, 0x741418)
NFS4_AT(DAT_0074141c, 0x74141c)
NFS4_AT(DAT_00741420, 0x741420)
NFS4_AT(DAT_00741424, 0x741424)
NFS4_AT(DAT_00741428, 0x741428)
NFS4_AT(g_angle, 0x74142c)
NFS4_AT(g_pg_id, 0x741430)
NFS4_AT(g_pg_u, 0x741438)
NFS4_AT(g_pg_v, 0x741440)
NFS4_AT(g_pg_x1, 0x741448)
NFS4_AT(g_pg_y1, 0x741450)
NFS4_AT(g_img_slot, 0x741458)
NFS4_AT(g_flag_slot, 0x74145a)
NFS4_AT(g_fade_val, 0x741464)
NFS4_AT(g_fade_state, 0x741468)
NFS4_AT(DAT_0074146c, 0x74146c)
NFS4_AT(DAT_00741470, 0x741470)
NFS4_AT(g_event_shown, 0x741474)
NFS4_AT(DAT_00741478, 0x741478)
NFS4_AT(DAT_0074147c, 0x74147c)
NFS4_AT(g_dpad_img_a, 0x741480)
NFS4_AT(g_dpad_img_b, 0x7414a4)
NFS4_AT(g_dpad_base, 0x7414c8)
NFS4_AT(g_dpad_active, 0x7414cc)
NFS4_AT(g_msgbuf, 0x7414d0)
NFS4_AT(g_trans_time, 0x7419d0)
NFS4_AT(g_pulse_next, 0x7419d4)
NFS4_AT(g_dd_lastscroll, 0x7419d8)
NFS4_AT(g_pd_lastscroll, 0x7419dc)
NFS4_AT(g_pl_opensel, 0x7419e0)
NFS4_AT(g_trans_state, 0x7419e4)
NFS4_AT(g_img_7419e8, 0x7419e8)
NFS4_AT(g_img_7419ea, 0x7419ea)
NFS4_AT(g_layout_flag, 0x7419ec)
NFS4_AT(g_focus_flag, 0x7419f0)
NFS4_AT(g_pulse_phase, 0x7419f4)
NFS4_AT(g_gl_lastclick, 0x7419f8)
NFS4_AT(g_gl_lastitem, 0x7419fc)
NFS4_AT(DAT_00741a00, 0x741a00)
NFS4_AT(DAT_00741a04, 0x741a04)
NFS4_AT(DAT_00741a08, 0x741a08)
NFS4_AT(DAT_00741a40, 0x741a40)
NFS4_AT(DAT_00741a44, 0x741a44)
NFS4_AT(DAT_00741a48, 0x741a48)
NFS4_AT(DAT_00741a4c, 0x741a4c)
NFS4_AT(DAT_00741a50, 0x741a50)
NFS4_AT(DAT_00741a54, 0x741a54)
NFS4_AT(DAT_00741a58, 0x741a58)
NFS4_AT(g_name_go, 0x741a60)
NFS4_AT(g_name_trk, 0x741a70)
NFS4_AT(g_name_car, 0x741a80)
NFS4_AT(g_sel_car, 0x741b80)
NFS4_AT(DAT_00741b84, 0x741b84)
NFS4_AT(DAT_00741b88, 0x741b88)
NFS4_AT(DAT_00741b8c, 0x741b8c)
NFS4_AT(DAT_00741b90, 0x741b90)
NFS4_AT(DAT_00741b94, 0x741b94)
NFS4_AT(DAT_00741b98, 0x741b98)
NFS4_AT(DAT_00741b9c, 0x741b9c)
NFS4_AT(g_car3d_tex_256, 0x741ba8)
NFS4_AT(g_car3d_car_tex, 0x741bac)
NFS4_AT(DAT_00741bb0, 0x741bb0)
NFS4_AT(g_car3d_exhaust_tex, 0x741bb4)
NFS4_AT(g_glow_handle, 0x741bb8)
NFS4_AT(g_car3d_glow_tex, 0x741bbc)
NFS4_AT(DAT_00741bc0, 0x741bc0)
NFS4_AT(DAT_00741bc4, 0x741bc4)
NFS4_AT(DAT_00741bc8, 0x741bc8)
NFS4_AT(g_car3d_3dobj_archive, 0x741bcc)
NFS4_AT(g_bd0, 0x741bd0)
NFS4_AT(DAT_00741bd4, 0x741bd4)
NFS4_AT(DAT_00741bd8, 0x741bd8)
NFS4_AT(DAT_00741bdc, 0x741bdc)
NFS4_AT(DAT_00741be0, 0x741be0)
NFS4_AT(DAT_00741bf0, 0x741bf0)
NFS4_AT(DAT_00741c10, 0x741c10)
NFS4_AT(DAT_00741c30, 0x741c30)
NFS4_AT(DAT_00741c70, 0x741c70)
NFS4_AT(g_fog_amount, 0x741cb0)
NFS4_AT(g_fog_color, 0x741cb4)
NFS4_AT(g_ffb_kick_cd, 0x741cc0)
NFS4_AT(g_ffb_dev, 0x741cc4)
NFS4_AT(g_ffb_car, 0x741cc8)
NFS4_AT(g_ffb_airborne, 0x741ccc)
NFS4_AT(g_ffb_lowpoint, 0x741cd0)
NFS4_AT(DAT_00741cd4, 0x741cd4)
NFS4_AT(g_ffb_vib_active, 0x741d54)
NFS4_AT(g_ffb_vib_type, 0x741d58)
NFS4_AT(g_ffb_vib_mag, 0x741d5c)
NFS4_AT(g_ffb_jolt_timer, 0x741d60)
NFS4_AT(g_ffb_cond_active, 0x741d64)
NFS4_AT(g_ffb_surface, 0x741d68)
NFS4_AT(g_ffb_kick_limit, 0x741d6c)
NFS4_AT(g_config_defaulted, 0x741d70)
NFS4_AT(DAT_00741d74, 0x741d74)
NFS4_AT(DAT_00741d78, 0x741d78)
NFS4_AT(DAT_00741d7c, 0x741d7c)
NFS4_AT(DAT_00741d80, 0x741d80)
NFS4_AT(DAT_00741d84, 0x741d84)
NFS4_AT(g_used_tables, 0x741d88)
NFS4_AT(DAT_00742188, 0x742188)
NFS4_AT(DAT_00742198, 0x742198)
NFS4_AT(DAT_007421a8, 0x7421a8)
NFS4_AT(g_rec_buf, 0x7421b0)
NFS4_AT(g_last_rec, 0x743a54)
NFS4_AT(g_rec_array, 0x743a58)
NFS4_AT(g_loaded_hdr, 0x782ed8)
NFS4_AT(g_loaded_count, 0x78477c)
NFS4_AT(g_loaded_array, 0x784780)
NFS4_AT(g_loaded_flag, 0x7c3c00)
NFS4_AT(g_backup_hdr, 0x7c3c04)
NFS4_AT(DAT_007c3c08, 0x7c3c08)
NFS4_AT(DAT_007c3c0c, 0x7c3c0c)
NFS4_AT(g_lang, 0x7c3c10)
NFS4_AT(DAT_007c3c14, 0x7c3c14)
NFS4_AT(g_islan, 0x7c3c18)
NFS4_AT(DAT_007c3c1c, 0x7c3c1c)
NFS4_AT(g_password, 0x7c3c3c)
NFS4_AT(g_port, 0x7c3c48)
NFS4_AT(g_modem, 0x7c3c4c)
NFS4_AT(g_phone, 0x7c3c50)
NFS4_AT(g_addr, 0x7c3c6e)
NFS4_AT(g_cam_slot0, 0x7c3c98)
NFS4_AT(g_cam_slot1, 0x7c3c9c)
NFS4_AT(g_cam_slot2, 0x7c3ca0)
NFS4_AT(g_cam_slot3, 0x7c3ca4)
NFS4_AT(g_cycle_modes, 0x7c3ca8)
NFS4_AT(DAT_007c3cac, 0x7c3cac)
NFS4_AT(g_mode_enabled, 0x7c3cb0)
NFS4_AT(DAT_007c3cb4, 0x7c3cb4)
NFS4_AT(DAT_007c3cb8, 0x7c3cb8)
NFS4_AT(DAT_007c3cbc, 0x7c3cbc)
NFS4_AT(g_cr_paused, 0x7c3cc0)
NFS4_AT(g_cr_enabled, 0x7c3cc4)
NFS4_AT(g_cr_scroll, 0x7c3cc8)
NFS4_AT(g_ui_credits_index, 0x7c3ccc)
NFS4_AT(DAT_007c3cd0, 0x7c3cd0)
NFS4_AT(DAT_007c3cd8, 0x7c3cd8)
NFS4_AT(g_audio_opt_a, 0x7c3cdc)
NFS4_AT(g_audio_opt_b, 0x7c3ce0)
NFS4_AT(g_cd_mode, 0x7c3ce4)
NFS4_AT(g_audio_game_track, 0x7c3ce8)
NFS4_AT(g_audio_cd_track_game, 0x7c3cec)
NFS4_AT(g_music_vol, 0x7c3cf0)
NFS4_AT(g_audio_menu_state, 0x7c3cf4)
NFS4_AT(g_audio_cd_track_menu, 0x7c3cf8)
NFS4_AT(g_audio_music_vol_b, 0x7c3cfc)
NFS4_AT(g_sfx_volume, 0x7c3d00)
NFS4_AT(g_set_vol_d04, 0x7c3d04)
NFS4_AT(g_set_vol_d08, 0x7c3d08)
NFS4_AT(g_audio_out_mode, 0x7c3d0c)
NFS4_AT(g_cardb_audio_slot_a, 0x7c3d10)
NFS4_AT(g_audio_slot_b, 0x7c3d14)
NFS4_AT(g_audio_slot_c, 0x7c3d18)
NFS4_AT(DAT_007c3d1c, 0x7c3d1c)
NFS4_AT(DAT_007c3d20, 0x7c3d20)
NFS4_AT(g_sel_w, 0x7c3d24)
NFS4_AT(g_sel_h, 0x7c3d28)
NFS4_AT(DAT_007c3d2c, 0x7c3d2c)
NFS4_AT(DAT_007c3d30, 0x7c3d30)
NFS4_AT(DAT_007c3d34, 0x7c3d34)
NFS4_AT(g_flag_7c3d38, 0x7c3d38)
NFS4_AT(g_cfg_7c3d3c, 0x7c3d3c)
NFS4_AT(DAT_007c3d40, 0x7c3d40)
NFS4_AT(g_glow_disable, 0x7c3d44)
NFS4_AT(g_cfg_7c3d48, 0x7c3d48)
NFS4_AT(DAT_007c3d4c, 0x7c3d4c)
NFS4_AT(g_fov_mode, 0x7c3d50)
NFS4_AT(g_buffers, 0x7c3d54)
NFS4_AT(DAT_007c3d58, 0x7c3d58)
NFS4_AT(g_fov_wide, 0x7c3d5c)
NFS4_AT(g_state_2e, 0x7c3d60)
NFS4_AT(g_cfg_7c3d64, 0x7c3d64)
NFS4_AT(g_hud_view_state, 0x7c3d68)
NFS4_AT(g_hud_mode, 0x7c3d6c)
NFS4_AT(rs_cfg_3d70, 0x7c3d70)
NFS4_AT(DAT_007c3d74, 0x7c3d74)
NFS4_AT(DAT_007c3d78, 0x7c3d78)
NFS4_AT(DAT_007c3d7c, 0x7c3d7c)
NFS4_AT(g_view_ok, 0x7c3d80)
NFS4_AT(DAT_007c3d84, 0x7c3d84)
NFS4_AT(DAT_007c3d88, 0x7c3d88)
NFS4_AT(DAT_007c3db0, 0x7c3db0)
NFS4_AT(DAT_007c3db4, 0x7c3db4)
NFS4_AT(DAT_007c3db8, 0x7c3db8)
NFS4_AT(rs_cam_cfg, 0x7c3dc0)
NFS4_AT(g_hud_p1, 0x7c3dc8)
NFS4_AT(DAT_007c3dcc, 0x7c3dcc)
NFS4_AT(DAT_007c3dd8, 0x7c3dd8)
NFS4_AT(DAT_007c3ddc, 0x7c3ddc)
NFS4_AT(DAT_007c3de4, 0x7c3de4)
NFS4_AT(DAT_007c3de8, 0x7c3de8)
NFS4_AT(DAT_007c3e10, 0x7c3e10)
NFS4_AT(DAT_007c3e14, 0x7c3e14)
NFS4_AT(DAT_007c3e20, 0x7c3e20)
NFS4_AT(g_hud_p2, 0x7c3e28)
NFS4_AT(DAT_007c3e2c, 0x7c3e2c)
NFS4_AT(DAT_007c3e38, 0x7c3e38)
NFS4_AT(DAT_007c3e3c, 0x7c3e3c)
NFS4_AT(DAT_007c3e44, 0x7c3e44)
NFS4_AT(DAT_007c3e48, 0x7c3e48)
NFS4_AT(DAT_007c3e70, 0x7c3e70)
NFS4_AT(DAT_007c3e74, 0x7c3e74)
NFS4_AT(g_dev_base, 0x7c3e88)
NFS4_AT(DAT_007c3e8c, 0x7c3e8c)
NFS4_AT(g_master_val, 0x7c3ecc)
NFS4_AT(g_ffb_set_kick, 0x7c4708)
NFS4_AT(g_ffb_set_surf, 0x7c470c)
NFS4_AT(g_ffb_set_rpm, 0x7c4710)
NFS4_AT(g_ffb_set_cond_a, 0x7c4714)
NFS4_AT(g_ffb_set_cond_b, 0x7c4718)
NFS4_AT(g_joy_ndev, 0x7c471c)
NFS4_AT(DAT_007c4720, 0x7c4720)
NFS4_AT(g_settings_1p, 0x7c4724)
NFS4_AT(g_settings_2p, 0x7c4770)
NFS4_AT(g_settings_2p_b, 0x7c47bc)
NFS4_AT(g_final_unlock, 0x7c4808)
NFS4_AT(DAT_007c480c, 0x7c480c)
NFS4_AT(g_s_mask_4810, 0x7c4810)
NFS4_AT(g_s_mask_4818, 0x7c4818)
NFS4_AT(g_s_mask_4824, 0x7c4824)
NFS4_AT(g_hp_table, 0x7c4830)
NFS4_AT(g_best_lap, 0x7c4b28)
NFS4_AT(g_gamename, 0x7c4b30)
NFS4_AT(DAT_007c4b3c, 0x7c4b3c)
NFS4_AT(g_cur_caridx, 0x7c4b40)
NFS4_AT(DAT_007c4b44, 0x7c4b44)
NFS4_AT(cl_my_flag48, 0x7c4b48)
NFS4_AT(g_s_val_b4c, 0x7c4b4c)
NFS4_AT(cl_my_col0, 0x7c4b50)
NFS4_AT(cl_my_col1, 0x7c4b51)
NFS4_AT(cl_my_col2, 0x7c4b52)
NFS4_AT(cl_my_col3, 0x7c4b53)
NFS4_AT(g_stat_a, 0x7c4b54)
NFS4_AT(DAT_007c4b58, 0x7c4b58)
NFS4_AT(DAT_007c4b5c, 0x7c4b5c)
NFS4_AT(g_confirm_a, 0x7c4b60)
NFS4_AT(g_sel_data_p1, 0x7c4b64)
NFS4_AT(g_player_id, 0x7c4b80)
NFS4_AT(g_name2, 0x7c4b84)
NFS4_AT(g_s_carsel2, 0x7c4b94)
NFS4_AT(DAT_007c4b9c, 0x7c4b9c)
NFS4_AT(g_s_val_ba0, 0x7c4ba0)
NFS4_AT(DAT_007c4ba4, 0x7c4ba4)
NFS4_AT(DAT_007c4ba5, 0x7c4ba5)
NFS4_AT(DAT_007c4ba6, 0x7c4ba6)
NFS4_AT(DAT_007c4ba7, 0x7c4ba7)
NFS4_AT(g_stat_b, 0x7c4ba8)
NFS4_AT(DAT_007c4bac, 0x7c4bac)
NFS4_AT(DAT_007c4bb0, 0x7c4bb0)
NFS4_AT(g_confirm_b, 0x7c4bb4)
NFS4_AT(g_sel_data_p2, 0x7c4bb8)
NFS4_AT(DAT_007c4bd8, 0x7c4bd8)
NFS4_AT(DAT_007c4bdc, 0x7c4bdc)
NFS4_AT(DAT_007c4be0, 0x7c4be0)
NFS4_AT(g_net, 0x7c4be4)
NFS4_AT(g_be8, 0x7c4be8)
NFS4_AT(g_conntype, 0x7c4bec)
NFS4_AT(g_rand_seed, 0x7c4bf0)
NFS4_AT(g_trackmode, 0x7c4bf4)
NFS4_AT(g_ko_ev_b, 0x7c4bf8)
NFS4_AT(g_t_bfa, 0x7c4bfa)
NFS4_AT(g_t_c1a, 0x7c4c1a)
NFS4_AT(g_ko_ev_a, 0x7c4c3a)
NFS4_AT(g_t_c3c, 0x7c4c3c)
NFS4_AT(g_t_c5c, 0x7c4c5c)
NFS4_AT(g_t_c7c, 0x7c4c7c)
NFS4_AT(g_opt_c9c, 0x7c4c9c)
NFS4_AT(g_lap_mode, 0x7c4ca0)
NFS4_AT(g_pursuit, 0x7c4ca4)
NFS4_AT(DAT_007c4ca8, 0x7c4ca8)
NFS4_AT(DAT_007c4cac, 0x7c4cac)
NFS4_AT(DAT_007c4cb0, 0x7c4cb0)
NFS4_AT(DAT_007c4cb1, 0x7c4cb1)
NFS4_AT(g_net_byte, 0x7c4cb2)
NFS4_AT(DAT_007c4cb3, 0x7c4cb3)
NFS4_AT(g_cb4, 0x7c4cb4)
NFS4_AT(g_cb8, 0x7c4cb8)
NFS4_AT(g_cbc, 0x7c4cbc)
NFS4_AT(g_cc0, 0x7c4cc0)
NFS4_AT(g_cc4, 0x7c4cc4)
NFS4_AT(g_tune_nitro, 0x7c4cc8)
NFS4_AT(g_rbody_sim_flag, 0x7c4ccc)
NFS4_AT(DAT_007c4cd0, 0x7c4cd0)
NFS4_AT(g_damage_mode, 0x7c4cd4)
NFS4_AT(g_hp_mode, 0x7c4cd8)
NFS4_AT(g_cur_carid, 0x7c4cdc)
NFS4_AT(g_tier_id, 0x7c4ce0)
NFS4_AT(g_track, 0x7c4ce4)
NFS4_AT(g_opt_ce8, 0x7c4ce8)
NFS4_AT(g_lap_count, 0x7c4cec)
NFS4_AT(g_reverse_dir, 0x7c4cf0)
NFS4_AT(g_mirror, 0x7c4cf4)
NFS4_AT(g_opt_mir, 0x7c4cf8)
NFS4_AT(g_opt_dir, 0x7c4cfc)
NFS4_AT(g_opt_d00, 0x7c4d00)
NFS4_AT(g_opt_d04, 0x7c4d04)
NFS4_AT(g_opt_d0c, 0x7c4d0c)
NFS4_AT(g_opt_d10, 0x7c4d10)
NFS4_AT(g_mode_d14, 0x7c4d14)
NFS4_AT(g_mode_d18, 0x7c4d18)
NFS4_AT(g_level_min, 0x7c4d1c)
NFS4_AT(g_level_max, 0x7c4d20)
NFS4_AT(g_local_slot, 0x7c4d24)
NFS4_AT(g_local_slot2, 0x7c4d28)
NFS4_AT(DAT_007c4d2c, 0x7c4d2c)
NFS4_AT(g_flags_d30, 0x7c4d30)
NFS4_AT(DAT_007c4d34, 0x7c4d34)
NFS4_AT(g_opt_d38, 0x7c4d38)
NFS4_AT(g_d4d3c, 0x7c4d3c)
NFS4_AT(g_net_flag_7c4d40, 0x7c4d40)
NFS4_AT(g_cdb_racer_count, 0x7c4d44)
NFS4_AT(g_net_slots, 0x7c4d48)
NFS4_AT(g_ai_car_limit, 0x7c4d4c)
NFS4_AT(DAT_007c4d50, 0x7c4d50)
NFS4_AT(g_ai_car_count, 0x7c4d54)
NFS4_AT(DAT_007c4d58, 0x7c4d58)
NFS4_AT(g_num_traffic, 0x7c4d5c)
NFS4_AT(g_num_copters, 0x7c4d60)
NFS4_AT(g_racer_setups, 0x7c4d64)
NFS4_AT(g_start_order, 0x7c5464)
NFS4_AT(DAT_007c54a8, 0x7c54a8)
NFS4_AT(DAT_007c54ac, 0x7c54ac)
NFS4_AT(DAT_007c54b0, 0x7c54b0)
NFS4_AT(DAT_007c54b4, 0x7c54b4)
NFS4_AT(DAT_007c54b8, 0x7c54b8)
NFS4_AT(DAT_007c54bc, 0x7c54bc)
NFS4_AT(DAT_007c54c0, 0x7c54c0)
NFS4_AT(DAT_007c5ae8, 0x7c5ae8)
NFS4_AT(DAT_007c6010, 0x7c6010)
NFS4_AT(DAT_007c60a0, 0x7c60a0)
NFS4_AT(DAT_007c72a0, 0x7c72a0)
NFS4_AT(DAT_007c84a0, 0x7c84a0)
NFS4_AT(DAT_007c84a4, 0x7c84a4)
NFS4_AT(DAT_007c84a8, 0x7c84a8)
NFS4_AT(DAT_007c84ac, 0x7c84ac)
NFS4_AT(DAT_007c84b0, 0x7c84b0)
NFS4_AT(DAT_007c84b4, 0x7c84b4)
NFS4_AT(DAT_007c84b8, 0x7c84b8)
NFS4_AT(DAT_007c84bc, 0x7c84bc)
NFS4_AT(DAT_007c84c0, 0x7c84c0)
NFS4_AT(DAT_007c84c1, 0x7c84c1)
NFS4_AT(DAT_007c84c2, 0x7c84c2)
NFS4_AT(DAT_007c84c4, 0x7c84c4)
NFS4_AT(DAT_007c84c5, 0x7c84c5)
NFS4_AT(DAT_007c84c6, 0x7c84c6)
NFS4_AT(DAT_007c84c8, 0x7c84c8)
NFS4_AT(DAT_007c84c9, 0x7c84c9)
NFS4_AT(DAT_007c84ca, 0x7c84ca)
NFS4_AT(DAT_007c84cc, 0x7c84cc)
NFS4_AT(DAT_007c84cd, 0x7c84cd)
NFS4_AT(DAT_007c84ce, 0x7c84ce)
NFS4_AT(DAT_007c84d0, 0x7c84d0)
NFS4_AT(DAT_007c850c, 0x7c850c)
NFS4_AT(DAT_007c8510, 0x7c8510)
NFS4_AT(DAT_007c8511, 0x7c8511)
NFS4_AT(DAT_007c8512, 0x7c8512)
NFS4_AT(DAT_007c8514, 0x7c8514)
NFS4_AT(DAT_007c8515, 0x7c8515)
NFS4_AT(DAT_007c8516, 0x7c8516)
NFS4_AT(DAT_007c8518, 0x7c8518)
NFS4_AT(DAT_007c851c, 0x7c851c)
NFS4_AT(DAT_007c857c, 0x7c857c)
NFS4_AT(DAT_007c8580, 0x7c8580)
NFS4_AT(DAT_007c8584, 0x7c8584)
NFS4_AT(DAT_007c8588, 0x7c8588)
NFS4_AT(DAT_007c858c, 0x7c858c)
NFS4_AT(DAT_007c8590, 0x7c8590)
NFS4_AT(DAT_007c8594, 0x7c8594)
NFS4_AT(DAT_007c8598, 0x7c8598)
NFS4_AT(DAT_007c859c, 0x7c859c)
NFS4_AT(DAT_007c85a0, 0x7c85a0)
NFS4_AT(DAT_007c85a4, 0x7c85a4)
NFS4_AT(DAT_007c85a8, 0x7c85a8)
NFS4_AT(DAT_007c85ac, 0x7c85ac)
NFS4_AT(DAT_007c85b8, 0x7c85b8)
NFS4_AT(DAT_007c85bc, 0x7c85bc)
NFS4_AT(DAT_007c85c0, 0x7c85c0)
NFS4_AT(DAT_007c85c4, 0x7c85c4)
NFS4_AT(DAT_007c85c8, 0x7c85c8)
NFS4_AT(DAT_007c85cc, 0x7c85cc)
NFS4_AT(DAT_007c85d0, 0x7c85d0)
NFS4_AT(DAT_007c85d4, 0x7c85d4)
NFS4_AT(DAT_007c85d8, 0x7c85d8)
NFS4_AT(DAT_007c85dc, 0x7c85dc)
NFS4_AT(g_sky_lightning_chance, 0x7c85e0)
NFS4_AT(g_sky_lightning_interval, 0x7c85e4)
NFS4_AT(DAT_007c85e8, 0x7c85e8)
NFS4_AT(DAT_007c85ec, 0x7c85ec)
NFS4_AT(DAT_007c85ed, 0x7c85ed)
NFS4_AT(DAT_007c85ee, 0x7c85ee)
NFS4_AT(DAT_007c85f0, 0x7c85f0)
NFS4_AT(DAT_007c85f4, 0x7c85f4)
NFS4_AT(DAT_007c85f8, 0x7c85f8)
NFS4_AT(g_sky_sun_loaded, 0x7c8a78)
NFS4_AT(DAT_007c8a7c, 0x7c8a7c)
NFS4_AT(DAT_007c8a80, 0x7c8a80)
NFS4_AT(DAT_007c8a84, 0x7c8a84)
NFS4_AT(DAT_007c8a88, 0x7c8a88)
NFS4_AT(DAT_007c8a8c, 0x7c8a8c)
NFS4_AT(DAT_007c8a90, 0x7c8a90)
NFS4_AT(DAT_007c8a94, 0x7c8a94)
NFS4_AT(DAT_007c8a98, 0x7c8a98)
NFS4_AT(DAT_007c8a9c, 0x7c8a9c)
NFS4_AT(g_sky_sun_in_front, 0x7c8aa0)
NFS4_AT(DAT_007c8aa4, 0x7c8aa4)
NFS4_AT(DAT_007c8aa8, 0x7c8aa8)
NFS4_AT(DAT_007c8aac, 0x7c8aac)
NFS4_AT(DAT_007c8ab0, 0x7c8ab0)
NFS4_AT(DAT_007c8ab4, 0x7c8ab4)
NFS4_AT(DAT_007c8ab8, 0x7c8ab8)
NFS4_AT(DAT_007c8abc, 0x7c8abc)
NFS4_AT(DAT_007c8ac0, 0x7c8ac0)
NFS4_AT(DAT_007c8ac1, 0x7c8ac1)
NFS4_AT(DAT_007c8ac2, 0x7c8ac2)
NFS4_AT(DAT_007c8ac4, 0x7c8ac4)
NFS4_AT(DAT_007c8ad0, 0x7c8ad0)
NFS4_AT(DAT_007c8adc, 0x7c8adc)
NFS4_AT(DAT_007c8b20, 0x7c8b20)
NFS4_AT(g_bg_b, 0x7c8b64)
NFS4_AT(g_bg_g, 0x7c8b65)
NFS4_AT(g_bg_r, 0x7c8b66)
NFS4_AT(DAT_007c8b67, 0x7c8b67)
NFS4_AT(DAT_007c8b68, 0x7c8b68)
NFS4_AT(DAT_007c9354, 0x7c9354)
NFS4_AT(DAT_007c9b40, 0x7c9b40)
NFS4_AT(DAT_007cb060, 0x7cb060)
NFS4_AT(DAT_007cb064, 0x7cb064)
NFS4_AT(DAT_007cb068, 0x7cb068)
NFS4_AT(g_scale_title, 0x7cb06c)
NFS4_AT(g_scale_a, 0x7cb070)
NFS4_AT(g_scale_b, 0x7cb074)
NFS4_AT(g_scale_msg, 0x7cb078)
NFS4_AT(mm_b07c, 0x7cb07c)
NFS4_AT(mm_b080, 0x7cb080)
NFS4_AT(DAT_007cb084, 0x7cb084)
NFS4_AT(mm_b088, 0x7cb088)
NFS4_AT(mm_b08c, 0x7cb08c)
NFS4_AT(DAT_007cb090, 0x7cb090)
NFS4_AT(DAT_007cb092, 0x7cb092)
NFS4_AT(g_tex_ui, 0x7cb094)
NFS4_AT(DAT_007cb09c, 0x7cb09c)
NFS4_AT(g_tex_default, 0x7cb0a0)
NFS4_AT(DAT_007cb0a8, 0x7cb0a8)
NFS4_AT(g_tex_alt, 0x7cb0ac)
NFS4_AT(DAT_007cb0b4, 0x7cb0b4)
NFS4_AT(mm_b0b8, 0x7cb0b8)
NFS4_AT(g_hud_layout_pos, 0x7cb0bc)
NFS4_AT(g_hud_layout_rects, 0x7cb0cc)
NFS4_AT(g_clip_t_u, 0x7cbabc)
NFS4_AT(g_clip_c, 0x7cbac0)
NFS4_AT(g_rects, 0x7cbac4)
NFS4_AT(g_dash_loaded, 0x7cbacc)
NFS4_AT(g_dash_model, 0x7cbad0)
NFS4_AT(DAT_007cbad4, 0x7cbad4)
NFS4_AT(DAT_007cbad8, 0x7cbad8)
NFS4_AT(g_dash_pix_off, 0x7cbadc)
NFS4_AT(g_dash_pix_on, 0x7ebadc)
NFS4_AT(DAT_0080badc, 0x80badc)
NFS4_AT(DAT_0080bae0, 0x80bae0)
NFS4_AT(DAT_0080bae4, 0x80bae4)
NFS4_AT(DAT_0080bae8, 0x80bae8)
NFS4_AT(DAT_0080baf0, 0x80baf0)
NFS4_AT(DAT_0080baf4, 0x80baf4)
NFS4_AT(DAT_0080baf8, 0x80baf8)
NFS4_AT(DAT_0080bafc, 0x80bafc)
NFS4_AT(DAT_0080bb00, 0x80bb00)
NFS4_AT(DAT_0080bb04, 0x80bb04)
NFS4_AT(DAT_0080bb08, 0x80bb08)
NFS4_AT(DAT_0080bb0f, 0x80bb0f)
NFS4_AT(DAT_0080bb10, 0x80bb10)
NFS4_AT(DAT_0080bb30, 0x80bb30)
NFS4_AT(DAT_0080e0b0, 0x80e0b0)
NFS4_AT(DAT_00810630, 0x810630)
NFS4_AT(DAT_00810638, 0x810638)
NFS4_AT(DAT_00810648, 0x810648)
NFS4_AT(g_hud_standings_count, 0x8108b8)
NFS4_AT(DAT_008108bc, 0x8108bc)
NFS4_AT(DAT_008108d4, 0x8108d4)
NFS4_AT(g_target_setup, 0x810a7c)
NFS4_AT(g_target_unk, 0x810a9c)
NFS4_AT(DAT_00810abc, 0x810abc)
NFS4_AT(DAT_00810ae0, 0x810ae0)
NFS4_AT(mm_pts, 0x810d3c)
NFS4_AT(mm_npts, 0x81153c)
NFS4_AT(mm_norm_scale, 0x811540)
NFS4_AT(mm_off_x, 0x811544)
NFS4_AT(mm_off_z, 0x811548)
NFS4_AT(mm_rect, 0x81154c)
NFS4_AT(mm_lines, 0x81156c)
NFS4_AT(mm_sin, 0x81a570)
NFS4_AT(mm_cos, 0x81a574)
NFS4_AT(mm_cx, 0x81a578)
NFS4_AT(mm_cy, 0x81a580)
NFS4_AT(mm_scale, 0x81a588)
NFS4_AT(g_car_colors, 0x81a590)
NFS4_AT(mm_clip_flag, 0x81a5d0)
NFS4_AT(mm_sz_5d8, 0x81a5d8)
NFS4_AT(mm_sz_5dc, 0x81a5dc)
NFS4_AT(mm_sz_5e0, 0x81a5e0)
NFS4_AT(mm_sz_5e4, 0x81a5e4)
NFS4_AT(mm_sz_5e8, 0x81a5e8)
NFS4_AT(mm_sz_5ec, 0x81a5ec)
NFS4_AT(mm_sz_5f0, 0x81a5f0)
NFS4_AT(mm_sz_5f4, 0x81a5f4)
NFS4_AT(mm_sz_5f8, 0x81a5f8)
NFS4_AT(mm_sz_5fc, 0x81a5fc)
NFS4_AT(mm_click_n, 0x81a600)
NFS4_AT(mm_click, 0x81a608)
NFS4_AT(mm_saved_mode, 0x81a888)
NFS4_AT(mm_saved_enable, 0x81a88c)
NFS4_AT(g_repeat_count, 0x81a890)
NFS4_AT(g_in_dword, 0x81a891)
NFS4_AT(g_remote_in, 0x81a894)
NFS4_AT(g_in_byte0, 0x81a895)
NFS4_AT(g_in_byte1, 0x81a896)
NFS4_AT(g_in_cmd, 0x81a897)
NFS4_AT(g_nibble, 0x81a898)
NFS4_AT(g_ring, 0x81a8a0)
NFS4_AT(g_ring2, 0x81a920)
NFS4_AT(g_in_a0, 0x81a9a0)
NFS4_AT(g_in_a, 0x81a9a4)
NFS4_AT(g_in_a8, 0x81a9a8)
NFS4_AT(g_in_c, 0x81a9ac)
NFS4_AT(g_in_b0, 0x81a9b0)
NFS4_AT(g_in_e, 0x81a9b4)
NFS4_AT(g_frame_timer, 0x81a9b8)
NFS4_AT(g_accel, 0x81a9c0)
NFS4_AT(DAT_0081aac0, 0x81aac0)
NFS4_AT(DAT_0081ab38, 0x81ab38)
NFS4_AT(DAT_0081ab3c, 0x81ab3c)
NFS4_AT(g_snd_a, 0x81ab40)
NFS4_AT(g_snd_b, 0x81ab44)
NFS4_AT(g_snd_c, 0x81ab48)
NFS4_AT(DAT_0081ab54, 0x81ab54)
NFS4_AT(DAT_0081ab58, 0x81ab58)
NFS4_AT(DAT_0081ab5c, 0x81ab5c)
NFS4_AT(DAT_0081ab64, 0x81ab64)
NFS4_AT(DAT_0081ab68, 0x81ab68)
NFS4_AT(DAT_0081ab6c, 0x81ab6c)
NFS4_AT(DAT_0081ab70, 0x81ab70)
NFS4_AT(DAT_0081ab74, 0x81ab74)
NFS4_AT(DAT_0081ab78, 0x81ab78)
NFS4_AT(DAT_0081ab80, 0x81ab80)
NFS4_AT(DAT_0081ab88, 0x81ab88)
NFS4_AT(DAT_0081ab8c, 0x81ab8c)
NFS4_AT(DAT_0081ac38, 0x81ac38)
NFS4_AT(g_key_latch, 0x81ac40)
NFS4_AT(g_pano_tex, 0x81acc0)
NFS4_AT(DAT_0081acc4, 0x81acc4)
NFS4_AT(g_glow_tbl, 0x81acf4)
NFS4_AT(DAT_0081b008, 0x81b008)
NFS4_AT(DAT_0081b00c, 0x81b00c)
NFS4_AT(g_root, 0x81dd0c)
NFS4_AT(g_loadscr_textw, 0x81dd10)
NFS4_AT(g_loadscr_redraw, 0x81dd14)
NFS4_AT(g_loadscr_barx, 0x81dd18)
NFS4_AT(g_slide_tiles, 0x81dd1c)
NFS4_AT(g_idle_x, 0x81eb2c)
NFS4_AT(g_idle_y, 0x81eb30)
NFS4_AT(g_vx, 0x81eb34)
NFS4_AT(g_vy, 0x81eb38)
NFS4_AT(g_vw, 0x81eb3c)
NFS4_AT(DAT_0081eb40, 0x81eb40)
NFS4_AT(g_tex_mode, 0x81eb44)
NFS4_AT(g_nframes, 0x81eb48)
NFS4_AT(g_nqueued, 0x81eb4c)
NFS4_AT(g_shown, 0x81eb50)
NFS4_AT(DAT_0081eb54, 0x81eb54)
NFS4_AT(DAT_0081eb58, 0x81eb58)
NFS4_AT(DAT_0081eb5c, 0x81eb5c)
NFS4_AT(DAT_0081eb60, 0x81eb60)
NFS4_AT(g_tilesx, 0x81ebdc)
NFS4_AT(g_tilesy, 0x81ebe0)
NFS4_AT(DAT_0081ebe4, 0x81ebe4)
NFS4_AT(DAT_008213e4, 0x8213e4)
NFS4_AT(DAT_00821524, 0x821524)
NFS4_AT(g_audio_handle, 0x821528)
NFS4_AT(g_audio_sync, 0x82152c)
NFS4_AT(g_clock_base, 0x821530)
NFS4_AT(g_audio_pos, 0x821534)
NFS4_AT(g_drift, 0x821538)
NFS4_AT(g_frame_step, 0x82153c)
NFS4_AT(g_mw, 0x821540)
NFS4_AT(g_mh, 0x821544)
NFS4_AT(g_nvideo, 0x821548)
NFS4_AT(g_nkeyskip, 0x82154c)
NFS4_AT(g_neskip, 0x821550)
NFS4_AT(g_abort, 0x821554)
NFS4_AT(g_idle_since, 0x821558)
NFS4_AT(g_demo_next, 0x82155c)
NFS4_AT(g_cw_cur, 0x821560)
NFS4_AT(g_cw_saved, 0x821564)
NFS4_AT(g_cs_options, 0x821570)
NFS4_AT(g_menucom_session_options, 0x821574)
NFS4_AT(g_menucom_player_info, 0x82159c)
NFS4_AT(g_menucom_local_player_pkt, 0x82177c)
NFS4_AT(g_menucom_car_attrs, 0x8217b8)
NFS4_AT(g_slot_flags, 0x821898)
NFS4_AT(g_xfer_path, 0x8218b8)
NFS4_AT(g_xfer_car_id, 0x8219e4)
NFS4_AT(g_xfer_name, 0x8219e8)
NFS4_AT(g_xfer_flags, 0x821b14)
NFS4_AT(g_xfer_3b9, 0x821b18)
NFS4_AT(g_xfer_class, 0x821b1c)
NFS4_AT(g_viv_header, 0x821b20)
NFS4_AT(cl_mouse_x, 0x821b30)
NFS4_AT(cl_mouse_y, 0x821b34)
NFS4_AT(g_mouse_evt, 0x821b38)
NFS4_AT(g_mouse_path, 0x821b40)
NFS4_AT(g_mouse_poll_btn, 0x821c44)
NFS4_AT(DAT_00821c48, 0x821c48)
NFS4_AT(g_mouse_fsh, 0x821c4c)
NFS4_AT(g_mrc_header_template, 0x821c50)
NFS4_AT(g_mrc_backface_flip, 0x823c88)
NFS4_AT(g_mrc_texture_alloc_hook, 0x823c8c)
NFS4_AT(m_show_flagged, 0x823c90)
NFS4_AT(g_mrc_draw_list_head, 0x823c94)
NFS4_AT(g_mrc_draw_list_tail, 0x823c98)
NFS4_AT(g_mrc_lighting_mode, 0x823c9c)
NFS4_AT(m_amb_base_r, 0x823ca0)
NFS4_AT(m_amb_base_g, 0x823ca4)
NFS4_AT(m_amb_base_b, 0x823ca8)
NFS4_AT(m_override_tex, 0x823cac)
NFS4_AT(DAT_00823cb0, 0x823cb0)
NFS4_AT(DAT_00823d14, 0x823d14)
NFS4_AT(g_net_sess_opt, 0x823d44)
NFS4_AT(DAT_00823d48, 0x823d48)
NFS4_AT(DAT_00823d6c, 0x823d6c)
NFS4_AT(g_net_waitflag, 0x823df4)
NFS4_AT(g_net_prov_count, 0x823dfc)
NFS4_AT(g_net_provider, 0x823e00)
NFS4_AT(g_net_tcp_ok, 0x823e04)
NFS4_AT(g_net_providers, 0x823e08)
NFS4_AT(g_net_sess_count, 0x823f3c)
NFS4_AT(g_net_session_list, 0x823f40)
NFS4_AT(g_net_cs, 0x824440)
NFS4_AT(g_net_queue, 0x824444)
NFS4_AT(g_net_peer_addrs, 0x824448)
NFS4_AT(g_net_paused, 0x8244d4)
NFS4_AT(g_net_deadline, 0x8244d8)
NFS4_AT(DAT_008244e0, 0x8244e0)
NFS4_AT(DAT_008244f0, 0x8244f0)
NFS4_AT(DAT_00824500, 0x824500)
NFS4_AT(DAT_00824650, 0x824650)
NFS4_AT(g_ras_conn, 0x824654)
NFS4_AT(p_RasDialA, 0x824658)
NFS4_AT(g_pRasEnumConnA, 0x82465c)
NFS4_AT(p_RasEnumEntriesA, 0x824660)
NFS4_AT(p_RasGetConnectStatusA, 0x824664)
NFS4_AT(p_RasHangUpA, 0x824668)
NFS4_AT(g_pRasProjInfoA, 0x82466c)
NFS4_AT(g_pRasErrorStringA, 0x824670)
NFS4_AT(g_ras_entry_count, 0x824674)
NFS4_AT(g_ras_entries, 0x824678)
NFS4_AT(g_switch_flags, 0x825d40)
NFS4_AT(g_mad_disabled, 0x825d44)
NFS4_AT(DAT_00825d4c, 0x825d4c)
NFS4_AT(g_demo_blocked, 0x825d54)
NFS4_AT(g_quit_type, 0x825d6c)
NFS4_AT(g_net_done, 0x825d70)
NFS4_AT(g_edit_align, 0x825d84)
NFS4_AT(DAT_00825d88, 0x825d88)
NFS4_AT(DAT_00825d9c, 0x825d9c)
NFS4_AT(DAT_00825da0, 0x825da0)
NFS4_AT(DAT_00825dac, 0x825dac)
NFS4_AT(DAT_00825db0, 0x825db0)
NFS4_AT(DAT_00825db4, 0x825db4)
NFS4_AT(p_NPSDLL_CheckVersionString, 0x825de0)
NFS4_AT(p_NPSConnectToServer, 0x825de4)
NFS4_AT(p_NPSInitIdleCallback, 0x825de8)
NFS4_AT(p_NPSAddCommChannel, 0x825dec)
NFS4_AT(p_NPSAddCommChannelAtSlot, 0x825df0)
NFS4_AT(p_NPSRequestSlotPosition, 0x825df4)
NFS4_AT(p_NPSFreeSlotPosition, 0x825df8)
NFS4_AT(p_NPSSetChannelClosed, 0x825dfc)
NFS4_AT(p_NPSGetSlotList, 0x825e00)
NFS4_AT(p_NPSQueryCommChannel, 0x825e04)
NFS4_AT(p_NPSCloseCommChannel, 0x825e08)
NFS4_AT(p_NPSLogOffServer, 0x825e0c)
NFS4_AT(p_NPSGetUserList, 0x825e10)
NFS4_AT(p_NPSStartGame, 0x825e14)
NFS4_AT(p_NPSStartGameServer, 0x825e18)
NFS4_AT(p_NPSGetMyUserData, 0x825e1c)
NFS4_AT(p_NPSSetMyUserData, 0x825e20)
NFS4_AT(p_NPSSendMessage, 0x825e24)
NFS4_AT(p_NPSSendLoggedMessage, 0x825e28)
NFS4_AT(p_NPSSendCommand, 0x825e2c)
NFS4_AT(p_NPSGetUserCount, 0x825e30)
NFS4_AT(p_NPSGetCommChannelCount, 0x825e34)
NFS4_AT(p_NPSGetUserData, 0x825e38)
NFS4_AT(p_NPSGetLastCommError, 0x825e3c)
NFS4_AT(p_NPSGetUsersOnServer, 0x825e40)
NFS4_AT(p_NPSInitializeCommProfile, 0x825e44)
NFS4_AT(p_NPSGetCommProfile, 0x825e48)
NFS4_AT(p_NPSGetReadyList, 0x825e4c)
NFS4_AT(p_NPSReadGameMessage, 0x825e50)
NFS4_AT(p_NPSGetServerList, 0x825e54)
NFS4_AT(p_NPSSetHeartbeatTimeout, 0x825e58)
NFS4_AT(p_NPSGetHeartbeatTimeout, 0x825e5c)
NFS4_AT(p_NPSSetCommChannelData, 0x825e60)
NFS4_AT(p_NPSGetCommChannelData, 0x825e64)
NFS4_AT(p_NPSSendFileToPlugIn, 0x825e68)
NFS4_AT(p_NPSBootUserFromChannel, 0x825e6c)
NFS4_AT(p_NPSLocatePlayer, 0x825e70)
NFS4_AT(p_NPSTerminateGameServer, 0x825e74)
NFS4_AT(p_NPSGetGameServersList, 0x825e78)
NFS4_AT(p_NPSStartGameServerOnHost, 0x825e7c)
NFS4_AT(p_NPSGetRIFFList, 0x825e80)
NFS4_AT(p_NPSGetServerInfo, 0x825e84)
NFS4_AT(p_NPSSetCommChannelFlags, 0x825e88)
NFS4_AT(p_NPSSetServerFlags, 0x825e8c)
NFS4_AT(p_NPSSetTimeoutRate, 0x825e90)
NFS4_AT(p_NPSUserLogin, 0x825e94)
NFS4_AT(p_NPSLogOutUser, 0x825e98)
NFS4_AT(p_NPSLogOutGameUser, 0x825e9c)
NFS4_AT(p_NPSCreateEaAccount, 0x825ea0)
NFS4_AT(p_NPSUpdateEaAccount, 0x825ea4)
NFS4_AT(p_NPSGetFirstGamePersona, 0x825ea8)
NFS4_AT(p_NPSGetNextGamePersona, 0x825eac)
NFS4_AT(p_NPSSelectGamePersona, 0x825eb0)
NFS4_AT(p_NPSCreateGamePersona, 0x825eb4)
NFS4_AT(p_NPSUpdateGamePersona, 0x825eb8)
NFS4_AT(p_NPSDeleteGamePersona, 0x825ebc)
NFS4_AT(p_NPSGetPersonaInfo, 0x825ec0)
NFS4_AT(p_NPSGetPersonaInfoByName, 0x825ec4)
NFS4_AT(p_NPSUpdateGameBlob, 0x825ec8)
NFS4_AT(p_NPSGetFirstBuddy, 0x825ecc)
NFS4_AT(p_NPSGetNextBuddy, 0x825ed0)
NFS4_AT(p_NPSAddToBuddyList, 0x825ed4)
NFS4_AT(p_NPSAddToBuddyListByName, 0x825ed8)
NFS4_AT(p_NPSRemoveFromBuddyList, 0x825edc)
NFS4_AT(p_NPSClearBuddyList, 0x825ee0)
NFS4_AT(p_NPSGetBuddyInfo, 0x825ee4)
NFS4_AT(p_NPSGetBuddyInfoByName, 0x825ee8)
NFS4_AT(p_NPSGetGameVersion, 0x825eec)
NFS4_AT(p_NPSGetNextServer, 0x825ef0)
NFS4_AT(p_NPSGetGenericHighScoreData, 0x825ef4)
NFS4_AT(p_NPSPutGenericHighScoreData, 0x825ef8)
NFS4_AT(p_NPSDeleteGenericHighScoreData, 0x825efc)
NFS4_AT(p_NPSGetFirstServerData, 0x825f00)
NFS4_AT(p_NPSGetNextServerData, 0x825f04)
NFS4_AT(p_NPSGetPlayerRank, 0x825f08)
NFS4_AT(p_NPSGetGenericFieldRanking, 0x825f0c)
NFS4_AT(p_NPSGetFirstTopPlayer, 0x825f10)
NFS4_AT(p_NPSGetNextTopPlayer, 0x825f14)
NFS4_AT(p_NPSGetFirstLeaderBoard, 0x825f18)
NFS4_AT(p_NPSGetNextLeaderBoard, 0x825f1c)
NFS4_AT(p_NPSFileBugReport, 0x825f20)
NFS4_AT(p_NPSLOGINCLIENTDLL_CheckVersionString, 0x825f24)
NFS4_AT(p_NPSGetMail, 0x825f28)
NFS4_AT(p_NPSSendMail, 0x825f2c)
NFS4_AT(p_NPSGetFirstMail, 0x825f30)
NFS4_AT(p_NPSGetNextMail, 0x825f34)
NFS4_AT(p_NPSDeleteMail, 0x825f38)
NFS4_AT(p_AnalyzeInit, 0x825f3c)
NFS4_AT(p_AnalyzeClose, 0x825f40)
NFS4_AT(p_AnalyzeSetInternals, 0x825f44)
NFS4_AT(p_AnalyzeSetProtocol, 0x825f48)
NFS4_AT(p_AnalyzeProtocolInit, 0x825f4c)
NFS4_AT(p_AnalyzeProtocolClose, 0x825f50)
NFS4_AT(p_AnalyzeProtocolPing, 0x825f54)
NFS4_AT(p_AnalyzeLatency, 0x825f58)
NFS4_AT(p_AnalyzeThroughput, 0x825f5c)
NFS4_AT(p_AnalyzeHops, 0x825f60)
NFS4_AT(p_SetVerboseMode, 0x825f64)
NFS4_AT(p_SetLobbyMode, 0x825f68)
NFS4_AT(p_GetLastNPSError, 0x825f6c)
NFS4_AT(p_GetErrorString, 0x825f70)
NFS4_AT(p_ConnectToLobbyServer, 0x825f74)
NFS4_AT(p_DisconnectFromLobbyServer, 0x825f78)
NFS4_AT(p_ChangeUserInformation, 0x825f7c)
NFS4_AT(p_GetLobbyUserInformation, 0x825f80)
NFS4_AT(p_SetLobbyUserInformation, 0x825f84)
NFS4_AT(p_RequestPingUpdate, 0x825f88)
NFS4_AT(p_FindLobbyCommID, 0x825f8c)
NFS4_AT(p_ConnectToRoomServer, 0x825f90)
NFS4_AT(p_SetRoomServerSleep, 0x825f94)
NFS4_AT(p_SetRoomClosed, 0x825f98)
NFS4_AT(p_SetLobbyServerSleep, 0x825f9c)
NFS4_AT(p_DisconnectFromRoomServer, 0x825fa0)
NFS4_AT(p_ChangeToRoom, 0x825fa4)
NFS4_AT(p_ChangeToRoomAtSlot, 0x825fa8)
NFS4_AT(p_ConnectToRoomLobby, 0x825fac)
NFS4_AT(p_ChangeToCreatedRoom, 0x825fb0)
NFS4_AT(p_ChangeToCreatedRoomAtSlot, 0x825fb4)
NFS4_AT(p_ChangeRoomInformation, 0x825fb8)
NFS4_AT(p_BootUserFromRoom, 0x825fbc)
NFS4_AT(p_LeaveRoom, 0x825fc0)
NFS4_AT(p_SendChatToRoom, 0x825fc4)
NFS4_AT(p_SendChatToUserInRoom, 0x825fc8)
NFS4_AT(p_SendChatToUsersInRoom, 0x825fcc)
NFS4_AT(p_SendChatToLobby, 0x825fd0)
NFS4_AT(p_SendChatToBuddy, 0x825fd4)
NFS4_AT(p_SendLoggedChatToRoom, 0x825fd8)
NFS4_AT(p_SendLoggedChatToUserInRoom, 0x825fdc)
NFS4_AT(p_SendLoggedChatToUsersInRoom, 0x825fe0)
NFS4_AT(p_SendLoggedChatToLobby, 0x825fe4)
NFS4_AT(p_SendLoggedChatToBuddy, 0x825fe8)
NFS4_AT(p_RoomReadyPlayer, 0x825fec)
NFS4_AT(p_StartGameServer, 0x825ff0)
NFS4_AT(p_GetGameServerInfo, 0x825ff4)
NFS4_AT(p_RegisterChatCallbacks, 0x825ff8)
NFS4_AT(p_RegisterListCallbacks, 0x825ffc)
NFS4_AT(p_RegisterStatusCallbacks, 0x826000)
NFS4_AT(p_RegisterFindCallbacks, 0x826004)
NFS4_AT(p_GetCurrentRoomName, 0x826008)
NFS4_AT(p_GetLobbyUserCount, 0x82600c)
NFS4_AT(p_GetRoomServerUserCount, 0x826010)
NFS4_AT(p_GetRoomUserCount, 0x826014)
NFS4_AT(p_GetFirstLobby, 0x826018)
NFS4_AT(p_StartSinglePlayerGame, 0x82601c)
NFS4_AT(p_KickUserOutOfSystem, 0x826020)
NFS4_AT(p_KickUserOutOfRoom, 0x826024)
NFS4_AT(p_SendSystemMessageToRoom, 0x826028)
NFS4_AT(p_SendChatToAllUsersLoggedIn, 0x82602c)
NFS4_AT(p_SendLoggedChatToAllUsersLoggedIn, 0x826030)
NFS4_AT(p_ExitCommunicate, 0x826034)
NFS4_AT(p_InitCommunicate, 0x826038)
NFS4_AT(p_NPSClientDLL_CheckVersionString, 0x82603c)
NFS4_AT(p_GetRoomListFromPartialName, 0x826040)
NFS4_AT(p_GetLobbyListFromPartialName, 0x826044)
NFS4_AT(p_GetUserListFromPartialName, 0x826048)
NFS4_AT(p_UpdateLobbyList, 0x82604c)
NFS4_AT(p_UpdateRoomList, 0x826050)
NFS4_AT(p_UpdateRoomUserList, 0x826054)
NFS4_AT(p_GetRoomUpdate, 0x826058)
NFS4_AT(p_SetAnalyzeConnectionRange, 0x82605c)
NFS4_AT(p_UpdateRoomSlotList, 0x826060)
NFS4_AT(p_RoomRequestSlot, 0x826064)
NFS4_AT(p_RoomFreeSlot, 0x826068)
NFS4_AT(p_NPSPush_EnQPatch, 0x82606c)
NFS4_AT(p_NPSPush_EnQSystemPatch, 0x826070)
NFS4_AT(p_NPSPush_DeQPatch, 0x826074)
NFS4_AT(p_NPSPush_StartUpdates, 0x826078)
NFS4_AT(p_NPSPush_GetStatus, 0x82607c)
NFS4_AT(p_NPSPush_GetUpdateStatus, 0x826080)
NFS4_AT(p_NPSPush_GetPath_PBA, 0x826084)
NFS4_AT(p_NPSPush_Cancel, 0x826088)
NFS4_AT(p_NPSPush_Abort, 0x82608c)
NFS4_AT(g_dll_refcnt, 0x826090)
NFS4_AT(g_dll_module, 0x8260a8)
NFS4_AT(g_dll_path, 0x8260c0)
NFS4_AT(g_packet_conns, 0x826140)
NFS4_AT(g_pkt_tbl_c0, 0x8264c0)
NFS4_AT(g_net_conns_dirty, 0x8264c2)
NFS4_AT(g_dirty_options, 0x8264c8)
NFS4_AT(g_dirty_players, 0x8264ca)
NFS4_AT(g_hs_flag_ce, 0x8264ce)
NFS4_AT(g_peer_reply, 0x8264d4)
NFS4_AT(g_dirty_8264da, 0x8264da)
NFS4_AT(g_peer_slots, 0x8264ec)
NFS4_AT(g_net_pending, 0x8264fc)
NFS4_AT(g_is_host, 0x82650c)
NFS4_AT(g_net_abort, 0x82650e)
NFS4_AT(g_latency, 0x826510)
NFS4_AT(g_net_abort2, 0x826512)
NFS4_AT(g_flag_6514, 0x826514)
NFS4_AT(g_d6518, 0x826518)
NFS4_AT(g_d651c, 0x82651c)
NFS4_AT(g_packet_peer_conns, 0x826524)
NFS4_AT(g_packet_session_info, 0x826544)
NFS4_AT(g_crit_sect, 0x826580)
NFS4_AT(g_ack_lock, 0x826584)
NFS4_AT(g_driver_path, 0x82850c)
NFS4_AT(g_tmp_828610, 0x828610)
NFS4_AT(DAT_00828614, 0x828614)
NFS4_AT(DAT_00828618, 0x828618)
NFS4_AT(DAT_0082861c, 0x82861c)
NFS4_AT(g_cfg_line_count, 0x828620)
NFS4_AT(g_cfg_keybuf, 0x828628)
NFS4_AT(DAT_00828690, 0x828690)
NFS4_AT(g_variant, 0x828798)
NFS4_AT(DAT_0082879c, 0x82879c)
NFS4_AT(DAT_008287a0, 0x8287a0)
NFS4_AT(DAT_008287a4, 0x8287a4)
NFS4_AT(g_language, 0x8287b8)
NFS4_AT(DAT_008287bc, 0x8287bc)
NFS4_AT(g_render_flags, 0x8287c0)
NFS4_AT(DAT_008287c4, 0x8287c4)
NFS4_AT(g_render_mode, 0x8287c8)
NFS4_AT(g_gfx_zbuf, 0x8287cc)
NFS4_AT(g_render_ready, 0x8287d0)
NFS4_AT(g_gfx_fog, 0x8287d4)
NFS4_AT(DAT_008287d8, 0x8287d8)
NFS4_AT(g_fpu_skip, 0x8287dc)
NFS4_AT(DAT_008287e0, 0x8287e0)
NFS4_AT(DAT_008287e4, 0x8287e4)
NFS4_AT(DAT_008287e8, 0x8287e8)
NFS4_AT(g_driver_dir, 0x8287ec)
NFS4_AT(DAT_00828820, 0x828820)
NFS4_AT(g_event_text, 0x828830)
NFS4_AT(g_cash_target, 0x8288b0)
NFS4_AT(g_cash_pending, 0x8288b4)
NFS4_AT(g_cash_running, 0x8288b8)
NFS4_AT(g_cash_step, 0x8288bc)
NFS4_AT(g_slide_anim, 0x8288c0)
NFS4_AT(DAT_008288c2, 0x8288c2)
NFS4_AT(g_slide_flag, 0x8288c4)
NFS4_AT(g_cur_page, 0x8288c8)
NFS4_AT(g_header_text, 0x8288d0)
NFS4_AT(g_trophy_title, 0x828950)
NFS4_AT(g_event_title, 0x8289d0)
NFS4_AT(g_repair_total, 0x828dd0)
NFS4_AT(g_sfx_handle, 0x828e50)
NFS4_AT(DAT_00828e54, 0x828e54)
NFS4_AT(g_cardraw_player_mrc, 0x828f54)
NFS4_AT(g_last_frame, 0x828f58)
NFS4_AT(DAT_00828f5c, 0x828f5c)
NFS4_AT(DAT_00828f5e, 0x828f5e)
NFS4_AT(DAT_00828f60, 0x828f60)
NFS4_AT(DAT_00828f68, 0x828f68)
NFS4_AT(DAT_00828f6c, 0x828f6c)
NFS4_AT(DAT_00828f70, 0x828f70)
NFS4_AT(DAT_00828f74, 0x828f74)
NFS4_AT(DAT_00828f78, 0x828f78)
NFS4_AT(DAT_00828f7c, 0x828f7c)
NFS4_AT(DAT_00828f80, 0x828f80)
NFS4_AT(DAT_00828f84, 0x828f84)
NFS4_AT(DAT_00828f88, 0x828f88)
NFS4_AT(DAT_00828fc8, 0x828fc8)
NFS4_AT(DAT_00828fcc, 0x828fcc)
NFS4_AT(g_node_base, 0x828fd0)
NFS4_AT(g_node_limit, 0x828fd4)
NFS4_AT(g_arena_cursor, 0x828fd8)
NFS4_AT(mm_hud_flag2, 0x828fdc)
NFS4_AT(g_list_head, 0x828fe0)
NFS4_AT(g_list_tail, 0x828fe4)
NFS4_AT(g_view_id, 0x828fe8)
NFS4_AT(g_view_arg, 0x828fec)
NFS4_AT(g_cur_list, 0x829050)
NFS4_AT(g_empty_list, 0x829058)
NFS4_AT(g_cursor_timer, 0x829060)
NFS4_AT(DAT_00829064, 0x829064)
NFS4_AT(DAT_00829068, 0x829068)
NFS4_AT(g_mouse_btn, 0x82906c)
NFS4_AT(DAT_00829070, 0x829070)
NFS4_AT(g_wr_pos, 0x829074)
NFS4_AT(g_cur_blk, 0x829078)
NFS4_AT(DAT_0082907c, 0x82907c)
NFS4_AT(g_end_time, 0x82909c)
NFS4_AT(g_playback_mode, 0x8290a0)
NFS4_AT(DAT_008290a8, 0x8290a8)
NFS4_AT(g_ui_toggle, 0x8290ac)
NFS4_AT(g_playback_speed, 0x8290b0)
NFS4_AT(DAT_008290b4, 0x8290b4)
NFS4_AT(g_ui_cam, 0x8290b8)
NFS4_AT(g_playback_evt, 0x8290bc)
NFS4_AT(g_ui_cam_dirty, 0x8290c0)
NFS4_AT(g_ui_cam_req, 0x8290c4)
NFS4_AT(g_ui_sel, 0x8290c8)
NFS4_AT(DAT_008290cc, 0x8290cc)
NFS4_AT(DAT_008294cc, 0x8294cc)
NFS4_AT(DAT_008294d0, 0x8294d0)
NFS4_AT(DAT_008294d4, 0x8294d4)
NFS4_AT(DAT_008294d8, 0x8294d8)
NFS4_AT(DAT_008294dc, 0x8294dc)
NFS4_AT(DAT_008295ec, 0x8295ec)
NFS4_AT(DAT_0082a5cc, 0x82a5cc)
NFS4_AT(DAT_0082a72c, 0x82a72c)
NFS4_AT(DAT_0082ae90, 0x82ae90)
NFS4_AT(DAT_0082ae94, 0x82ae94)
NFS4_AT(g_rle_buf, 0x82ae98)
NFS4_AT(DAT_00848e98, 0x848e98)
NFS4_AT(g_out_enc, 0x852498)
NFS4_AT(g_out_dec, 0x8524d8)
NFS4_AT(DAT_008524f8, 0x8524f8)
NFS4_AT(g_replay_path, 0x852538)
NFS4_AT(DAT_00852640, 0x852640)
NFS4_AT(DAT_00852644, 0x852644)
NFS4_AT(DAT_00852648, 0x852648)
NFS4_AT(DAT_00852650, 0x852650)
NFS4_AT(DAT_008526a0, 0x8526a0)
NFS4_AT(DAT_008526a4, 0x8526a4)
NFS4_AT(DAT_008526a8, 0x8526a8)
NFS4_AT(g_psel, 0x8526ac)
NFS4_AT(DAT_008526b0, 0x8526b0)
NFS4_AT(g_pbuf, 0x8526b4)
NFS4_AT(DAT_008526b8, 0x8526b8)
NFS4_AT(g_lbuf, 0x8526bc)
NFS4_AT(g_lsel, 0x8526c0)
NFS4_AT(DAT_008526d0, 0x8526d0)
NFS4_AT(DAT_008526d4, 0x8526d4)
NFS4_AT(DAT_008526d8, 0x8526d8)
NFS4_AT(DAT_008526dc, 0x8526dc)
NFS4_AT(DAT_008526e0, 0x8526e0)
NFS4_AT(DAT_008526e4, 0x8526e4)
NFS4_AT(DAT_008526e8, 0x8526e8)
NFS4_AT(g_shifttxt, 0x8526f0)
NFS4_AT(DAT_00852754, 0x852754)
NFS4_AT(g_list, 0x852758)
NFS4_AT(g_selentry, 0x85275c)
NFS4_AT(g_versions, 0x852760)
NFS4_AT(g_opt_27c4, 0x8527c4)
NFS4_AT(g_title, 0x8527c8)
NFS4_AT(g_saved_track, 0x85282c)
NFS4_AT(g_settings_cur, 0x852830)
NFS4_AT(npsq_err_buf, 0x852860)
NFS4_AT(npsq_err_ptr, 0x8528c4)
NFS4_AT(npsq_analyzed, 0x8528c8)
NFS4_AT(npsq_menu_str, 0x8528cc)
NFS4_AT(npsq_wait_buf, 0x8528d8)
NFS4_AT(g_prec, 0x852928)
NFS4_AT(g_pname, 0x85292c)
NFS4_AT(cl_my_stat0, 0x852954)
NFS4_AT(cl_my_stat1, 0x852958)
NFS4_AT(g_pid, 0x852960)
NFS4_AT(DAT_00852e34, 0x852e34)
NFS4_AT(DAT_00852e3c, 0x852e3c)
NFS4_AT(DAT_00852e40, 0x852e40)
NFS4_AT(DAT_00852e44, 0x852e44)
NFS4_AT(DAT_00852e48, 0x852e48)
NFS4_AT(DAT_00852e4c, 0x852e4c)
NFS4_AT(DAT_00852e50, 0x852e50)
NFS4_AT(DAT_00852e54, 0x852e54)
NFS4_AT(DAT_00852e58, 0x852e58)
NFS4_AT(DAT_00852e5c, 0x852e5c)
NFS4_AT(DAT_00852e60, 0x852e60)
NFS4_AT(DAT_00852e64, 0x852e64)
NFS4_AT(DAT_00852e68, 0x852e68)
NFS4_AT(DAT_00852e6c, 0x852e6c)
NFS4_AT(DAT_00852e70, 0x852e70)
NFS4_AT(DAT_00852e98, 0x852e98)
NFS4_AT(g_2edc, 0x852edc)
NFS4_AT(g_ready, 0x852ee0)
NFS4_AT(cl_my_ping, 0x852ee4)
NFS4_AT(g_lobbyname, 0x852ee8)
NFS4_AT(g_roomname, 0x853228)
NFS4_AT(g_roompass, 0x853250)
NFS4_AT(g_row_pwflag, 0x853258)
NFS4_AT(g_settings_rx, 0x853260)
NFS4_AT(DAT_00853261, 0x853261)
NFS4_AT(g_row_state, 0x853564)
NFS4_AT(g_err, 0x853568)
NFS4_AT(g_payload, 0x85356c)
NFS4_AT(g_payname, 0x853570)
NFS4_AT(g_req_password, 0x85358c)
NFS4_AT(g_settings_tx, 0x853594)
NFS4_AT(g_8535ac, 0x8535ac)
NFS4_AT(DAT_008535bc, 0x8535bc)
NFS4_AT(npsq_thread, 0x8535c0)
NFS4_AT(npsq_started, 0x8535d4)
NFS4_AT(npsq_busy, 0x8535d8)
NFS4_AT(npsq_dll_ok, 0x8535dc)
NFS4_AT(DAT_008535e0, 0x8535e0)
NFS4_AT(npsq_login_id, 0x8535e4)
NFS4_AT(npsq_persona_id, 0x8535e8)
NFS4_AT(npsq_server_hnd, 0x8535ec)
NFS4_AT(npsq_server_port, 0x8535f0)
NFS4_AT(npsq_server_name, 0x8535f4)
NFS4_AT(npsq_has_conn, 0x853638)
NFS4_AT(npsq_persona_nm, 0x85363c)
NFS4_AT(npsq_room_name, 0x85365d)
NFS4_AT(npsq_flag_7c, 0x85367c)
NFS4_AT(DAT_00853680, 0x853680)
NFS4_AT(DAT_00853698, 0x853698)
NFS4_AT(npsq_cfg_f798, 0x853798)
NFS4_AT(npsq_cfg_f99c, 0x85399c)
NFS4_AT(g_surf_w, 0x8539a4)
NFS4_AT(g_surf_h, 0x8539a8)
NFS4_AT(DAT_008539ac, 0x8539ac)
NFS4_AT(g_stepcnt, 0x8539cc)
NFS4_AT(DAT_008539d0, 0x8539d0)
NFS4_AT(g_bx, 0x8539f0)
NFS4_AT(g_by, 0x8539f4)
NFS4_AT(g_bw, 0x8539f8)
NFS4_AT(g_bh, 0x8539fc)
NFS4_AT(g_cx, 0x853a00)
NFS4_AT(g_cy, 0x853a04)
NFS4_AT(g_cw, 0x853a08)
NFS4_AT(g_ch, 0x853a0c)
NFS4_AT(DAT_00853a10, 0x853a10)
NFS4_AT(g_a20, 0x853a20)
NFS4_AT(g_a24, 0x853a24)
NFS4_AT(g_a28, 0x853a28)
NFS4_AT(g_a2c, 0x853a2c)
NFS4_AT(DAT_00853a30, 0x853a30)
NFS4_AT(g_a40, 0x853a40)
NFS4_AT(g_a48, 0x853a48)
NFS4_AT(DAT_00853a50, 0x853a50)
NFS4_AT(DAT_00853a70, 0x853a70)
NFS4_AT(g_screen_rect, 0x853a90)
NFS4_AT(g_scr_w, 0x853a98)
NFS4_AT(g_scr_h, 0x853a9c)
NFS4_AT(DAT_00853ab0, 0x853ab0)
NFS4_AT(DAT_00853ad0, 0x853ad0)
NFS4_AT(g_sim_split_y, 0x853ae4)
NFS4_AT(g_msg_text_a, 0x853af0)
NFS4_AT(g_msg_text_b, 0x853af4)
NFS4_AT(g_peer_info, 0x853af8)
NFS4_AT(g_peer_time, 0x853afc)
NFS4_AT(g_peer_name, 0x853b00)
NFS4_AT(g_sim_mouse_x, 0x853b0c)
NFS4_AT(g_sim_mouse_y, 0x853b10)
NFS4_AT(g_sim_minimap_sv, 0x853b14)
NFS4_AT(g_sim_restart, 0x853b18)
NFS4_AT(g_race_over, 0x853b1c)
NFS4_AT(g_sim_quit, 0x853b20)
NFS4_AT(g_nav_enable_a, 0x853b24)
NFS4_AT(g_sim_pause_until, 0x853b28)
NFS4_AT(g_sim_audio_off, 0x853b2c)
NFS4_AT(g_sim_target_tick, 0x853b30)
NFS4_AT(g_net_time, 0x853b34)
NFS4_AT(g_853b38, 0x853b38)
NFS4_AT(g_sim_net_quit, 0x853b3c)
NFS4_AT(g_853b40, 0x853b40)
NFS4_AT(g_sim_clk_prev, 0x853b44)
NFS4_AT(g_sim_tick_prev, 0x853b48)
NFS4_AT(g_sim_clk_now, 0x853b4c)
NFS4_AT(g_sim_clk_delta, 0x853b50)
NFS4_AT(g_sim_tick_delta, 0x853b54)
NFS4_AT(g_net_sync_on, 0x853b58)
NFS4_AT(g_frame_tick, 0x853b5c)
NFS4_AT(g_race_end_time, 0x853b60)
NFS4_AT(g_frame_start, 0x853b64)
NFS4_AT(g_sim_input_frame, 0x853b68)
NFS4_AT(g_slide, 0x853b6c)
NFS4_AT(g_menu_active, 0x853b70)
NFS4_AT(g_ovlpanel, 0x853b74)
NFS4_AT(g_sim_flag78, 0x853b78)
NFS4_AT(g_sim_skip_draw, 0x853b7c)
NFS4_AT(g_sim_shot_n, 0x853b80)
NFS4_AT(g_sim_mouse_xx, 0x853b84)
NFS4_AT(g_sim_mouse_yy, 0x853b88)
NFS4_AT(g_sim_mouse_btn, 0x853b8c)
NFS4_AT(g_cblist, 0x853b90)
NFS4_AT(g_sim_cblist_a, 0x853b94)
NFS4_AT(g_sim_slow, 0x853b98)
NFS4_AT(g_sim_settings, 0x853b9c)
NFS4_AT(g_ns_key_repeat, 0x855440)
NFS4_AT(g_ns_last_key, 0x855444)
NFS4_AT(g_ns_in_type, 0x855448)
NFS4_AT(g_ns_in_lag, 0x855449)
NFS4_AT(g_ns_in_state, 0x85544a)
NFS4_AT(g_ns_lock, 0x855450)
NFS4_AT(g_ns_pause_flag, 0x855454)
NFS4_AT(g_ns_resume_flag, 0x855458)
NFS4_AT(g_ns_lead_frames, 0x85545c)
NFS4_AT(g_ns_frame_limit, 0x855460)
NFS4_AT(g_ns_active, 0x855464)
NFS4_AT(g_ns_chunk_off, 0x855468)
NFS4_AT(g_ns_chunk_buf, 0x85546c)
NFS4_AT(g_click_prev, 0x855470)
NFS4_AT(g_slide_prev_time, 0x855474)
NFS4_AT(g_layout, 0x855478)
NFS4_AT(g_peek_flag, 0x8554a0)
NFS4_AT(g_slide_x, 0x8554a4)
NFS4_AT(g_sync_current, 0x8554b0)
NFS4_AT(DAT_008554d0, 0x8554d0)
NFS4_AT(DAT_008564d0, 0x8564d0)
NFS4_AT(g_sync_consumed, 0x8574d0)
NFS4_AT(g_sync_queued, 0x8574d4)
NFS4_AT(g_sync_thr_a, 0x8574f4)
NFS4_AT(g_sync_thr_b, 0x8574f8)
NFS4_AT(g_sync_thr_c, 0x8574fc)
NFS4_AT(g_sync_peak_lag, 0x857500)
NFS4_AT(g_skid_outverts, 0x857504)
NFS4_AT(g_skid_bufs, 0x867504)
NFS4_AT(g_skid_tmpverts, 0x867508)
NFS4_AT(g_prop_pool, 0x86d508)
NFS4_AT(g_prop_table, 0x86fa60)
NFS4_AT(g_prop_count, 0x86fa88)
NFS4_AT(g_overlay_zref, 0x86fa8c)
NFS4_AT(DAT_0086fa90, 0x86fa90)
NFS4_AT(DAT_0086fa94, 0x86fa94)
NFS4_AT(DAT_0086fa98, 0x86fa98)
NFS4_AT(DAT_0086fa9c, 0x86fa9c)
NFS4_AT(g_prim_zref0, 0x86faa0)
NFS4_AT(g_prim_zref2, 0x86faa4)
NFS4_AT(g_prim_zref1, 0x86faa8)
NFS4_AT(g_prim_zref3, 0x86faac)
NFS4_AT(g_zdepth_bias, 0x86fab0)
NFS4_AT(DAT_0086fab4, 0x86fab4)
NFS4_AT(g_overlay_list, 0x8702ac)
NFS4_AT(g_far_buckets, 0x8702b4)
NFS4_AT(g_near_buckets, 0x877fb4)
NFS4_AT(g_sort_buckets, 0x87b1b4)
NFS4_AT(g_netsync_state, 0x87e3b4)
NFS4_AT(g_clear_3c, 0x87ee3c)
NFS4_AT(g_clear_40, 0x87ee40)
NFS4_AT(g_snd_handle, 0x87ee44)
NFS4_AT(g_snd_handle2, 0x87ee48)
NFS4_AT(g_snd_dist_handle, 0x87ee4c)
NFS4_AT(g_snd_impact_handle, 0x87ee54)
NFS4_AT(g_snd_active, 0x87ee5c)
NFS4_AT(DAT_0087ee60, 0x87ee60)
NFS4_AT(DAT_0087ee64, 0x87ee64)
NFS4_AT(DAT_0087ee68, 0x87ee68)
NFS4_AT(g_snd_type, 0x87ee6c)
NFS4_AT(g_snd_qcount, 0x87ee74)
NFS4_AT(DAT_0087ee7c, 0x87ee7c)
NFS4_AT(DAT_0087ee80, 0x87ee80)
NFS4_AT(g_snd_impact_flag, 0x87ee84)
NFS4_AT(g_snd_impact_vol, 0x87ee8c)
NFS4_AT(g_snd_queue0, 0x87ee94)
NFS4_AT(g_snd_queue1, 0x87f0d4)
NFS4_AT(g_snd_dist_id, 0x87f314)
NFS4_AT(g_snd_dist_on, 0x87f318)
NFS4_AT(g_snd_impact_on, 0x87f328)
NFS4_AT(DAT_0087f334, 0x87f334)
NFS4_AT(DAT_0087f338, 0x87f338)
NFS4_AT(DAT_0087f33c, 0x87f33c)
NFS4_AT(DAT_0087f340, 0x87f340)
NFS4_AT(DAT_0087f344, 0x87f344)
NFS4_AT(DAT_0087f348, 0x87f348)
NFS4_AT(DAT_0087f34c, 0x87f34c)
NFS4_AT(DAT_0087f354, 0x87f354)
NFS4_AT(DAT_0087f358, 0x87f358)
NFS4_AT(g_spike_slots, 0x87f364)
NFS4_AT(DAT_0087f398, 0x87f398)
NFS4_AT(DAT_0087f39c, 0x87f39c)
NFS4_AT(DAT_0087f3b0, 0x87f3b0)
NFS4_AT(DAT_0087f5e4, 0x87f5e4)
NFS4_AT(DAT_0087f5ec, 0x87f5ec)
NFS4_AT(DAT_0087f6ac, 0x87f6ac)
NFS4_AT(DAT_0087f76c, 0x87f76c)
NFS4_AT(DAT_0087f7e0, 0x87f7e0)
NFS4_AT(DAT_0087f7e1, 0x87f7e1)
NFS4_AT(DAT_0089236c, 0x89236c)
NFS4_AT(DAT_0089812c, 0x89812c)
NFS4_AT(DAT_008981ac, 0x8981ac)
NFS4_AT(DAT_008981b8, 0x8981b8)
NFS4_AT(DAT_008981c4, 0x8981c4)
NFS4_AT(DAT_00898acc, 0x898acc)
NFS4_AT(DAT_00898ad4, 0x898ad4)
NFS4_AT(g_ranked_count, 0x898b14)
NFS4_AT(g_stream_request_generation, 0x898b18)
NFS4_AT(g_dropdown_tick, 0x898b1c)
NFS4_AT(g_dropdown_prev, 0x898b20)
NFS4_AT(g_font_no_draw, 0x898b24)
NFS4_AT(g_font_scale, 0x898b28)
NFS4_AT(g_font_is_320, 0x898b2c)
NFS4_AT(g_font_scale_saved, 0x898b30)
NFS4_AT(g_font_scale_requested, 0x898b34)
NFS4_AT(g_font_queued_text, 0x898b38)
NFS4_AT(g_font_queued_count, 0x89a338)
NFS4_AT(g_font_object, 0x89a33c)
NFS4_AT(g_font_data, 0x89a340)
NFS4_AT(DAT_0089a344, 0x89a344)
NFS4_AT(DAT_0089a346, 0x89a346)
NFS4_AT(DAT_0089a348, 0x89a348)
NFS4_AT(g_text_table, 0x89a34c)
NFS4_AT(g_tex_index, 0x8aa350)
NFS4_AT(DAT_008aa354, 0x8aa354)
NFS4_AT(DAT_008aa358, 0x8aa358)
NFS4_AT(DAT_008aa360, 0x8aa360)
NFS4_AT(DAT_008aa36c, 0x8aa36c)
NFS4_AT(g_skid_palette, 0x8aa378)
NFS4_AT(DAT_008aa384, 0x8aa384)
NFS4_AT(DAT_008aa390, 0x8aa390)
NFS4_AT(DAT_008aa39c, 0x8aa39c)
NFS4_AT(DAT_008aa3a0, 0x8aa3a0)
NFS4_AT(DAT_008aa3a8, 0x8aa3a8)
NFS4_AT(DAT_008aa3ac, 0x8aa3ac)
NFS4_AT(DAT_008aa3b8, 0x8aa3b8)
NFS4_AT(DAT_008aa3c4, 0x8aa3c4)
NFS4_AT(DAT_008aa3c8, 0x8aa3c8)
NFS4_AT(DAT_008aa3cc, 0x8aa3cc)
NFS4_AT(DAT_008aa3d0, 0x8aa3d0)
NFS4_AT(DAT_008aa3d8, 0x8aa3d8)
NFS4_AT(DAT_008aa3dc, 0x8aa3dc)
NFS4_AT(DAT_008aa3e8, 0x8aa3e8)
NFS4_AT(DAT_008aa3f4, 0x8aa3f4)
NFS4_AT(DAT_008aa400, 0x8aa400)
NFS4_AT(DAT_008aa404, 0x8aa404)
NFS4_AT(DAT_008aa460, 0x8aa460)
NFS4_AT(DAT_008aa46c, 0x8aa46c)
NFS4_AT(DAT_008aa470, 0x8aa470)
NFS4_AT(DAT_008aa478, 0x8aa478)
NFS4_AT(DAT_008aa484, 0x8aa484)
NFS4_AT(g_thrashed_atlas_grid, 0x8aa490)
NFS4_AT(g_last_frame_tick, 0x8aa5bc)
NFS4_AT(g_thrashed_tile_table, 0x8aa5c0)
NFS4_AT(g_atlas_next_tile, 0x8acec4)
NFS4_AT(g_thrashed_image_slots, 0x8acec8)
NFS4_AT(g_thrashed_image_count, 0x8ada80)
NFS4_AT(g_cursor_enabled, 0x8ada84)
NFS4_AT(g_thrashed_clear_guard, 0x8ada88)
NFS4_AT(g_thrashed_cursor_textures, 0x8ada8c)
NFS4_AT(g_thrashed_cursor_type, 0x8adbf4)
NFS4_AT(g_cursor_prev, 0x8adbf8)
NFS4_AT(g_cursor_tick, 0x8adbfc)
NFS4_AT(g_thrashed_cursor_frame, 0x8adc00)
NFS4_AT(g_thrashed_cursor_hotspots, 0x8adc04)
NFS4_AT(DAT_008adc08, 0x8adc08)
NFS4_AT(g_sector_tbl, 0x8aded4)
NFS4_AT(g_skid_wheels, 0x8ae384)
NFS4_AT(cl_poll_time, 0x8af084)
NFS4_AT(cl_tab_index, 0x8af088)
NFS4_AT(g_chatlist_tab_ptr, 0x8af08c)
NFS4_AT(g_chatlist_players, 0x8af090)
NFS4_AT(cl_area, 0x8af3f0)
NFS4_AT(cl_hdr_rect, 0x8af408)
NFS4_AT(DAT_008af420, 0x8af420)
NFS4_AT(cl_unk_4e0, 0x8af4e0)
NFS4_AT(g_chatlist_xoff, 0x8af538)
NFS4_AT(cl_sel, 0x8af53c)
NFS4_AT(cl_hover_x, 0x8af540)
NFS4_AT(cl_hover_y, 0x8af544)
NFS4_AT(cl_hover_on, 0x8af548)
NFS4_AT(cl_hover_timer, 0x8af54c)
NFS4_AT(cl_hover_id, 0x8af550)
NFS4_AT(cl_hover_entry, 0x8af554)
NFS4_AT(g_chatlist_selected_count, 0x8af558)
NFS4_AT(cl_sel_ids, 0x8af55c)
NFS4_AT(DAT_008af960, 0x8af960)
NFS4_AT(g_carspec_table_p1, 0x8b0068)
NFS4_AT(g_carspec_table_p2, 0x8b0770)
NFS4_AT(g_path_buf, 0x8b0e78)
NFS4_AT(g_wall_rand_sel, 0x8b0f78)
NFS4_AT(g_wall_movie_on, 0x8b0f7c)
NFS4_AT(g_wall_timer, 0x8b0f80)
NFS4_AT(g_wall_alpha, 0x8b0f84)
NFS4_AT(DAT_008b0f88, 0x8b0f88)
NFS4_AT(g_wall_movie_sel, 0x8b0f8c)
NFS4_AT(DAT_008b0f94, 0x8b0f94)
NFS4_AT(DAT_008b0f98, 0x8b0f98)
NFS4_AT(g_wall_variant4, 0x8b0f9c)
NFS4_AT(g_wall_fill_flag, 0x8b0fa0)
NFS4_AT(g_wall_row_base, 0x8b0fa4)
NFS4_AT(DAT_008b0fa8, 0x8b0fa8)
NFS4_AT(g_wall_tile_tbl, 0x8b11e8)
NFS4_AT(g_tex_corner, 0x8b1b78)
NFS4_AT(g_tex_edge, 0x8b1b7c)
NFS4_AT(g_wall_still_only, 0x8b1b94)
NFS4_AT(w_view_state, 0x8b1b98)
NFS4_AT(w_coverage, 0x8b1ba0)
NFS4_AT(g_weather_id, 0x8b1ba8)
NFS4_AT(g_weather_pct, 0x8b1bac)
NFS4_AT(w_zone_a, 0x8b1bb0)
NFS4_AT(w_zone_b, 0x8b1bb4)
NFS4_AT(w_zone_c, 0x8b1bb8)
NFS4_AT(w_fade_a, 0x8b1bbc)
NFS4_AT(w_fade_b, 0x8b1bc0)
NFS4_AT(w_fade_c, 0x8b1bc4)
NFS4_AT(w_fade_d, 0x8b1bc8)
NFS4_AT(g_weather_kind, 0x8b1bcc)
NFS4_AT(w_p_size, 0x8b1bd0)
NFS4_AT(w_max_count, 0x8b1bd4)
NFS4_AT(w_color, 0x8b1bd8)
NFS4_AT(w_zone_start, 0x8b1bdc)
NFS4_AT(w_zone_end, 0x8b1bde)
NFS4_AT(w_zone_ramp, 0x8b1be0)
NFS4_AT(w_wind_off, 0x8b1be4)
NFS4_AT(w_fade_base, 0x8b1be8)
NFS4_AT(w_far, 0x8b1bec)
NFS4_AT(w_inv_far, 0x8b1bf0)
NFS4_AT(w_box_top, 0x8b1bf4)
NFS4_AT(w_box_bottom_neg, 0x8b1bf8)
NFS4_AT(w_box_half, 0x8b1bfc)
NFS4_AT(w_box_ymin, 0x8b1c00)
NFS4_AT(w_box_ymax, 0x8b1c04)
NFS4_AT(w_box_yrange, 0x8b1c08)
NFS4_AT(w_velocity, 0x8b1c0c)
NFS4_AT(w_splash_count, 0x8b1c18)
NFS4_AT(w_splash_life, 0x8b1c1c)
NFS4_AT(w_splash_size, 0x8b1c20)
NFS4_AT(w_splash_alpha, 0x8b1c24)
NFS4_AT(w_last_update, 0x8b1c28)
NFS4_AT(DAT_008b1c30, 0x8b1c30)
NFS4_AT(DAT_008b1c3c, 0x8b1c3c)
NFS4_AT(w_pstate, 0x8b1c48)
NFS4_AT(w_ppos, 0x8b6748)
NFS4_AT(w_proj, 0x8bb248)
NFS4_AT(w_splash, 0x8c1648)
NFS4_AT(g_ddo_vidcnt, 0x8c1968)
NFS4_AT(g_ddo_createcnt, 0x8c196c)
NFS4_AT(g_ddo_x, 0x8c1970)
NFS4_AT(g_ddo_y, 0x8c1974)
NFS4_AT(g_ddo_width, 0x8c1978)
NFS4_AT(g_ddo_height, 0x8c197c)
NFS4_AT(g_ddo_doubled, 0x8c1980)
NFS4_AT(g_ddovl_mode, 0x8c1984)
NFS4_AT(g_ddovl_surface, 0x8c1988)
NFS4_AT(g_heap_arena_table, 0x9e6c4c)
NFS4_AT(g_heap_arena_copy, 0x9e6c50)
NFS4_AT(g_thread_main_handle, 0x9e6ca0)
NFS4_AT(g_thread_main_id, 0x9e6ca4)
NFS4_AT(g_main_info_done, 0x9e6ca8)
NFS4_AT(DAT_009e6cb4, 0x9e6cb4)
NFS4_AT(g_tickreg, 0x9e6ce0)
NFS4_AT(g_period16, 0x9e6d00)
NFS4_AT(g_resolution, 0x9e6d04)
NFS4_AT(g_next_time, 0x9e6d08)
NFS4_AT(g_timer_user_callback, 0x9e6d0c)
NFS4_AT(g_timer_event, 0x9e6d10)
NFS4_AT(g_cbthread, 0x9e6d14)
NFS4_AT(g_timer_mm_id, 0x9e6d28)
NFS4_AT(g_frac, 0x9e6d2c)
NFS4_AT(g_cb_event, 0x9e6d30)
NFS4_AT(g_running, 0x9e6d34)
NFS4_AT(g_pit_accum, 0x9e6d38)
NFS4_AT(g_timer_thread, 0x9e6d3c)
NFS4_AT(g_ms_count, 0x9e6d50)
NFS4_AT(g_ticks, 0x9e6d54)
NFS4_AT(g_snd_timer_armed, 0x9e6d60)
NFS4_AT(g_snd_activate_set, 0x9e6d61)
NFS4_AT(g_snd_exit_registered, 0x9e6d62)
NFS4_AT(g_snd_thread_flag, 0x9e6d63)
NFS4_AT(g_snd_drv_flags, 0x9e6d64)
NFS4_AT(g_snd_thread_result, 0x9e6d68)
NFS4_AT(g_snd_start_arg, 0x9e6d6c)
NFS4_AT(g_mix_rate, 0x9e6d70)
NFS4_AT(g_snd_word_9e6d72, 0x9e6d72)
NFS4_AT(p_iSNDdirectcaps, 0x9e6d78)
NFS4_AT(p_iSNDdirectstart, 0x9e6d7c)
NFS4_AT(p_iSNDdirectstop, 0x9e6d80)
NFS4_AT(p_iSNDdirectmixlatency, 0x9e6d84)
NFS4_AT(p_iSNDdirectrecordstart, 0x9e6d88)
NFS4_AT(p_iSNDdirectrecordpacket, 0x9e6d8c)
NFS4_AT(p_iSNDdirectrecordstop, 0x9e6d90)
NFS4_AT(p_iSNDdirectfxinit, 0x9e6d94)
NFS4_AT(p_iSNDdirectserve, 0x9e6d98)
NFS4_AT(p_iSNDdirectcreate3dbuf, 0x9e6d9c)
NFS4_AT(p_iSNDdirectremovebuf, 0x9e6da0)
NFS4_AT(p_iSNDdirectplay3d, 0x9e6da4)
NFS4_AT(p_iSNDdirectpos3d, 0x9e6da8)
NFS4_AT(p_iSNDdirectvol, 0x9e6dac)
NFS4_AT(p_iSNDdirectfxlevel, 0x9e6db0)
NFS4_AT(p_iSNDdirectrate, 0x9e6db4)
NFS4_AT(p_iSNDdirectstopbuf, 0x9e6db8)
NFS4_AT(g_snd_pre_start_cb, 0x9e6dbc)
NFS4_AT(DAT_009e6dc0, 0x9e6dc0)
NFS4_AT(DAT_009e6dc5, 0x9e6dc5)
NFS4_AT(g_snd_driver_module, 0x9e6fc0)
NFS4_AT(DAT_009e6fc4, 0x9e6fc4)
NFS4_AT(DAT_009e7041, 0x9e7041)
NFS4_AT(g_stream_owner, 0x9e7044)
NFS4_AT(DAT_009e7064, 0x9e7064)
NFS4_AT(g_dir_len, 0x9e7180)
NFS4_AT(g_dir_buf, 0x9e7184)
NFS4_AT(g_full_path, 0x9e7289)
NFS4_AT(DAT_009e7390, 0x9e7390)
NFS4_AT(DAT_009e7790, 0x9e7790)
NFS4_AT(DAT_009e7f90, 0x9e7f90)
NFS4_AT(g_mix_flag, 0x9e7f94)
NFS4_AT(DAT_009e7f98, 0x9e7f98)
NFS4_AT(p_THRASH_drawpointmesh, 0x9e7fa0)
NFS4_AT(p_THRASH_drawpointstrip, 0x9e7fa4)
NFS4_AT(p_THRASH_drawlinestrip, 0x9e7fa8)
NFS4_AT(p_THRASH_drawlinemesh, 0x9e7fac)
NFS4_AT(p_THRASH_drawpoint, 0x9e7fb0)
NFS4_AT(p_THRASH_writerect, 0x9e7fb4)
NFS4_AT(p_THRASH_treset, 0x9e7fb8)
NFS4_AT(p_THRASH_drawtristrip, 0x9e7fbc)
NFS4_AT(p_THRASH_readrect, 0x9e7fc0)
NFS4_AT(p_THRASH_drawtrimesh, 0x9e7fc4)
NFS4_AT(p_THRASH_drawline, 0x9e7fc8)
NFS4_AT(p_THRASH_clip, 0x9e7fcc)
NFS4_AT(p_THRASH_drawquadmesh, 0x9e7fd0)
NFS4_AT(p_THRASH_restore, 0x9e7fd4)
NFS4_AT(p_THRASH_settexture, 0x9e7fd8)
NFS4_AT(p_THRASH_window, 0x9e7fdc)
NFS4_AT(p_THRASH_pageflip, 0x9e7fe0)
NFS4_AT(p_THRASH_selectdisplay, 0x9e7fe4)
NFS4_AT(p_THRASH_sync, 0x9e7fe8)
NFS4_AT(p_THRASH_drawquad, 0x9e7fec)
NFS4_AT(p_THRASH_flushwindow, 0x9e7ff0)
NFS4_AT(p_THRASH_lockwindow, 0x9e7ff4)
NFS4_AT(p_THRASH_setvideomode, 0x9e7ff8)
NFS4_AT(p_THRASH_unlockwindow, 0x9e7ffc)
NFS4_AT(p_THRASH_drawtrifan, 0x9e8000)
NFS4_AT(p_THRASH_tupdate, 0x9e8004)
NFS4_AT(p_THRASH_talloc, 0x9e8008)
NFS4_AT(p_THRASH_setstate, 0x9e800c)
NFS4_AT(p_THRASH_clearwindow, 0x9e8010)
NFS4_AT(p_THRASH_drawtri, 0x9e8014)
NFS4_AT(p_THRASH_init, 0x9e8018)
NFS4_AT(p_THRASH_about, 0x9e801c)
NFS4_AT(p_THRASH_is, 0x9e8020)
NFS4_AT(g_recip_tbl, 0x9e8030)
NFS4_AT(g_kbd_queue, 0x9e9030)
NFS4_AT(g_msg_table, 0x9e90b0)
NFS4_AT(DAT_009e94b0, 0x9e94b0)
NFS4_AT(g_kbd_head, 0x9e94c4)
NFS4_AT(DAT_009e94c8, 0x9e94c8)
NFS4_AT(g_kbd_tail, 0x9e94cc)
NFS4_AT(g_kbd_size, 0x9e94d0)
NFS4_AT(g_kbd_raw_mode, 0x9e94d4)
NFS4_AT(g_kbd_scan, 0x9e94d8)
NFS4_AT(DAT_009e94e0, 0x9e94e0)
NFS4_AT(DAT_009e94f0, 0x9e94f0)
NFS4_AT(DAT_009e94f4, 0x9e94f4)
NFS4_AT(DAT_009e94f8, 0x9e94f8)
NFS4_AT(DAT_009e9500, 0x9e9500)
NFS4_AT(g_async_reader, 0x9e9510)
NFS4_AT(g_thread_rec, 0x9e9514)
NFS4_AT(g_yuv_b, 0x9e9540)
NFS4_AT(g_yuv_g, 0x9e9ac8)
NFS4_AT(g_yuv_r, 0x9e9ee0)
NFS4_AT(g_yuv_t3, 0x9ea3a8)
NFS4_AT(g_yuv_t5, 0x9ea5a8)
NFS4_AT(g_yuv_t7, 0x9ea7a8)
NFS4_AT(g_yuv_bpp_cached, 0x9ea9a8)
NFS4_AT(g_timer_callbacks, 0x9ea9b0)
NFS4_AT(g_thread, 0x9ea9d0)
NFS4_AT(g_timer_cs, 0x9ea9e4)
NFS4_AT(g_mad_dcscale, 0x9ea9e8)
NFS4_AT(g_mad_clamp, 0x9eaae8)
NFS4_AT(DAT_009eabe8, 0x9eabe8)
NFS4_AT(DAT_009eace8, 0x9eace8)
NFS4_AT(g_mad_vlc, 0x9eade8)
NFS4_AT(g_mad_tab1, 0x9eaee8)
NFS4_AT(g_mad_tab2, 0x9eb2e8)
NFS4_AT(g_mad_tab0, 0x9eb6e8)
NFS4_AT(DAT_009ebee8, 0x9ebee8)
NFS4_AT(g_mad_ready, 0x9ec2e8)
NFS4_AT(g_mad_bitbuf, 0x9ec2ec)
NFS4_AT(g_mad_flag, 0x9ec2f0)
NFS4_AT(g_mad_bitcnt, 0x9ec2f4)
NFS4_AT(g_mad_ptr, 0x9ec2f8)
NFS4_AT(g_ntrans_providers, 0x9ec2fc)
NFS4_AT(g_nt_ent, 0x9ec31c)
NFS4_AT(g_ntrans_session_list, 0x9ec33c)
NFS4_AT(g_conn_list_closing, 0x9ec358)
NFS4_AT(g_conn_list_open, 0x9ec374)
NFS4_AT(DAT_009ec390, 0x9ec390)
NFS4_AT(g_adv_thread, 0x9ed390)
NFS4_AT(g_adv_done, 0x9ed3a4)
NFS4_AT(g_adv_running, 0x9ed3a8)
NFS4_AT(g_adv_socket, 0x9ed3ac)
NFS4_AT(g_adv_value, 0x9ed3b0)
NFS4_AT(g_adv_sockaddr, 0x9ed3b4)
NFS4_AT(g_adv_pkt, 0x9ed3c2)
NFS4_AT(g_adv_pkt_name, 0x9ed3c6)
NFS4_AT(g_adv_pkt_addr, 0x9ed3f6)
NFS4_AT(g_adv_pkt_tail, 0x9ed402)
NFS4_AT(DAT_009ed410, 0x9ed410)
NFS4_AT(g_tcp_mtu, 0x9ed598)
NFS4_AT(g_exit_fns, 0x9ed59c)
NFS4_AT(g_exit_count, 0x9ed620)
NFS4_AT(DAT_009ed630, 0x9ed630)
NFS4_AT(DAT_009ed634, 0x9ed634)
NFS4_AT(DAT_009ed638, 0x9ed638)
NFS4_AT(g_argv, 0x9ed63c)
NFS4_AT(g_mutex, 0x9ed640)
NFS4_AT(DAT_009ed648, 0x9ed648)
NFS4_AT(g_app_active, 0x9ed64c)
NFS4_AT(g_com_obj, 0x9ed650)
NFS4_AT(DAT_009ed658, 0x9ed658)
NFS4_AT(DAT_009ed65c, 0x9ed65c)
NFS4_AT(g_mode_table, 0x9ed660)
NFS4_AT(DAT_009ed664, 0x9ed664)
NFS4_AT(DAT_009ed668, 0x9ed668)
NFS4_AT(g_cur_bpp, 0x9ed66c)
NFS4_AT(DAT_009ed670, 0x9ed670)
NFS4_AT(DAT_009eda84, 0x9eda84)
NFS4_AT(DAT_009eda85, 0x9eda85)
NFS4_AT(DAT_009eda86, 0x9eda86)
NFS4_AT(DAT_009eda87, 0x9eda87)
NFS4_AT(g_ddraw_locked, 0x9eda8c)
NFS4_AT(g_flag_eda94, 0x9eda94)
NFS4_AT(DAT_009eda98, 0x9eda98)
NFS4_AT(DAT_009edaa0, 0x9edaa0)
NFS4_AT(DAT_009edaa4, 0x9edaa4)
NFS4_AT(g_hwnd, 0x9edaa8)
NFS4_AT(g_bpp_byte, 0x9edab0)
NFS4_AT(g_fullscreen, 0x9edab1)
NFS4_AT(DAT_009edab2, 0x9edab2)
NFS4_AT(g_flag_ab3, 0x9edab3)
NFS4_AT(DAT_009edab4, 0x9edab4)
NFS4_AT(g_flag_ab6, 0x9edab6)
NFS4_AT(DAT_009edab7, 0x9edab7)
NFS4_AT(DAT_009edab8, 0x9edab8)
NFS4_AT(DAT_009edabc, 0x9edabc)
NFS4_AT(g_com_count, 0x9edac0)
NFS4_AT(DAT_009edad0, 0x9edad0)
NFS4_AT(DAT_009edad4, 0x9edad4)
NFS4_AT(g_mouse_max_y, 0x9edad8)
NFS4_AT(g_mouse_max_x, 0x9edadc)
NFS4_AT(g_mouse_zero, 0x9edae0)
NFS4_AT(g_mouse_min_x, 0x9edae4)
NFS4_AT(g_mouse_min_y, 0x9edae8)
NFS4_AT(g_mouse_extra, 0x9edaec)
NFS4_AT(g_aio_channels, 0x9edaf0)
NFS4_AT(g_aio_reqpool, 0x9edaf4)
NFS4_AT(g_aio_cache_list, 0x9edaf8)
NFS4_AT(g_aio_cs, 0x9edb14)
NFS4_AT(g_aio_cache_seq, 0x9edb18)
NFS4_AT(g_aio_free_list, 0x9edb1c)
NFS4_AT(DAT_009edb40, 0x9edb40)
NFS4_AT(DAT_009edb74, 0x9edb74)
NFS4_AT(g_t_thread_handle, 0x9eeb40)
NFS4_AT(g_t_thread_id, 0x9eeb50)
NFS4_AT(g_t_hlineapp, 0x9eeb54)
NFS4_AT(g_t_props, 0x9eeb58)
NFS4_AT(g_t_incoming, 0x9eeb5c)
NFS4_AT(g_t_hline, 0x9eeb60)
NFS4_AT(g_t_ndevs, 0x9eeb64)
NFS4_AT(g_t_link, 0x9eeb68)
NFS4_AT(g_t_devcaps, 0x9eeb6c)
NFS4_AT(g_t_apiver, 0x9eeb70)
NFS4_AT(g_t_hcall, 0x9eeb74)
NFS4_AT(g_t_numdevs, 0x9eeb78)
NFS4_AT(g_t_commh, 0x9eeb7c)
NFS4_AT(g_t_devtab, 0x9eeb80)
NFS4_AT(g_t_flag, 0x9eeb84)
NFS4_AT(g_t_state, 0x9eeb88)
NFS4_AT(g_t_log, 0x9eeb8c)
NFS4_AT(g_serial_rx_cb, 0x9eec8c)
NFS4_AT(s_crinc, 0x9eec90)
NFS4_AT(s_cbinc, 0x9eec94)
NFS4_AT(s_cginc, 0x9eec98)
NFS4_AT(s_rdp, 0x9eec9c)
NFS4_AT(s_cdp, 0x9eeca0)
NFS4_AT(s_cindex, 0x9eeca4)
NFS4_AT(s_crgbp, 0x9eeca8)
NFS4_AT(s_gcenter, 0x9eecac)
NFS4_AT(DAT_009eecb0, 0x9eecb0)
NFS4_AT(s_bcenter, 0x9eecb4)
NFS4_AT(s_colormax, 0x9eecb8)
NFS4_AT(s_xsqr, 0x9eecbc)
NFS4_AT(s_gdp, 0x9eecc0)
NFS4_AT(s_cdist, 0x9eecc4)
NFS4_AT(s_rcenter, 0x9eecc8)
NFS4_AT(s_rdist, 0x9eeccc)
NFS4_AT(s_rrgbp, 0x9eecd0)
NFS4_AT(s_grgbp, 0x9eecd4)
NFS4_AT(s_gdist, 0x9eecd8)
NFS4_AT(s_gstride, 0x9eecdc)
NFS4_AT(s_rstride, 0x9eece0)
NFS4_AT(s_rxx, 0x9eece4)
NFS4_AT(s_g0, 0x9eece8)
NFS4_AT(s_gmin, 0x9eecec)
NFS4_AT(s_gmax, 0x9eecf0)
NFS4_AT(s_gxx0, 0x9eecf4)
NFS4_AT(s_gxx, 0x9eecf8)
NFS4_AT(s_gcdist, 0x9eecfc)
NFS4_AT(s_gcdp, 0x9eed00)
NFS4_AT(s_gcrgbp, 0x9eed04)
NFS4_AT(s_b0, 0x9eed08)
NFS4_AT(s_bmin, 0x9eed0c)
NFS4_AT(s_bmax, 0x9eed10)
NFS4_AT(s_bxx0, 0x9eed14)
NFS4_AT(g_fill_color, 0x9eed20)
NFS4_AT(DAT_009eed3c, 0x9eed3c)
NFS4_AT(snd_ready_flag, 0x9ef370)
NFS4_AT(g_snd_master_vol, 0x9ef371)
NFS4_AT(g_snd_byte_9ef372, 0x9ef372)
NFS4_AT(g_snd_tick8, 0x9ef373)
NFS4_AT(g_snd_lock_depth, 0x9ef374)
NFS4_AT(g_snd_ncb, 0x9ef375)
NFS4_AT(g_snd_dword_9ef378, 0x9ef378)
NFS4_AT(g_snd_dword_9ef37c, 0x9ef37c)
NFS4_AT(g_snd_cs, 0x9ef380)
NFS4_AT(g_snd_update_cb, 0x9ef384)
NFS4_AT(g_snd_cbtab, 0x9ef388)
NFS4_AT(g_snd_hook_a0, 0x9ef3a0)
NFS4_AT(g_snd_hook_a4, 0x9ef3a4)
NFS4_AT(g_snd_hook_a8, 0x9ef3a8)
NFS4_AT(g_snd_hook_ac, 0x9ef3ac)
NFS4_AT(g_snd_hook_b0, 0x9ef3b0)
NFS4_AT(g_snd_hook_b4, 0x9ef3b4)
NFS4_AT(g_voice_base, 0x9ef3b8)
NFS4_AT(g_banks, 0x9f0038)
NFS4_AT(DAT_009f0040, 0x9f0040)
NFS4_AT(DAT_009f0338, 0x9f0338)
NFS4_AT(DAT_009f033c, 0x9f033c)
NFS4_AT(DAT_009f0340, 0x9f0340)
NFS4_AT(DAT_009f0344, 0x9f0344)
NFS4_AT(g_sndeng_callback, 0x9f0348)
NFS4_AT(g_pick_list, 0x9f034c)
NFS4_AT(DAT_009f034f, 0x9f034f)
NFS4_AT(g_mx_frame_bytes, 0x9f0350)
NFS4_AT(g_mx_stereo, 0x9f0352)
NFS4_AT(g_mx_stereo_copy, 0x9f0353)
NFS4_AT(g_mx_clear_fn, 0x9f0354)
NFS4_AT(g_mx_post_init_fn, 0x9f0358)
NFS4_AT(g_mx_chan_hook_fn, 0x9f035c)
NFS4_AT(g_mx_pre_out_fn, 0x9f0360)
NFS4_AT(g_convert_fn_a, 0x9f0364)
NFS4_AT(g_convert_fn_b, 0x9f0384)
NFS4_AT(g_mix_fn, 0x9f03a4)
NFS4_AT(g_fn_c, 0x9f03c4)
NFS4_AT(g_mx_kern_d4, 0x9f03d4)
NFS4_AT(g_mx_kern_d8, 0x9f03d8)
NFS4_AT(g_mx_kern_dc, 0x9f03dc)
NFS4_AT(g_mx_kern_e0, 0x9f03e0)
NFS4_AT(g_mx_kern_e4, 0x9f03e4)
NFS4_AT(g_mx_kern_e8, 0x9f03e8)
NFS4_AT(g_mx_kern_ec, 0x9f03ec)
NFS4_AT(g_mx_kern_f0, 0x9f03f0)
NFS4_AT(g_mx_kern_f4, 0x9f03f4)
NFS4_AT(g_mx_kern_f8, 0x9f03f8)
NFS4_AT(g_mx_kern_fc, 0x9f03fc)
NFS4_AT(g_mx_kern_400, 0x9f0400)
NFS4_AT(g_mx_conv_404, 0x9f0404)
NFS4_AT(g_mx_conv_408, 0x9f0408)
NFS4_AT(g_mx_conv_40c, 0x9f040c)
NFS4_AT(g_mx_conv_410, 0x9f0410)
NFS4_AT(g_mx_callback, 0x9f0414)
NFS4_AT(g_mx_out_fn, 0x9f0418)
NFS4_AT(g_lpc_hook, 0x9f041c)
NFS4_AT(DAT_009f0420, 0x9f0420)
NFS4_AT(DAT_009f0c28, 0x9f0c28)
NFS4_AT(DAT_009f4d90, 0x9f4d90)
NFS4_AT(g_mx_buf_a, 0x9f55a0)
NFS4_AT(g_mx_buf_b, 0x9f55a4)
NFS4_AT(g_mx_buf_c, 0x9f55a8)
NFS4_AT(g_mx_chans, 0x9f55ac)
NFS4_AT(g_sndeng_streams, 0xa11230)
NFS4_AT(g_drive_cs, 0xa112b0)
NFS4_AT(g_rowtbl_pool_end, 0xa11330)
NFS4_AT(DAT_00a11334, 0xa11334)
NFS4_AT(DAT_00a11338, 0xa11338)
NFS4_AT(g_palette, 0xa1133c)
NFS4_AT(DAT_00a1173a, 0xa1173a)
NFS4_AT(g_pal16, 0xa1173c)
NFS4_AT(g_map_hi, 0xa11b3c)
NFS4_AT(g_hook_table, 0xa11c38)
NFS4_AT(g_map_lo, 0xa11d3c)
NFS4_AT(DAT_00a11e40, 0xa11e40)
NFS4_AT(g_echo_buf, 0xa11e70)
NFS4_AT(g_ports, 0xa11eb0)
NFS4_AT(g_io_thread, 0xa11ef0)
NFS4_AT(g_shift_float_tbl, 0xa127b0)
NFS4_AT(g_shift_int_tbl, 0xa12bb0)
NFS4_AT(g_s8_to_float, 0xa12fb0)
NFS4_AT(g_dl_ptr_a, 0xa133b0)
NFS4_AT(DAT_00a133b4, 0xa133b4)
NFS4_AT(DAT_00a133b8, 0xa133b8)
NFS4_AT(DAT_00a133bc, 0xa133bc)
NFS4_AT(g_dl_buffer, 0xa133c0)
NFS4_AT(g_dl_ptr_b, 0xa1e2c0)
NFS4_AT(DAT_00a1e2c4, 0xa1e2c4)
NFS4_AT(DAT_00a1e2c8, 0xa1e2c8)
NFS4_AT(DAT_00a1e2cc, 0xa1e2cc)
NFS4_AT(g_dl_ptr_c, 0xa1e2d0)
NFS4_AT(DAT_00a1e2d4, 0xa1e2d4)
NFS4_AT(DAT_00a1e2d8, 0xa1e2d8)
NFS4_AT(DAT_00a1e2dc, 0xa1e2dc)
NFS4_AT(g_dl_ptr_d, 0xa1e2e0)
NFS4_AT(g_dl_zero, 0xa1e2f0)
NFS4_AT(DAT_00a1e2f4, 0xa1e2f4)
NFS4_AT(DAT_00a1e2f8, 0xa1e2f8)
NFS4_AT(DAT_00a1e2fc, 0xa1e2fc)
NFS4_AT(g_dl_ptr_e, 0xa1e300)
NFS4_AT(DAT_00a1e304, 0xa1e304)
NFS4_AT(DAT_00a1e308, 0xa1e308)
NFS4_AT(DAT_00a1e30c, 0xa1e30c)
NFS4_AT(g_pe_out, 0xa1e310)
NFS4_AT(g_pe_left, 0xa1e314)
NFS4_AT(g_pe_src, 0xa1e318)
NFS4_AT(g_pe_right, 0xa1e31c)
NFS4_AT(g_pe_kind, 0xa1e320)
NFS4_AT(DAT_00a1e340, 0xa1e340)
NFS4_AT(DAT_00a1e344, 0xa1e344)
NFS4_AT(g_locked_desc, 0xa1e350)
NFS4_AT(DAT_00a1e370, 0xa1e370)
NFS4_AT(DAT_00a1e374, 0xa1e374)
NFS4_AT(DAT_00a1e378, 0xa1e378)

#pragma pack(push, 1)
struct nfs4_cdata_t {
    void * p_589990;
    unsigned char b_589994[0xc];
    void * p_5899a0;
    unsigned char b_5899a4[0xc];
    void * p_5899b0;
    unsigned char b_5899b4[0x4c];
    unsigned char b_589a00[0x14];
    void * p_589a14;
    unsigned char b_589a18[0x8];
    void * p_589a20;
    unsigned char b_589a24[0xc];
    void * p_589a30;
    unsigned char b_589a34[0xc];
    void * p_589a40;
    unsigned char b_589a44[0xc];
    void * p_589a50;
    unsigned char b_589a54[0xc];
    void * p_589a60;
    unsigned char b_589a64[0xc];
    void * p_589a70;
    unsigned char b_589a74[0xc];
    void * p_589a80;
    unsigned char b_589a84[0xc];
    void * p_589a90;
    unsigned char b_589a94[0xc];
    void * p_589aa0;
    unsigned char b_589aa4[0xc];
    void * p_589ab0;
    unsigned char b_589ab4[0xc];
    void * p_589ac0;
    unsigned char b_589ac4[0xc];
    void * p_589ad0;
    unsigned char b_589ad4[0x20c];
    unsigned char b_589ce0[0x14];
    void * p_589cf4;
};
#pragma pack(pop)
extern struct nfs4_cdata_t nfs4_cdata;

/* DirectInput data formats of dinput.lib (c_dfDIMouse, c_dfDIJoystick, with their object arrays): 0x589990-0x589cf8 of .code; seg060.c uses c_dfDIMouse (0x589a00) and c_dfDIJoystick (0x589ce0) */
struct nfs4_cdata_t nfs4_cdata = {
    NFS4D(0x5c96d0),
    "\000\000\000\000\003\377\377",
    NFS4D(0x5c96c0),
    "\004\000\000\000\003\377\377",
    NFS4D(0x5c96b0),
    "\010\000\000\000\003\377\377\200\000\000\000\000\000\000\000\000\014\000"
        "\000\000\014\377\377\000\000\000\000\000\000\000\000\000\015\000\000\000"
        "\014\377\377\000\000\000\000\000\000\000\000\000\016\000\000\000\014\377"
        "\377\200\000\000\000\000\000\000\000\000\017\000\000\000\014\377\377\200",
    "\030\000\000\000\020\000\000\000\002\000\000\000\020\000\000\000\007",
    NFS4CD(0x589990),
    {0},
    NFS4D(0x5c96d0),
    "\000\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c96c0),
    "\004\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c96b0),
    "\010\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c9730),
    "\014\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c9720),
    "\020\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c9710),
    "\024\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c9700),
    "\030\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c9700),
    "\034\000\000\000\003\377\377\200\000\001",
    NFS4D(0x5c96f0),
    " \000\000\000\020\377\377\200",
    NFS4D(0x5c96f0),
    "$\000\000\000\020\377\377\200",
    NFS4D(0x5c96f0),
    "(\000\000\000\020\377\377\200",
    NFS4D(0x5c96f0),
    ",\000\000\000\020\377\377\200\000\000\000\000\000\000\000\0000\000\000"
        "\000\014\377\377\200\000\000\000\000\000\000\000\0001\000\000\000\014"
        "\377\377\200\000\000\000\000\000\000\000\0002\000\000\000\014\377\377"
        "\200\000\000\000\000\000\000\000\0003\000\000\000\014\377\377\200\000"
        "\000\000\000\000\000\000\0004\000\000\000\014\377\377\200\000\000\000"
        "\000\000\000\000\0005\000\000\000\014\377\377\200\000\000\000\000\000"
        "\000\000\0006\000\000\000\014\377\377\200\000\000\000\000\000\000\000"
        "\0007\000\000\000\014\377\377\200\000\000\000\000\000\000\000\0008\000"
        "\000\000\014\377\377\200\000\000\000\000\000\000\000\0009\000\000\000"
        "\014\377\377\200\000\000\000\000\000\000\000\000:\000\000\000\014\377"
        "\377\200\000\000\000\000\000\000\000\000;\000\000\000\014\377\377\200"
        "\000\000\000\000\000\000\000\000<\000\000\000\014\377\377\200\000\000"
        "\000\000\000\000\000\000=\000\000\000\014\377\377\200\000\000\000\000"
        "\000\000\000\000>\000\000\000\014\377\377\200\000\000\000\000\000\000"
        "\000\000\077\000\000\000\014\377\377\200\000\000\000\000\000\000\000\000"
        "@\000\000\000\014\377\377\200\000\000\000\000\000\000\000\000A\000\000"
        "\000\014\377\377\200\000\000\000\000\000\000\000\000B\000\000\000\014"
        "\377\377\200\000\000\000\000\000\000\000\000C\000\000\000\014\377\377"
        "\200\000\000\000\000\000\000\000\000D\000\000\000\014\377\377\200\000"
        "\000\000\000\000\000\000\000E\000\000\000\014\377\377\200\000\000\000"
        "\000\000\000\000\000F\000\000\000\014\377\377\200\000\000\000\000\000"
        "\000\000\000G\000\000\000\014\377\377\200\000\000\000\000\000\000\000"
        "\000H\000\000\000\014\377\377\200\000\000\000\000\000\000\000\000I\000"
        "\000\000\014\377\377\200\000\000\000\000\000\000\000\000J\000\000\000"
        "\014\377\377\200\000\000\000\000\000\000\000\000K\000\000\000\014\377"
        "\377\200\000\000\000\000\000\000\000\000L\000\000\000\014\377\377\200"
        "\000\000\000\000\000\000\000\000M\000\000\000\014\377\377\200\000\000"
        "\000\000\000\000\000\000N\000\000\000\014\377\377\200\000\000\000\000"
        "\000\000\000\000O\000\000\000\014\377\377\200",
    "\030\000\000\000\020\000\000\000\001\000\000\000P\000\000\000,",
    NFS4CD(0x589a20),
};

/* aligned to 256 bytes, so every address keeps its low 8 bits as in nfs4.exe (spec R08b D26) */
#ifdef __GNUC__
__attribute__((aligned(256)))
#endif
struct nfs4_data_t nfs4_data_org;

/* spec A05: the values of the initialized part; its fields are the ones of the block up to the .bss */
#define NFS4_DATA_INIT_PART
#include "nfs4_data_struct.h"
#undef NFS4_DATA_INIT_PART
typedef char nfs4_data_init_size[sizeof(struct nfs4_data_init_t) == NFS4_DATA_INIT_SIZE ? 1 : -1];
typedef char nfs4_data_init_end[offsetof(struct nfs4_data_t, b_5cb000) == NFS4_DATA_INIT_SIZE ? 1 : -1];

extern const struct nfs4_data_init_t nfs4_data_init;
const struct nfs4_data_init_t nfs4_data_init = {
    NFS4RVA(0x58f0dc),    /* .idata: the import descriptors */
    {0},
    NFS4RVA(0x58f82c),
    NFS4RVA(0x58f484),
    NFS4RVA(0x58f0e8),
    {0},
    NFS4RVA(0x58f836),
    NFS4RVA(0x58f490),
    NFS4RVA(0x58f100),
    {0},
    NFS4RVA(0x58f843),
    NFS4RVA(0x58f4a8),
    NFS4RVA(0x58f108),
    {0},
    NFS4RVA(0x58f84f),
    NFS4RVA(0x58f4b0),
    NFS4RVA(0x58f114),
    {0},
    NFS4RVA(0x58f859),
    NFS4RVA(0x58f4bc),
    NFS4RVA(0x58f300),
    {0},
    NFS4RVA(0x58f866),
    NFS4RVA(0x58f6a8),
    NFS4RVA(0x58f330),
    {0},
    NFS4RVA(0x58f870),
    NFS4RVA(0x58f6d8),
    NFS4RVA(0x58f340),
    {0},
    NFS4RVA(0x58f87c),
    NFS4RVA(0x58f6e8),
    NFS4RVA(0x58f3a8),
    {0},
    NFS4RVA(0x58f888),
    NFS4RVA(0x58f750),
    NFS4RVA(0x58f47c),
    {0},
    NFS4RVA(0x58f893),
    NFS4RVA(0x58f824),
    {0},
    NFS4RVA(0x58f89e),
    NFS4RVA(0x58f8ae),
    {0},
    NFS4RVA(0x58f8c0),
    NFS4RVA(0x58f8ce),
    NFS4RVA(0x58f8dc),
    NFS4RVA(0x58f8ec),
    NFS4RVA(0x58f900),
    {0},
    NFS4RVA(0x58f912),
    {0},
    NFS4RVA(0x58f922),
    NFS4RVA(0x58f936),
    {0},
    NFS4RVA(0x58f94e),
    NFS4RVA(0x58f95c),
    NFS4RVA(0x58f96e),
    NFS4RVA(0x58f982),
    NFS4RVA(0x58f992),
    NFS4RVA(0x58f9a0),
    NFS4RVA(0x58f9b6),
    NFS4RVA(0x58f9c6),
    NFS4RVA(0x58f9d8),
    NFS4RVA(0x58f9e8),
    NFS4RVA(0x58f9f6),
    NFS4RVA(0x58fa0e),
    NFS4RVA(0x58fa1c),
    NFS4RVA(0x58fa2e),
    NFS4RVA(0x58fa46),
    NFS4RVA(0x58fa5c),
    NFS4RVA(0x58fa6a),
    NFS4RVA(0x58fa78),
    NFS4RVA(0x58fa84),
    NFS4RVA(0x58fa96),
    NFS4RVA(0x58faa6),
    NFS4RVA(0x58faba),
    NFS4RVA(0x58fad4),
    NFS4RVA(0x58fae2),
    NFS4RVA(0x58faec),
    NFS4RVA(0x58faf8),
    NFS4RVA(0x58fb0e),
    NFS4RVA(0x58fb22),
    NFS4RVA(0x58fb32),
    NFS4RVA(0x58fb44),
    NFS4RVA(0x58fb56),
    NFS4RVA(0x58fb68),
    NFS4RVA(0x58fb80),
    NFS4RVA(0x58fb94),
    NFS4RVA(0x58fbaa),
    NFS4RVA(0x58fbc0),
    NFS4RVA(0x58fbd4),
    NFS4RVA(0x58fbe8),
    NFS4RVA(0x58fbf8),
    NFS4RVA(0x58fc10),
    NFS4RVA(0x58fc26),
    NFS4RVA(0x58fc3c),
    NFS4RVA(0x58fc4a),
    NFS4RVA(0x58fc58),
    NFS4RVA(0x58fc66),
    NFS4RVA(0x58fc7a),
    NFS4RVA(0x58fc8a),
    NFS4RVA(0x58fc9a),
    NFS4RVA(0x58fcb4),
    NFS4RVA(0x58fcc8),
    NFS4RVA(0x58fcde),
    NFS4RVA(0x58fcf4),
    NFS4RVA(0x58fd08),
    NFS4RVA(0x58fd14),
    NFS4RVA(0x58fd2a),
    NFS4RVA(0x58fd46),
    NFS4RVA(0x58fd58),
    NFS4RVA(0x58fd6a),
    NFS4RVA(0x58fd7a),
    NFS4RVA(0x58fd8a),
    NFS4RVA(0x58fd9e),
    NFS4RVA(0x58fdae),
    NFS4RVA(0x58fdc8),
    NFS4RVA(0x58fde0),
    NFS4RVA(0x58fdee),
    NFS4RVA(0x58fe0a),
    NFS4RVA(0x58fe18),
    NFS4RVA(0x58fe26),
    NFS4RVA(0x58fe3c),
    NFS4RVA(0x58fe58),
    NFS4RVA(0x58fe70),
    NFS4RVA(0x58fe80),
    NFS4RVA(0x58fe90),
    NFS4RVA(0x58fe9c),
    NFS4RVA(0x58feb2),
    NFS4RVA(0x58fec0),
    NFS4RVA(0x58fed6),
    NFS4RVA(0x58fee4),
    NFS4RVA(0x58fef0),
    NFS4RVA(0x58ff02),
    NFS4RVA(0x58ff16),
    NFS4RVA(0x58ff22),
    NFS4RVA(0x58ff36),
    NFS4RVA(0x58ff44),
    NFS4RVA(0x58ff54),
    NFS4RVA(0x58ff60),
    NFS4RVA(0x58ff70),
    NFS4RVA(0x58ff82),
    NFS4RVA(0x58ff9a),
    NFS4RVA(0x58ffac),
    NFS4RVA(0x58ffc4),
    NFS4RVA(0x58ffd4),
    NFS4RVA(0x58ffee),
    NFS4RVA(0x590008),
    NFS4RVA(0x590018),
    NFS4RVA(0x590024),
    NFS4RVA(0x59003a),
    NFS4RVA(0x59004c),
    NFS4RVA(0x59005c),
    NFS4RVA(0x59006c),
    NFS4RVA(0x590080),
    NFS4RVA(0x59009e),
    NFS4RVA(0x5900a6),
    NFS4RVA(0x5900b0),
    NFS4RVA(0x5900c2),
    NFS4RVA(0x5900ce),
    NFS4RVA(0x5900d8),
    NFS4RVA(0x5900e6),
    NFS4RVA(0x5900f4),
    NFS4RVA(0x590110),
    NFS4RVA(0x590122),
    NFS4RVA(0x590132),
    NFS4RVA(0x590140),
    NFS4RVA(0x590150),
    NFS4RVA(0x59016c),
    NFS4RVA(0x590182),
    NFS4RVA(0x590198),
    NFS4RVA(0x5901a2),
    NFS4RVA(0x5901b2),
    NFS4RVA(0x5901be),
    NFS4RVA(0x5901dc),
    NFS4RVA(0x5901e6),
    {0},
    NFS4RVA(0x5901f0),
    NFS4RVA(0x590202),
    NFS4RVA(0x59021c),
    NFS4RVA(0x590234),
    NFS4RVA(0x590248),
    NFS4RVA(0x59025a),
    NFS4RVA(0x590274),
    NFS4RVA(0x590286),
    NFS4RVA(0x590296),
    NFS4RVA(0x5902a8),
    NFS4RVA(0x5902b8),
    {0},
    NFS4RVA(0x5902c8),
    NFS4RVA(0x5902de),
    NFS4RVA(0x5902f8),
    "\000\000\000\0009\000\000\2004\000\000\200\012\000\000\200\017\000\000"
        "\200\015\000\000\200\026\000\000\200\004\000\000\200\001\000\000\200\227"
        "\000\000\200\023\000\000\200o\000\000\200\020\000\000\200\014\000\000"
        "\200\021\000\000\200\022\000\000\200\006\000\000\200\002\000\000\200\024"
        "\000\000\200\011\000\000\200\025\000\000\200\013\000\000\200t\000\000"
        "\200\003\000\000\200\027\000\000\200s\000\000\200",
    NFS4RVA(0x59030a),
    NFS4RVA(0x59031e),
    NFS4RVA(0x59032c),
    NFS4RVA(0x59033e),
    NFS4RVA(0x59034c),
    NFS4RVA(0x59035e),
    NFS4RVA(0x590370),
    NFS4RVA(0x590382),
    NFS4RVA(0x59039a),
    NFS4RVA(0x5903a8),
    NFS4RVA(0x5903c2),
    NFS4RVA(0x5903d4),
    NFS4RVA(0x5903e6),
    NFS4RVA(0x5903f8),
    NFS4RVA(0x59040a),
    NFS4RVA(0x59041c),
    NFS4RVA(0x59042c),
    NFS4RVA(0x590440),
    NFS4RVA(0x59044c),
    NFS4RVA(0x59045a),
    NFS4RVA(0x59046e),
    NFS4RVA(0x59047e),
    NFS4RVA(0x590492),
    NFS4RVA(0x5904a0),
    NFS4RVA(0x5904b2),
    NFS4RVA(0x5904c0),
    NFS4RVA(0x5904d4),
    NFS4RVA(0x5904e2),
    NFS4RVA(0x5904f4),
    NFS4RVA(0x590500),
    NFS4RVA(0x59050e),
    NFS4RVA(0x59051a),
    NFS4RVA(0x590528),
    NFS4RVA(0x590538),
    NFS4RVA(0x59054a),
    NFS4RVA(0x590560),
    NFS4RVA(0x590572),
    NFS4RVA(0x590588),
    NFS4RVA(0x59059a),
    NFS4RVA(0x5905a6),
    NFS4RVA(0x5905b6),
    NFS4RVA(0x5905cc),
    NFS4RVA(0x5905dc),
    NFS4RVA(0x5905f0),
    NFS4RVA(0x5905fe),
    NFS4RVA(0x59060c),
    NFS4RVA(0x59061e),
    NFS4RVA(0x590636),
    NFS4RVA(0x59064a),
    NFS4RVA(0x590660),
    NFS4RVA(0x590674),
    NFS4RVA(0x590682),
    {0},
    NFS4RVA(0x59068e),
    {0},
    NFS4RVA(0x58f89e),
    NFS4RVA(0x58f8ae),
    {0},
    NFS4RVA(0x58f8c0),
    NFS4RVA(0x58f8ce),
    NFS4RVA(0x58f8dc),
    NFS4RVA(0x58f8ec),
    NFS4RVA(0x58f900),
    {0},
    NFS4RVA(0x58f912),
    {0},
    NFS4RVA(0x58f922),
    NFS4RVA(0x58f936),
    {0},
    NFS4RVA(0x58f94e),
    NFS4RVA(0x58f95c),
    NFS4RVA(0x58f96e),
    NFS4RVA(0x58f982),
    NFS4RVA(0x58f992),
    NFS4RVA(0x58f9a0),
    NFS4RVA(0x58f9b6),
    NFS4RVA(0x58f9c6),
    NFS4RVA(0x58f9d8),
    NFS4RVA(0x58f9e8),
    NFS4RVA(0x58f9f6),
    NFS4RVA(0x58fa0e),
    NFS4RVA(0x58fa1c),
    NFS4RVA(0x58fa2e),
    NFS4RVA(0x58fa46),
    NFS4RVA(0x58fa5c),
    NFS4RVA(0x58fa6a),
    NFS4RVA(0x58fa78),
    NFS4RVA(0x58fa84),
    NFS4RVA(0x58fa96),
    NFS4RVA(0x58faa6),
    NFS4RVA(0x58faba),
    NFS4RVA(0x58fad4),
    NFS4RVA(0x58fae2),
    NFS4RVA(0x58faec),
    NFS4RVA(0x58faf8),
    NFS4RVA(0x58fb0e),
    NFS4RVA(0x58fb22),
    NFS4RVA(0x58fb32),
    NFS4RVA(0x58fb44),
    NFS4RVA(0x58fb56),
    NFS4RVA(0x58fb68),
    NFS4RVA(0x58fb80),
    NFS4RVA(0x58fb94),
    NFS4RVA(0x58fbaa),
    NFS4RVA(0x58fbc0),
    NFS4RVA(0x58fbd4),
    NFS4RVA(0x58fbe8),
    NFS4RVA(0x58fbf8),
    NFS4RVA(0x58fc10),
    NFS4RVA(0x58fc26),
    NFS4RVA(0x58fc3c),
    NFS4RVA(0x58fc4a),
    NFS4RVA(0x58fc58),
    NFS4RVA(0x58fc66),
    NFS4RVA(0x58fc7a),
    NFS4RVA(0x58fc8a),
    NFS4RVA(0x58fc9a),
    NFS4RVA(0x58fcb4),
    NFS4RVA(0x58fcc8),
    NFS4RVA(0x58fcde),
    NFS4RVA(0x58fcf4),
    NFS4RVA(0x58fd08),
    NFS4RVA(0x58fd14),
    NFS4RVA(0x58fd2a),
    NFS4RVA(0x58fd46),
    NFS4RVA(0x58fd58),
    NFS4RVA(0x58fd6a),
    NFS4RVA(0x58fd7a),
    NFS4RVA(0x58fd8a),
    NFS4RVA(0x58fd9e),
    NFS4RVA(0x58fdae),
    NFS4RVA(0x58fdc8),
    NFS4RVA(0x58fde0),
    NFS4RVA(0x58fdee),
    NFS4RVA(0x58fe0a),
    NFS4RVA(0x58fe18),
    NFS4RVA(0x58fe26),
    NFS4RVA(0x58fe3c),
    NFS4RVA(0x58fe58),
    NFS4RVA(0x58fe70),
    NFS4RVA(0x58fe80),
    NFS4RVA(0x58fe90),
    NFS4RVA(0x58fe9c),
    NFS4RVA(0x58feb2),
    NFS4RVA(0x58fec0),
    NFS4RVA(0x58fed6),
    NFS4RVA(0x58fee4),
    NFS4RVA(0x58fef0),
    NFS4RVA(0x58ff02),
    NFS4RVA(0x58ff16),
    NFS4RVA(0x58ff22),
    NFS4RVA(0x58ff36),
    NFS4RVA(0x58ff44),
    NFS4RVA(0x58ff54),
    NFS4RVA(0x58ff60),
    NFS4RVA(0x58ff70),
    NFS4RVA(0x58ff82),
    NFS4RVA(0x58ff9a),
    NFS4RVA(0x58ffac),
    NFS4RVA(0x58ffc4),
    NFS4RVA(0x58ffd4),
    NFS4RVA(0x58ffee),
    NFS4RVA(0x590008),
    NFS4RVA(0x590018),
    NFS4RVA(0x590024),
    NFS4RVA(0x59003a),
    NFS4RVA(0x59004c),
    NFS4RVA(0x59005c),
    NFS4RVA(0x59006c),
    NFS4RVA(0x590080),
    NFS4RVA(0x59009e),
    NFS4RVA(0x5900a6),
    NFS4RVA(0x5900b0),
    NFS4RVA(0x5900c2),
    NFS4RVA(0x5900ce),
    NFS4RVA(0x5900d8),
    NFS4RVA(0x5900e6),
    NFS4RVA(0x5900f4),
    NFS4RVA(0x590110),
    NFS4RVA(0x590122),
    NFS4RVA(0x590132),
    NFS4RVA(0x590140),
    NFS4RVA(0x590150),
    NFS4RVA(0x59016c),
    NFS4RVA(0x590182),
    NFS4RVA(0x590198),
    NFS4RVA(0x5901a2),
    NFS4RVA(0x5901b2),
    NFS4RVA(0x5901be),
    NFS4RVA(0x5901dc),
    NFS4RVA(0x5901e6),
    {0},
    NFS4RVA(0x5901f0),
    NFS4RVA(0x590202),
    NFS4RVA(0x59021c),
    NFS4RVA(0x590234),
    NFS4RVA(0x590248),
    NFS4RVA(0x59025a),
    NFS4RVA(0x590274),
    NFS4RVA(0x590286),
    NFS4RVA(0x590296),
    NFS4RVA(0x5902a8),
    NFS4RVA(0x5902b8),
    {0},
    NFS4RVA(0x5902c8),
    NFS4RVA(0x5902de),
    NFS4RVA(0x5902f8),
    {0},
    "9\000\000\200",
    "4\000\000\200",
    "\012\000\000\200",
    "\017\000\000\200",
    "\015\000\000\200",
    "\026\000\000\200",
    "\004\000\000\200",
    "\001\000\000\200",
    "\227\000\000\200",
    "\023\000\000\200",
    "o\000\000\200",
    "\020\000\000\200",
    "\014\000\000\200",
    "\021\000\000\200",
    "\022\000\000\200",
    "\006\000\000\200",
    "\002\000\000\200",
    "\024\000\000\200",
    "\011\000\000\200",
    "\025\000\000\200",
    "\013\000\000\200",
    "t\000\000\200",
    "\003\000\000\200",
    "\027\000\000\200",
    "s\000\000\200",
    NFS4RVA(0x59030a),
    NFS4RVA(0x59031e),
    NFS4RVA(0x59032c),
    NFS4RVA(0x59033e),
    NFS4RVA(0x59034c),
    NFS4RVA(0x59035e),
    NFS4RVA(0x590370),
    NFS4RVA(0x590382),
    NFS4RVA(0x59039a),
    NFS4RVA(0x5903a8),
    NFS4RVA(0x5903c2),
    NFS4RVA(0x5903d4),
    NFS4RVA(0x5903e6),
    NFS4RVA(0x5903f8),
    NFS4RVA(0x59040a),
    NFS4RVA(0x59041c),
    NFS4RVA(0x59042c),
    NFS4RVA(0x590440),
    NFS4RVA(0x59044c),
    NFS4RVA(0x59045a),
    NFS4RVA(0x59046e),
    NFS4RVA(0x59047e),
    NFS4RVA(0x590492),
    NFS4RVA(0x5904a0),
    NFS4RVA(0x5904b2),
    NFS4RVA(0x5904c0),
    NFS4RVA(0x5904d4),
    NFS4RVA(0x5904e2),
    NFS4RVA(0x5904f4),
    NFS4RVA(0x590500),
    NFS4RVA(0x59050e),
    NFS4RVA(0x59051a),
    NFS4RVA(0x590528),
    NFS4RVA(0x590538),
    NFS4RVA(0x59054a),
    NFS4RVA(0x590560),
    NFS4RVA(0x590572),
    NFS4RVA(0x590588),
    NFS4RVA(0x59059a),
    NFS4RVA(0x5905a6),
    NFS4RVA(0x5905b6),
    NFS4RVA(0x5905cc),
    NFS4RVA(0x5905dc),
    NFS4RVA(0x5905f0),
    NFS4RVA(0x5905fe),
    NFS4RVA(0x59060c),
    NFS4RVA(0x59061e),
    NFS4RVA(0x590636),
    NFS4RVA(0x59064a),
    NFS4RVA(0x590660),
    NFS4RVA(0x590674),
    NFS4RVA(0x590682),
    {0},
    NFS4RVA(0x59068e),
    "\000\000\000\000GDI32.dll\000ADVAPI32.dll\000SHELL32.dll\000DDRAW.dll"
        "\000KERNEL32.dll\000WINMM.dll\000VERSION.dll\000WSOCK32.dll\000USER32.dl"
        "l\000DINPUT.dll\000\001\000GetDeviceCaps\000\002\000GetStockObject\000"
        "\000\001\000RegCloseKey\000\002\000RegFlushKey\000\003\000RegOpenKeyExA"
        "\000\004\000RegQueryValueExA\000\000\005\000RegSetValueExA\000\000\001"
        "\000ShellExecuteA\000\001\000DirectDrawCreate\000\000\002\000DirectDrawE"
        "numerateA\000\000\001\000CloseHandle\000\002\000CompareFileTime\000\003"
        "\000CreateDirectoryA\000\000\004\000CreateEventA\000\000\005\000CreateFi"
        "leA\000\006\000CreateFileMappingA\000\000\007\000CreateMutexA\000\000"
        "\010\000CreateProcessA\000\000\011\000CreateThread\000\000\012\000DebugB"
        "reak\000\000\013\000DeleteCriticalSection\000\014\000DeleteFileA\000\015"
        "\000DuplicateHandle\000\016\000EnterCriticalSection\000\000\017\000Escap"
        "eCommFunction\000\000\020\000ExitProcess\000\021\000ExitThread\000\000"
        "\022\000FindClose\000\023\000FindFirstFileA\000\000\024\000FindNextFileA"
        "\000\025\000FlushFileBuffers\000\000\026\000FreeEnvironmentStringsA\000"
        "\027\000FreeLibrary\000\030\000GetACP\000\000\031\000GetCPInfo\000\032"
        "\000GetCommModemStatus\000\000\033\000GetCommProperties\000\034\000GetCo"
        "mmState\000\000\035\000GetCommandLineA\000\036\000GetCommandLineW\000"
        "\037\000GetConsoleMode\000\000 \000GetCurrentDirectoryA\000\000!\000GetC"
        "urrentProcess\000\042\000GetCurrentProcessId\000#\000GetCurrentThreadId"
        "\000\000$\000GetCurrentThread\000\000%\000GetDiskFreeSpaceA\000&\000GetD"
        "riveTypeA\000'\000GetEnvironmentStrings\000(\000GetExitCodeProcess\000"
        "\000)\000GetFileAttributesA\000\000*\000GetFileSize\000+\000GetFileTime"
        "\000,\000GetFileType\000-\000GetFullPathNameA\000\000.\000GetLastError"
        "\000\000/\000GetLocalTime\000\0000\000GetLogicalDriveStringsA\0001\000Ge"
        "tLogicalDrives\000\0002\000GetModuleFileNameA\000\0003\000GetModuleFileN"
        "ameW\000\0004\000GetModuleHandleA\000\0005\000GetOEMCP\000\0006\000GetOv"
        "erlappedResult\000A\002GetPrivateProfileStringA\000\0008\000GetProcAddre"
        "ss\000\0009\000GetStartupInfoA\000:\000GetStdHandle\000\000;\000GetSyste"
        "mInfo\000<\000GetThreadPriority\000=\000GetTickCount\000\000>\000GetTime"
        "ZoneInformation\000\000;\002GetPrivateProfileIntA\000@\000GetVersion\000"
        "\000=\002GetPrivateProfileSectionA\000B\000GlobalAlloc\000C\000GlobalFre"
        "e\000\000D\000GlobalMemoryStatus\000\000E\000InitializeCriticalSection"
        "\000F\000LeaveCriticalSection\000\000G\000LoadLibraryA\000\000H\000MapVi"
        "ewOfFile\000I\000MoveFileA\000J\000MultiByteToWideChar\000K\000OpenMutex"
        "A\000\000L\000OutputDebugStringA\000\000M\000PulseEvent\000\000N\000Purg"
        "eComm\000O\000RaiseException\000\000P\000ReadConsoleInputA\000Q\000ReadF"
        "ile\000\000R\000RemoveDirectoryA\000\000S\000ResetEvent\000\000T\000Resu"
        "meThread\000\000U\000RtlUnwind\000V\000SetCommState\000\000W\000SetCommT"
        "imeouts\000X\000SetConsoleCtrlHandler\000Y\000SetConsoleMode\000\000Z"
        "\000SetCurrentDirectoryA\000\000[\000SetEndOfFile\000\000\134\000SetEnvi"
        "ronmentVariableA\000]\000SetEnvironmentVariableW\000^\000SetErrorMode"
        "\000\000_\000SetEvent\000\000`\000SetFileAttributesA\000\000a\000SetFile"
        "Pointer\000\000b\000SetLastError\000\000c\000SetStdHandle\000\000d\000Se"
        "tThreadPriority\000e\000SetUnhandledExceptionFilter\000f\000Sleep\000g"
        "\000SleepEx\000h\000TerminateThread\000i\000TlsAlloc\000\000j\000TlsFree"
        "\000k\000TlsGetValue\000l\000TlsSetValue\000m\000UnhandledExceptionFilte"
        "r\000\000n\000UnmapViewOfFile\000o\000VirtualAlloc\000\000p\000VirtualFr"
        "ee\000q\000VirtualQuery\000\000r\000WaitForMultipleObjectsEx\000\000s"
        "\000WaitForSingleObject\000t\000WideCharToMultiByte\000u\000WinExec\000v"
        "\000WriteConsoleA\000w\000WriteFile\000/\005WritePrivateProfileStringA"
        "\000\000y\000_lclose\000z\000_lopen\000\000\001\000mciSendStringA\000"
        "\000\002\000mixerGetControlDetailsA\000\003\000mixerGetLineControlsA\000"
        "\004\000mixerGetLineInfoA\000\005\000mixerGetNumDevs\000\006\000mixerSet"
        "ControlDetails\000\000\007\000timeBeginPeriod\000\010\000timeEndPeriod"
        "\000\011\000timeGetDevCaps\000\000\012\000timeKillEvent\000\013\000timeS"
        "etEvent\000\000\001\000GetFileVersionInfoA\000\002\000GetFileVersionInfo"
        "SizeA\000\003\000VerQueryValueA\000\000\001\000AdjustWindowRect\000\000"
        "\002\000BeginPaint\000\000\003\000CallNextHookEx\000\000\004\000CharUppe"
        "rA\000\000\005\000CharUpperBuffA\000\000\006\000ClientToScreen\000\000"
        "\007\000CreateWindowExA\000\010\000DdeClientTransaction\000\000\011\000D"
        "deConnect\000\000\012\000DdeCreateStringHandleA\000\000\013\000DdeGetLas"
        "tError\000\014\000DdeInitializeA\000\000\015\000DdeQueryStringA\000\016"
        "\000DdeUninitialize\000\017\000DefWindowProcA\000\000\020\000DestroyWind"
        "ow\000\021\000DispatchMessageA\000\000\022\000EndPaint\000\000\023\000Fi"
        "ndWindowA\000\024\000GetAsyncKeyState\000\000\025\000GetClientRect\000"
        "\026\000GetDesktopWindow\000\000\027\000GetKeyState\000\030\000GetKeyboa"
        "rdType\000\031\000GetMessageA\000\032\000GetSystemMetrics\000\000\033"
        "\000GetWindowDC\000\034\000GetWindowLongA\000\000\035\000IsIconic\000"
        "\000\036\000LoadCursorA\000\037\000LoadIconA\000 \000MessageBoxA\000!"
        "\000PostMessageA\000\000\042\000PostQuitMessage\000#\000PostThreadMessag"
        "eA\000\000$\000RegisterClassA\000\000%\000SendNotifyMessageA\000\000&"
        "\000SetActiveWindow\000'\000SetCursor\000(\000SetCursorPos\000\000)\000S"
        "etForegroundWindow\000*\000SetWindowPos\000\000+\000SetWindowsHookExA"
        "\000,\000ShowCursor\000\000-\000ShowWindow\000\000.\000SwapMouseButton"
        "\000/\000SystemParametersInfoA\0000\000TranslateMessage\000\0001\000Unho"
        "okWindowsHookEx\0002\000UnregisterClassA\000\0003\000keybd_event\0004"
        "\000wsprintfA\000\001\000DirectInputCreateA",
    /* .data 0x591000-0x5cb000 */
    "\001\001\001",
    "RAM\000%s(%d) %s()\012\000\000\000\000CALLED FROM %s(%d) %s()\012\000"
        "\000\000\000wt\000\000abortmsg.txt\000\000\000\000Abort message:",
    0.00097656,
    0.0009765625,
    0.5,
    16.0,
    0.2,
    4.0,
    0.08,
    0.2,
    3.0,
    {0.10000000149011612},
    5.81139,
    0.95,
    0.8,
    15.64605,
    3.0,
    84.93569946289062,
    120.0,
    0.011773612273755323,
    0.21666666666666667,
    0.5,
    0.2,
    0.4,
    1.2,
    22.3515,
    3.0,
    1.2,
    6.5,
    0.4,
    17.8812,
    44.703,
    26.8218,
    37.99755,
    13.4109,
    {60.0},
    0.2,
    0.75,
    0.7,
    0.5,
    0.01,
    1.2,
    0.16666666666666666,
    200.0,
    -0.25,
    0.00097656,
    17.8812,
    3.0,
    0.16666666666666666,
    20.0,
    0.00391,
    20.0,
    0.00391,
    1.6,
    1.1,
    0.95,
    0.85,
    0.01,
    {3.0},
    26.8218,
    0.16666666666666666,
    1.2,
    35.0,
    0.8,
    0.5,
    0.1,
    0.6,
    0.2,
    "EBEBE",
    "CACAC",
    "PBP",
    "T",
    "CAG",
    "P",
    "GCP",
    "TBP",
    8.9406,
    0.25,
    0.5,
    5.0,
    0.9,
    {3.0},
    0.5,
    {100.0},
    -3.0,
    "Ace\000Scream\000Gotcha\000Bully\000Sleepy\000Bogey\000Wild 1\000Shield"
        "\000Smooth\000Trigger\000Blue\000Moose\000Blender\000Fancy\000Sterno\000"
        "DedBeat\000Ram Rod\000Gotcha\000Wild 1\000Ace\000LedFoot\000Muligan\000C"
        "UL8TR\000GO4GOLD\000BigJim\000TunaBoy\000MAC\000GaarMan\000MadMan\000Sco"
        "rch\000Cheetah\000I-R8\000DiamndX\000Tornado\000Bulls I\000Beefy\000Pico"
        "\000Dante\000McGoo\000DKM1966\000Crusty\000Woosh\0001-2Beat\000Grussed"
        "\000Crusher\000Bomple\000Troll\000Ferris\000Scream\000Rasta\000Tortus"
        "\000Rapido\000Fat Cat\000Jammin\000RbbrNck\000Deep6\000Anile8\000McGee"
        "\000Mr Game\000J  A  M\000Hombre\000Bundles\000Wrecker\000Naasty\000Slee"
        "py\000Bogey\000Bully\000Jynx\000Hare\000REV\000See Ya!\000EOL",
    0.5,
    15.0,
    7.0,
    0.5,
    300.0,
    0.9,
    3.0,
    490000.0,
    10.0,
    10.0,
    -0.5,
    10.0,
    0.4,
    20.0,
    0.8,
    0.2,
    0.5,
    0.5,
    2.0,
    3.0,
    -5.0,
    0.5,
    {6.2831854820251465},
    0.5,
    {0.9800000190734863},
    2.0,
    1.0499999523162842,
    0.46000000834465027,
    -0.01,
    -0.5,
    0.8999999761581421,
    0.949999988079071,
    1.2999999523162842,
    1.149999976158142,
    1.399999976158142,
    1.2000000476837158,
    1.5,
    12.0,
    0.98,
    0.99,
    0.5,
    0.25,
    0.10000000149011612,
    -0.5,
    2.0,
    0.00097656,
    0.0009765625,
    0.5,
    0.159154943092,
    -0.5,
    -1.0,
    -12.0,
    65536.0,
    22.3515,
    0.95,
    0.98,
    0.85,
    0.5,
    5.0,
    -10.0,
    0.1,
    0.2,
    "slip %0.2f",
    0.5,
    0.001500000013038516,
    0.5,
    4.0,
    0.800000011920929,
    0.25,
    0.25,
    -7.0,
    0.15,
    6.2831853,
    16.410900115966797,
    "slip %0.2f",
    0.05,
    10.0,
    0.5,
    0.5,
    4.0,
    {0.25},
    0.25,
    0.0125,
    {-3.0},
    0.8,
    {2.0},
    1.5,
    0.9,
    1.25,
    0.95,
    1.1,
    0.05,
    10.0,
    {0.5},
    0.5,
    {-3.0},
    0.25,
    0.8,
    1.5,
    0.9,
    1.25,
    0.95,
    1.1,
    {0.03999999910593033},
    2.5,
    {0.5},
    13.4109,
    13.4109,
    {4.0},
    0.9,
    65536.0,
    0.949999988079071,
    1.100000023841858,
    0.9100000262260437,
    {1.0499999523162842},
    1.05,
    0.95,
    0.97,
    0.5,
    0.125,
    {-1.0},
    0.21666666666666667,
    2.0,
    0.05000000074505806,
    0.004999999888241291,
    1.0499999523162842,
    67.0545,
    -67.0545,
    {1.100000023841858},
    0.21666666666666667,
    2.5,
    0.8999999761581421,
    6.0,
    0.75,
    0.5,
    2.5,
    0.21666666666666667,
    {2.5},
    0.21666666666666667,
    0.16666666666666666,
    -0.5,
    -0.1,
    -1.3,
    10.0,
    5.0,
    3.0,
    -67.0545,
    0.045774224105044226,
    20.11635,
    0.8,
    3.0,
    "%s%s.viv\000B\000%sIPspch%s.viv\000%sIPspchA%s.viv\000%sIPspchA%s.viv"
        "\000%sIPspchN%s.viv\000IPspch.bnk",
    '\000',
    "\000%sCop%d.pat\000NCCop%d.pat",
    '\000',
    "\000B\000IPspch\000IPspchN",
    "Split Screed Using custom color carindex: %d\012",
    "Using custom color carindex: %d\012",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Helicop banter speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Dispatch location speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Helicop location speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Cop%d location speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Dispatch banter speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Helicop banter speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) Cop%d banter speech bank did not get loaded!",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "\134nfs4\134game\134airadio.c",
    "AMF=%d %s(%d) IPspch speech bank for Car%d did not get loaded!",
    80.4654,
    62.5842,
    53.6436,
    44.703,
    3.5999999046325684,
    {2.236989974975586, 1.2208039240202304e+22},
    3.5999999046325684,
    {2.236989974975586, 32836.3203125, 50856264.0, 7.011424892218509e-39, 32.08236312866211, 222265786368.0, 7.834715765978625e-39, 32.08430099487305, 12845138.0, 7.741445340193165e-39, 6.520416916811414e-39, 6.336747325793896e-39, 6.336745924495432e-39, 6.336745924495432e-39, 6.428584223250352e-39, 6.336745924495432e-39, 6.336745924495432e-39},
    0.30000001192092896,
    0.013333333656191826,
    -5.0,
    1.1175750494003296,
    0.4470300078392029,
    0.30000001192092896,
    0.05000000074505806,
    1.1175750494003296,
    2.235150098800659,
    0.5,
    0.4470300078392029,
    0.4470300078392029,
    2.235150098800659,
    -0.25,
    0.4,
    {5.0},
    0.21666666666666667,
    {0.8999999761581421},
    0.5793742757821553,
    -0.5,
    3.0,
    10.0,
    13.4109,
    15.646050453186035,
    11.175749778747559,
    0.5,
    0.5,
    "MBT",
    20.0,
    23.0,
    2.0,
    -2.0,
    {2.0},
    0.16666666666666666,
    -0.5,
    -0.1,
    -1.3,
    {5.0},
    0.21666666666666667,
    0.9,
    2.0,
    0.21666666666666667,
    0.9,
    0.5,
    -19.0,
    0.9,
    6.0,
    {-35.0},
    0.125,
    -0.5,
    3.0,
    -5.0,
    0.3333333333333333,
    0.5,
    0.4000000059604645,
    0.6,
    10.0,
    3.0,
    '\000',
    '\000',
    "Invalid speed file in track\012",
    "spdRA.bin",
    "spdFA.bin",
    0.16666666666666666,
    0.5,
    4.0,
    "%s %s",
    0.5,
    -0.5,
    {0.25},
    0.5,
    {6.0},
    0.16666666666666666,
    2.5,
    0.5,
    0.9,
    {0.6, 2.797599554727468e-85, 9.262197224429498e-77, 5.9962057182976e-310},
    {1.52587890625e-05},
    0.7692307692307693,
    65536.0,
    1.52587890625e-05,
    '\000',
    "%sgame%d.asf",
    "%sgame%d.asf\000%smenu1.asf\000%smenu2.asf\000%smenu3.asf\000%smenu4.asf"
        "\000%sshow.asf\000%sgarage1.asf\000%scredits.asf\000%sshow.asf\000%scred"
        "its.asf\000%sgarage1.asf\000%smenu%d.asf\000%sgame%d.asf\000%sgame%d.asf",
    ".bnk",
    "\000status cdaudio ready",
    "true\000status cdaudio number of tracks\000set cdaudio time format tmsf"
        "\000play cdaudio from %d\000play cdaudio from %d\000play cdaudio from %d"
        " to %d\000play cdaudio from %d\000play cdaudio from %d\000play cdaudio f"
        "rom %d to %d\000status cdaudio current track\000stop cdaudio\000status c"
        "daudio ready",
    "true\000status cdaudio mode\000stopped\000\000\000\000\000\000\000status"
        " cdaudio number of tracks",
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    "\000set cdaudio door open\000set cdaudio door open",
    '\000',
    "\000set cdaudio door closed\000open cdaudio\000close cdaudio",
    1.52587890625e-05,
    32.0,
    65536.0,
    {65536.0},
    220.0,
    65536.0,
    65536.0,
    65536.0,
    65536.0,
    1.52587890625e-05,
    2.2369000911712646,
    {3.5999999046325684, 2.8735138159084008e+23, 8.822941023091423e+32, 1.0177850970195813e+31, 7.153807229571336e+22, 8.042965908147017e+20, 3.853851036586112e-41, 1.1257946306977346e+24, 9.314992813051253e-39, 7.153807229571336e+22, 8.042965908147017e+20, 3.853851036586112e-41, 1.7486449235327903e+25, 3.973670222522636e+28, 7.153807229571336e+22, 8.042965908147017e+20, 3.853851036586112e-41, 7.378002024900894e+28, 1.050418233402508e-38, 1.8304482783413104e+25, 4.597921288583887e+24, 1.524224534813035e+28, 1.8493710766243716e+31, 32860.40625, 2.7375758376013346e+20, 8215.107421875, 4.397634994688049e+21, 1.1133538701564452e-16, 2.7205004156887863e+23, 4.5435037922374765e+30, 1.3072706052218777e+31, 1.74085417175756e+25, 1.410930661194243e-08, 7.524958764191259e+28, 4.3054699542138187e+21, 4.724647329585304e-39, 1.7261177596699762e+25, 7.144455165311489e+31, 1.1137597842266373e-16, 1.109349040726148e+27, 2.963483874076961e+29, 7.524958764191259e+28, 4.3054699542138187e+21, 6.010344275797181e-39, 2.826924077763253e+23, 6.71200906008588e+22, 1.1125420420160612e-16, 2.7205004156887863e+23, 4.5435037922374765e+30, 1.307272660395771e+31, 1.74085417175756e+25, 3878.336669921875, 7.524958764191259e+28, 4.3054699542138187e+21, 6.194015268113163e-39, 2.826924077763253e+23, 6.71200906008588e+22, 1.1126098046518415e-16, 1.849124939327498e+31, 1.1124401333645947e-16, 1.109349040726148e+27, 2.963483874076961e+29, 243.14453125, 7.314024348264273e+28, 1.0253049076425214e-08, 1.3072767707435577e+31, 1.0261185120571912e+27, 6.016795395247243e-10, 1.1136177738590742e-16, 3079723024384.0, 1.97268626520047e-16, 9.201553498468766e-39, 2.4319305248719673e+29, 4.416577697670723e+21, 1.3147958496833036e+22, 248980.0, 7.314032848523942e+28, 1.0253049076425214e-08, 1.8360676177547641e+25, 1.0138296298497549e-38, 7.039229842626088e+28, 4.4355367262020457e+21, 9.196968449893496e-39},
    0.1,
    0.2,
    0.3,
    0.4,
    0.5,
    0.6,
    0.7,
    0.8,
    {0.9, 1.4217446547143592e+137, 1.7665423443351653e+137, 1.418114873250325e+137, 1.4170459147558288e+195, 1.7871486587025847e+161, 4.878874432501144e+199, 1.635911405361436e-306, 1.6359114058167617e-306, 1.6359114058167617e-306, 1.818436995689855e-306, 2.1817512085782555e+243, 7.406322631647193e+221, 2.530874990745509e+161, 6.078921821452305e+247, 1.47286e-319},
    0.1,
    0.2,
    0.3,
    0.4,
    0.5,
    0.7,
    0.8,
    0.9,
    5.0,
    0.5,
    "eng\000ger\000frn\000spn\000itl\000eng\000eng\000\134nfs4\134game\134aud"
        "ioeng.c\000\134nfs4\134game\134audioeng.c\000\134nfs4\134game\134audioen"
        "g.c\000AMF=%d %s(%d) \000.viv\000\000\134nfs4\134game\134audioeng.c\000"
        "\134nfs4\134game\134audioeng.c\000\134nfs4\134game\134audioeng.c\000AMF="
        "%d %s(%d) \000%sengine\000careng.ltb\000\000\134nfs4\134game\134audioeng"
        ".c\000\134nfs4\134game\134audioeng.c\000\134nfs4\134game\134audioeng.c"
        "\000AMF=%d %s(%d) \000engine.ltb\000\134nfs4\134game\134audioeng.c\000"
        "\134nfs4\134game\134audioeng.c\000\134nfs4\134game\134audioeng.c\000AMF="
        "%d %s(%d) \000careng.ctb\000\000\134nfs4\134game\134audioeng.c\000\134nf"
        "s4\134game\134audioeng.c\000\134nfs4\134game\134audioeng.c\000AMF=%d %s("
        "%d) \000engine.ctb\000\134nfs4\134game\134audioeng.c\000\134nfs4\134game"
        "\134audioeng.c\000\134nfs4\134game\134audioeng.c\000AMF=%d %s(%d) \000%s"
        "flare.art\000%sflare.fce",
    {0.20000000298023224},
    2.0,
    4.0,
    -1.0,
    0.02,
    10.0,
    0.015625,
    0.5,
    {0.9800000190734863},
    0.02,
    {0.20000000298023224},
    -2.0,
    100.0,
    0.0833333358168602,
    65536.0,
    60.0,
    0.8,
    5.0,
    0.1,
    0.05,
    0.05,
    0.02,
    0.800000011920929,
    "open",
    '\000',
    '\000',
    '\000',
    '\000',
    ".frd",
    {0},
    0.5,
    "n%s",
    0.5,
    65536.0,
    "Render_GetTm() raM out of raN\012",
    0.25,
    20.0,
    {0.0009765625},
    0.25,
    20.0,
    0.00390625,
    0.75,
    810000.0,
    65536.0,
    1.52587890625e-05,
    1.52587890625e-05,
    1.52587890625e-05,
    "%s%s\134Tr%s\000%s%s\134%s",
    '\000',
    "<nonmirrored>",
    "<mirrored>",
    "<nonmirrored>",
    "WIND",
    "WIN2",
    0.3,
    0.8,
    "0.qfs",
    {1.52587890625e-05, 64.0, 1.5},
    "heights.sim",
    "\134nfs4\134game\134bworldSm.c",
    "\134nfs4\134game\134bworldSm.c",
    "\134nfs4\134game\134bworldSm.c",
    "AMF=%d %s(%d) ",
    '\000',
    "\134nfs4\134game\134bworldSm.c",
    "\134nfs4\134game\134bworldSm.c",
    "\134nfs4\134game\134bworldSm.c",
    "AMF=%d %s(%d) \000\000\000\000\000\077\000\000\000\000\000\000\000\000"
        "\000\340o@\000\000\2007",
    3.0,
    20.0,
    {2.0},
    4.0,
    3.0,
    0.5,
    5.0,
    4.0,
    -1.5,
    {0.5},
    1.5,
    0.99,
    -0.5,
    -12.566360473632812,
    0.5,
    ".cam",
    0.2702702581882477,
    3.0,
    -3.0,
    0.1666666716337204,
    0.03125,
    -0.25,
    {-0.03125},
    0.85,
    -1.0,
    0.5,
    9.0,
    0.5,
    0.00048828125,
    6.2831854820251465,
    5.0,
    2.0,
    8.0,
    0.5,
    0.05000000074505806,
    6.2831854820251465,
    -0.0010000000474974513,
    0.0010000000474974513,
    9.999999747378752e-05,
    6.2831854820251465,
    0.0078125,
    -0.25,
    6.2831854820251465,
    3.0,
    1.52587890625e-05,
    0.5,
    "%f %f",
    0.5,
    0.3333333432674408,
    -5.0,
    -8.0,
    0.25,
    3.5,
    {5.0},
    -0.05,
    0.05000000074505806,
    -0.05000000074505806,
    {0.5, 1.9101740425530206e-16, 2.569259057193943e+17, 1.3295532449422713e+22, 2.6684809436151467e+20, 2.0985278927732736e+17, 1.0253035753748918e-08, 6.015794529190543e-10, 5.5266846570427e+31, 2.368201819979103e+21, 6.015771214507026e-10, 3.594330560993156e-41},
    {0.03125, 3783489486848.0, 1.4456333248784182e+34},
    0.03125,
    "CAR_SELECT_OBJ3DP1\000CAR_COLOR_SELECT_P1\000CAR_SELECT_OBJ3DP2\000CAR_C"
        "OLOR_SELECT_P2\000playerCarTitle\000CAR_COLOR_CHANGE_BUTTON\000CAR_DOWNL"
        "OAD\000hidethis\000CAR_SELECT_OBJ3DP1\000CE_EDITP1\000CAR_COLOR_SELECT_P"
        "1\000CAR_COLOR_CHANGE_BUTTON\000CONVERTIBLE_OPT\000CONVERTIBLE_OPT_LIST"
        "\000CONVERTIBLE_OPT\000CONVERTIBLE_OPT_LIST\000carcompare\000showcase"
        "\000CE_EDITP2\000CAR_COLOR_CHANGE_BUTTON\000showcase\000CAR_SELECT_OBJ3D"
        "P2\000CAR_DOWNLOAD\000showcase\000CAR_COLOR_SELECT_P2\000CAR_COLOR_CHANG"
        "E_BUTTON\000CONVERTIBLE_OPT\000CONVERTIBLE_OPT_LIST\000CONVERTIBLE_OPT"
        "\000CONVERTIBLE_OPT_LIST\000carcompare\000showcase\000compare\000CAR%d"
        "\000CAR%d\000CAR%d\000TRAFFIC_BUTTON\000TRAFFIC_CASCADE\000OPPNUM\000OPP"
        "NUM_CASCADE\000OPPONENT_3DOBJ\000TRAFFIC_BUTTON\000TRAFFIC_CASCADE\000OP"
        "PONENT_3DOBJ\000OPPONENT_OPPCARS\000OPPNUM\000OPPNUM_CASCADE\000CE_ENGIN"
        "ETUNE\000CE_BRAKEBAL\000CE_STEERINGSPD\000CE_BGRRATS\000CE_SUSPENSION"
        "\000CE_AERODYN\000CE_TIRES\000CE_ENGINETUNE\000CE_BRAKEBAL\000CE_STEERIN"
        "GSPD\000CE_BGRRATS\000CE_SUSPENSION\000CE_AERODYN\000CE_TIRES\000CE_ENGI"
        "NETUNE\000CE_BRAKEBAL\000CE_STEERINGSPD\000CE_BGRRATS\000CE_SUSPENSION"
        "\000CE_AERODYN\000CE_TIRES\000CE_ENGINETUNE\000CE_BRAKEBAL\000CE_STEERIN"
        "GSPD\000CE_BGRRATS\000CE_SUSPENSION\000CE_AERODYN\000CE_TIRES\000CEB_DON"
        "E\000CEB_CANCEL\000racenow\000exitprogram\000optionsnow\000CE_SLCT_CAR"
        "\000CEB_DEFAULT\000\000\000\000\000\000\000\340\077\000\000\000\000\000"
        "\000\340\277",
    '\000',
    "%sp%d",
    "%sp",
    "%s.txt",
    "%straffic\134%s\134%s.viv",
    "%straffic\134pursuit\134%s\134%s.viv",
    "%sknoc\134car.viv",
    "\134%s.viv",
    "%straffic\134pursuit\134%s\134%s.viv",
    "%straffic\134%s\134%s.viv",
    0.015625,
    0.03125,
    0.25,
    -2.0,
    {0.1111111119389534},
    0.005,
    -0.1111111119389534,
    0.05000000074505806,
    -0.05000000074505806,
    ":OD",
    ":OH",
    ":OC",
    ":ODL",
    ":OLM",
    ":ORM",
    ":OS",
    ":OL",
    ":ORB",
    ":OLB",
    ":HLFW",
    ":HRFW",
    ":HLRW",
    ":HRRW",
    ":HB",
    ":OT",
    ":OH",
    0.5,
    2.0,
    811691120,
    {0},
    828468336,
    {0},
    845245552,
    {0},
    862022768,
    {0},
    1734438000,
    {0},
    1936944240,
    {0},
    1935764592,
    {0},
    0.0052083334885537624,
    3.5,
    3.0,
    0.125,
    10.0,
    65536.0,
    0.8,
    0.5,
    0.5,
    0.5,
    0.015625,
    0.015625,
    0.5,
    0.75,
    0.02222222276031971,
    {1.5},
    -0.9,
    0.9,
    {0.800000011920929},
    0.08,
    0.4,
    0.20000000298023224,
    0.015625,
    0.75,
    0.45,
    0.5,
    {0.02083333395421505},
    0.5,
    0.2,
    0.1,
    0.023809523809523808,
    0.00625,
    0.02857142857142857,
    -0.5,
    {0.0071428571428571435, 2.036127959803312e-307, 3.1495340585332968e-307, 2.3291688173441597e+64, 1.6321205105047624e+59, 3.76597080905205e-310},
    0.75,
    0.25,
    2.25,
    0.5,
    {10.0},
    0.9,
    5.0,
    20.0,
    10.0,
    0.5,
    0.5,
    {0.5},
    0.5,
    7.5,
    -0.15000000596046448,
    6.0,
    0.10000000149011612,
    0.022369863465428352,
    {2.5},
    0.9,
    {-9.8100004196167},
    0.75,
    -1.5,
    {0.010416666977107525},
    4.5,
    0.0833333358168602,
    0.5,
    0.125,
    0.025,
    0.5,
    0.07,
    0.05,
    ":SMOKE\000:SNOW\000:WATER",
    0.06666667014360428,
    0.05000000074505806,
    0.000699058233294636,
    0.0055555556900799274,
    -0.0055555556900799274,
    {0.25},
    0.15,
    {2.0},
    2.0,
    {0.022369863465428352},
    0.5,
    {1.5},
    0.9,
    0.800000011920929,
    0.5,
    15.0,
    0.2,
    -0.9,
    {4.0},
    3.0,
    1.52587890625e-05,
    0.009999999776482582,
    -0.009999999776482582,
    0.20000000298023224,
    {-0.20000000298023224},
    0.5,
    0.2,
    1024.0,
    0.03125,
    0.25,
    {0.5, 5.304989477e-315, 2.0},
    "System",
    "\134nfs4\134frontend\134chat.c",
    "\134nfs4\134frontend\134chat.c",
    "\134nfs4\134frontend\134chat.c",
    "AMF=%d %s(%d) ",
    "\134nfs4\134frontend\134chat.c",
    "\134nfs4\134frontend\134chat.c",
    "\134nfs4\134frontend\134chat.c",
    "AMF=%d %s(%d) ",
    "----------",
    "_\0004.1.0.0\000%s%s.%s\000%sDB\134%s.%s\000%04d.%s\000rb\000r+b\000w+b"
        "\000rb\000rb\000rb\000\000wb",
    "Huh\077!",
    0.01,
    0.01,
    0.01,
    0.01,
    0.01,
    0.01,
    0.01,
    0.01,
    {0.01, 1.4186591127900756e+161, 1.6895137516771865e+219, 1.371494801595217e+241, 3.6582086738814632e+233, 3.2404729637570124e-85, 5.3478541564208e-310},
    0.33,
    0.67,
    "%sDB\134*.DAM\000%sDB\134%s",
    "wt",
    "except.txt",
    "Exception caught!\012%s",
    "EXCEPTION_ARRAY_BOUNDS_EXCEEDED",
    "EXCEPTION_BREAKPOINT",
    "EXCEPTION_DATATYPE_MISALIGNMENT",
    "EXCEPTION_FLT_DENORMAL_OPERAND",
    "EXCEPTION_FLT_DIVIDE_BY_ZERO",
    "EXCEPTION_FLT_INEXACT_RESULT",
    "EXCEPTION_FLT_INVALID_OPERATION",
    "EXCEPTION_FLT_OVERFLOW",
    "EXCEPTION_FLT_STACK_CHECK",
    "EXCEPTION_FLT_UNDERFLOW",
    "EXCEPTION_ILLEGAL_INSTRUCTION",
    "EXCEPTION_IN_PAGE_ERROR",
    "EXCEPTION_INT_DIVIDE_BY_ZERO",
    "EXCEPTION_INT_OVERFLOW",
    "EXCEPTION_INVALID_DISPOSITION",
    "EXCEPTION_NONCONTINUABLE_EXCEPTION",
    "EXCEPTION_PRIV_INSTRUCTION",
    "EXCEPTION_SINGLE_STEP",
    "EXCEPTION_STACK_OVERFLOW\000\000\000\000Unknown exception code %08X\000C"
        "S=%08X  DS=%08X  ES=%08X  FS=%08X  GS=%08X\012\000\000\000\000EDI=%08X  "
        "ESI=%08X  EAX=%08X  EBX=%08X  ECX=%08X  EDX=%08X\012\000Eip=%08X  Ebp=%0"
        "8X  Esp=%08X  SS=%08X\012\000\000write\000\000\000read\000\000\000\000EX"
        "CEPTION_ACCESS_VIOLATION: %s attempted @0x%08X\012\000\000\000%s \012",
    1.5258779967552982e-05,
    -1.0,
    0.0020040080416947603,
    0.5,
    0.017453279346227646,
    {0.15915493667125702},
    0.9,
    0.975,
    0.5,
    6.2831854820251465,
    -0.30656251311302185,
    6.2831854820251465,
    0.5,
    15.0,
    0.25,
    -2.0,
    -0.6,
    0.03125,
    0.5,
    1.52587890625e-05,
    2.0,
    {65536.0},
    2.0,
    0.14913241565227509,
    5.0,
    0.75,
    0.5,
    0.8,
    0.25,
    "COLL",
    "PanT",
    "PanB",
    "PanS",
    "PanL",
    "Hori",
    "Vert",
    "spin",
    "s_hi",
    "Spar",
    "B_pu",
    "L_of",
    "L_gl",
    "badg",
    "uda3",
    "uda4",
    "uda5",
    "dda1",
    "dda2",
    "dda5",
    "s_gl\000Version: %s\000pause\000bChat\000bWhisper\000bBoot\000bAddRemove"
        "Buddy",
    0.0078125,
    -0.15000000596046448,
    500.0,
    0.0078125,
    -0.10000000149011612,
    0.5,
    14.5,
    213.0,
    421.0,
    255.0,
    -2.0,
    1.4235321283340454,
    32.0,
    -2.7024779319763184,
    0.7706998586654663,
    194.9053497314453,
    45.553001403808594,
    406.0,
    0.3977448046207428,
    -4.0,
    0.03500000014901161,
    18.823530197143555,
    0.3400000035762787,
    102.0,
    330.0,
    150.0,
    -4.053124904632568,
    3.3333332538604736,
    96.0,
    262.0,
    -4.353125095367432,
    6.358175754547119,
    46.0,
    358.0,
    -17.0,
    80.0,
    -4.510402679443359,
    1.4159291982650757,
    235.0,
    404.0,
    "pause\000pause\000bChat\000bWhisper\000bAddRemoveBuddy\0004.1.0.0",
    "car",
    "0000\000%straffic\134choppers\134%s\134%s.viv",
    "car.fce",
    '\000',
    "hel.fce",
    '\000',
    "hel00.tga",
    "\134nfs4\134game\134copter.c",
    "\134nfs4\134game\134copter.c",
    "\134nfs4\134game\134copter.c",
    "AMF=%d %s(%d) ",
    {0.20000000298023224},
    -0.3,
    0.05,
    25.0,
    "tail",
    "main",
    "body",
    ":Ltail",
    ":Lmain",
    ":LB",
    11.0,
    6.0,
    3.0,
    -5.0,
    {-0.30656251311302185},
    0.5,
    -1.0,
    1024.0,
    8.0,
    3.0,
    -2.0,
    -7.0,
    {9.8100004196167},
    0.6,
    0.03125,
    "A%02d\000A%02d\000%s:\000%s: %s\000%s: %d\000%s: %d",
    "\000%d.\000%s\000%s: %s\000O00\000MMB00\000MMT00\000T08\000C00\000B00"
        "\000T00\000B03\000C01\000G00\000G01\000T07\000G02\000T27\000T26\000I00"
        "\000I01\000I02\000T05\000T20\000T21\000T22\000T28\000T29\000CA\000B10"
        "\000B11",
    "\134nfs4\134frontend\134Cr_Garag.c",
    "\134nfs4\134frontend\134Cr_Garag.c",
    "\134nfs4\134frontend\134Cr_Garag.c",
    "AMF=%d %s(%d) \000%s: %d\000CONVERTIBLE_OPT\000CONVERTIBLE_OPT_LIST\000C"
        "ONVERTIBLE_OPT\000CONVERTIBLE_OPT_LIST\000%s: %s\000CAR_SELECT_OBJ3DP1"
        "\000MMT00\000MMB00\000I00\000I01\000B00\000B01\000B02\000T11\000T12\000C"
        "AR_SELECT_OBJ3DP1\000CAR_COLOR_SELECT_P1\000%s: %s\000CAR_BUY_BUTTON\000"
        "CAR_SELECT_OBJ3DP1\000CAR_COLOR_CHANGE_BUTTON\000CAR_COLOR_CHANGE_BUTTON"
        "\000CAR_COLOR_SELECT_P1\000CAR_BUY_BUTTON\000MMT00\000MMB00\000I00\000I0"
        "1\000T00\000B03\000B01\000B04\000escape\000PlayPan\000%d\000%d\000%d\000"
        "%d\000%d\000%d\000%d\000MMB00\000MMT00\000G00\000G01\000D00\000mainCr"
        "\000BT%d",
    "\077\077\077\077\000maineffects\000tbg2\000back\00011%s.qfs\000%s\000%d%"
        "s.qfs\000%d%c\000tier%d\000BT%02d\000st%02d\000%02d%s\000%s%s\000SGGE"
        "\000%s%s.txt\000maineffects\00001si\000SGGE\000CA\000AL00\000BT00\000BT0"
        "1\000BT02\000BT03\000BT04\000BT05\000BT06\000BT07\000BT08\000BT09\000BT1"
        "0\000go\000si\000br\000%s %d (%s)\000%s: %s\000ferrari\000%s\000%s\000"
        "\000\000\000\077\000\000\200>CAR_SELECT_OBJ3DP1\000MMT00\000MMB00\000I00"
        "\000I01\000B01\000C00\000B02\000T02\000T00\000PB00\000PB01\000PB02\000PB"
        "03\000PB04\000exitprogram\000B09\000escape\000 -PID=%u -PKG=\042%s\042 -"
        "ONEXIT=\042%snfshs.exe /PatchRestart\042\000xs%02d\000xsbk\000bk02\000bk"
        "01\000bk03\000...\000games/EAS/NFSHS/NFS4\000Initializing...\000Verifyin"
        "g File Integrity...\000Checking for updates...\000Downloading Updates %d"
        "/%d...\000Installing Updates...\000Transmission Error, Please retry\000D"
        "isk Full: Please make room and try again\000Unknown Error",
    {0.0078125, 8.724494047975561e-39, 140739501621248.0, 3.407957865237955e-41},
    5.0,
    " Save Password\0004.1.0.0",
    9.0,
    6.0,
    0.5,
    32.0,
    "%s%0*d",
    "%s%s",
    "FUNTXT_1",
    "FUNTXT_2",
    "FUNTXT_3",
    "FUNTXT_4",
    "FUNTXT_56",
    "FUNTXT_7",
    "FUNTXT_8",
    "FUNTXT_9",
    "FUNTXT_10",
    "FUNTXT_1",
    "FUNTXT_2",
    "FUNTXT_3",
    "FUNTXT_4",
    "FUNTXT_56",
    "FUNTXT_7",
    "FUNTXT_8",
    "FUNTXT_9",
    "FUNTXT_10\000AF_BFEEDTIME\000AF_CFEEDTIME\000AF_BPOSITION\000AF_CPOSITIO"
        "N\000AF_BSPEED\000AF_CSPEED\000CANCEL_AUDFEED_OPTIONS",
    0.007874015748031496,
    0.007874015748031496,
    0.007874015748031496,
    0.007874015748031496,
    0.007874015748031496,
    127.0,
    127.0,
    127.0,
    127.0,
    127.0,
    "audiotestText\000audiotestText\000racetune1",
    "tunenamesCD\000racetune2",
    "tunenamesCD\000menutune1",
    "menutunesCD\000menutune2",
    "menutunesCD\000racetune1",
    "tunenames\000racetune2",
    "tunenames\000menutune1",
    "menutunes\000menutune2",
    "menutunes\000audiotestText\000ASLD_MENUMUSIC\000ASLD_RACEMUSIC\000ASLD_S"
        "OUNDFX\000ASLD_ENGINEVOLUME\000ASLD_SPEECHVOLUME\000CANCEL_AUDIO_OPTIONS"
        "\000escape\000assists\000cam1\000cam2\000cam3\000cam4\000cam1c\000cam2c"
        "\000cam3c\000cam4c\000CANCEL_CAMERA_OPTIONS\000exist.nam\000wb\000P%03d"
        "\000Cars\000*.*\000.\000..\000.\000..\000*.*\000\000\000\000\000\000\000"
        "\232\231\231\231\231\231\251\077%sArt\000%sCars\134%s",
    "%s%s",
    "car",
    "car",
    "car",
    "\000.VIV",
    '\000',
    "\000%sCars",
    "%s\000traffic\000traffic\000qfs\000fedata.%s\000rb\000car.VIV",
    '\000',
    '\000',
    "car\000wb\000%sCars\134%s\134car.FEC\000rb\000data\134plac.viv\000carp.t"
        "xt\000r+b\000rb\000%sCars\000P911\000%sCars\000Car.viv\000rb\000%sCars"
        "\000minivan\000pickup\000sedan2\000wagon\000sedan4\000hatchbk\000bus\000"
        "truck50s\000suv\000esedan\000ebus\000esemi\000semi\000snowplow\000watert"
        "rk\000sedan\000suv\000hatchbk\000Caprice\000Police Sedan\000Police Utili"
        "ty Vehicle\000Police Hatchback\000Police Caprice\000.ENG\000.GER\000.FRE"
        "\000.SPA\000.ITA\000.SWE\000.BRI\000CIRCUIT%d\000  \000  \000  \000%s: %"
        "s",
    9.999999944957273e+32,
    {9.999999944957273e+32, 1.0880119854411647e-19, 1.3082604736829781e+31, 1.4664257899340075e-19, 1.0880119854411647e-19, 1.3082604736829781e+31, 1.4664257899340075e-19, 4.1306074832902633e-41},
    {20.0},
    0.5,
    "\000PlayPan\000MMT00\000MMB00\000D00\000CIRCUIT0\000CIRCUIT1\000CIRCUIT2"
        "\000CIRCUIT3\000CIRCUIT4\000A00\000A00\000A00\000A00",
    "*",
    "*",
    "*",
    "*",
    "%s %d",
    "%s %s",
    "%s %d",
    "%s %c",
    "%s %d",
    "deg",
    "%s %c  %d %s",
    "%s %c",
    "%s 1",
    "%s 2",
    "control.qfs",
    "%s%s",
    "Butt",
    "B_hi",
    "T_hi",
    "T_gl",
    "T_g1",
    "Icon",
    "I_hi",
    "Mid ",
    "jy%2d",
    "done",
    "cancel",
    "CTRL1_FORCEFEED",
    "CTRL1_DEADZONE",
    "CTRL1_AUDIOFEED",
    "reset",
    "%c\000X\000Y\000Z\000x\000y\000z\000S\000T",
    "\000Cr_show\000Cr_show",
    "player changing cars, color index reset\012\000Cr_show\000CAR_SELECT_OBJ"
        "3DP1\000CAR_SELECT_OBJ3DP2",
    "but5",
    "32bi",
    "dda3",
    "pbtd",
    "pbtl",
    "pbtn",
    '\000',
    "\000Game Versions Differ:\000Local = %s\000Host  = %s",
    ": \000%s: %d\000gamename\000MAIN_LOCATION_BUTTON\000MAIN_LOCATION_CASCAD"
        "E\000MAIN_OPPONENT_BUTTON\000MAIN_OPPONENT_CASCADE\000ASSISTS_BUTTON\000"
        "ASSISTS\000MAIN_OPPONENT_BUTTON",
    "opcars\000MAIN_OPPONENT_BUTTON\000ASSISTS_BUTTON\000ASSISTS\000SET_PLAYE"
        "RNAME1\000SHOW_PLAYERNAME1\000escape\000escape\000racenet\000ipx\000tcp"
        "\000modem\000racenet\000modem\000serial\000tcp\000modem\000serial\000mod"
        "em\000serial\000ipx\000tcp\000racenet\000joingame\000creategame\000joing"
        "ame\000refreshlist\000creategame\0004.1.0.0",
    "%d",
    "photos.qfs",
    "%s%s",
    "Lind",
    "GAME OVER.",
    "CLICK MOUSE TO PLAY AGAIN.",
    "GO!",
    "GET READY!",
    "Missed!",
    "LEVEL COMPLETE!",
    "Points:",
    "Level:",
    "Misses Left:",
    "High Score:",
    "PAUSE",
    "CREDITMODE",
    "PAUSE",
    "CREDITMODE",
    "photos.qfs",
    "%s%s",
    "photos.qfs",
    "%s%s",
    "PAUSE",
    "CREDITMODE\000Deas\000Lead Programmer\000McCo\000Lead Graphical Interfac"
        "e Artist\000Tibb\000Lead Track Artist\000Blin\000Lead Car and Cockpit Ar"
        "tist\000Ridi\000Lead Audio\000Berk\000Programmer\000Dear\000Programmer"
        "\000Desp\000Programmer\000Fawc\000Programmer\000Hall\000Programmer\000La"
        "nk\000Programmer\000Ludl\000Programmer\000Pott\000Programmer\000Sull\000"
        "Programmer\000Walt\000Programmer\000Zuvi\000Programmer\000Bake\000Artist"
        "\000Beck\000Artist\000DuLo\000Artist\000Geee\000Artist\000Giff\000Artist"
        "\000Howe\000Artist\000How2\000Artist\000Hydo\000Artist\000RJoh\000Artist"
        "\000Rapp\000Artist\000Ring\000Artist\000Robe\000Artist\000Rose\000Artist"
        "\000Schw\000Artist\000Thur\000Artist\000Wong\000Artist\000Agos\000Artist"
        "\000Crag\000Artist\000Scul\000Artist\000Wein\000Sound Design\000Raga\000"
        "Sound Design\000Hirs\000Sound Design\000Hand\000Sound Design/Music Compo"
        "sition\000Kask\000Sound Design/Music Composition\000Mars\000Mix Engineer"
        "\000Lued\000Development Director\000Boll\000Senior Art Advisor\000Madl"
        "\000Producer\000Coat\000Associate Producer\000Edmu\000Online Producer"
        "\000Lind\000Assistant Producer\000Tane\000Assistant Producer\000Pant\000"
        "Assistant Producer\000Petr\000Production Assistant\000Stri\000Licensing "
        "Coordinator\000Nels\000Executive Producer\000Lemk\000Senior Producer\000"
        "Walk\000Localization Producer\000Filo\000QA Coordinator\000Cody\000QA Le"
        "ad\000Larg\000QA Assistant Lead\000Reyn\000QA Assistant Lead\000Phip\000"
        "QA Technician\000John\000QA Mastering\000VanS\000Technical Services\000V"
        "ogt\000Technical Services\000Deas\000Berk\000Dear\000Desp\000Fawc\000Hal"
        "l\000Lank\000Ludl\000Pott\000Sull\000Walt\000Zuvi\000McCo\000Tibb\000Bli"
        "n\000Boll\000Bake\000Beck\000DuLo\000Geee\000Giff\000Howe\000How2\000Hyd"
        "o\000RJoh\000Rapp\000Ring\000Robe\000Rose\000Schw\000Thur\000Wong\000Ago"
        "s\000Crag\000Scul\000Ridi\000Wein\000Raga\000Hirs\000Hand\000Kask\000Mar"
        "s\000Madl\000Coat\000Edmu\000Lind\000Tane\000Pant\000Petr\000Stri\000Nel"
        "s\000Lemk\000Walk\000Filo\000Cody\000Larg\000Reyn\000John\000Click the p"
        "hotos to score points!\000Level 2: Programmers.\000Level 3: Artists.\000"
        "Level 4: Production.\000Level 5: Audio staff.\000Level 6: Quality Assura"
        "nce.\000Level 7: Officer Gaar.\000 \000 ",
    "AudioB",
    "LOAD\0004.1.0.0\000gridtest\000mainCR\000Cr_Troph\000Cr_Upgrd\000Cr_Stan"
        "d\000Cr_Circ\000Cr_garag\000Cr_show\000options\000main\000cedbasic\000ca"
        "r1\000car2\000present\000repair1\000repair2\000opponent\000location\000p"
        "ause\000aituner\000pshud1p\000pshud2p\000psaudio\000psoption\000pscamera"
        "\000psoptn2\000pscntl1\000psgraph\000hud\000level\000mainmult\000mainspl"
        "t\000connect\000rnetlog\000rnetname\000rnetmain\000rnetloby\000rnetpit"
        "\000ipx\000loadsave\000setup\000showcase\000slides\000interior\000compar"
        "e\000compare2\000camera\000credits\000postgame\000control1\000graphics"
        "\000advgrph\000records\000deadzone\000psdeadz\000audfeed\000funkeys\000h"
        "ardkeys\000audio\000force\000psforce\000trkinfo\000credits1\000PlayPan"
        "\000CommPan\000multUserGrid\000multracetype\000tiers\000circuits\000crst"
        "and\000crupgrd\000tracks\000trackloc\000weather\000laps\000direction\000"
        "mirrored\000night\000owned\000abs\000trans\000trans2\000cars\000car2\000"
        "circShowRoom\000carShowcase\000carCompare1\000carCompare2\000opcars\000c"
        "onvertible\000convertible2\000racetype\000gamelevel\000HPmode\000level"
        "\000DownloadWebSite\000statsmode\000downforce\000sensitivity\000brakebia"
        "s\000bgearratios\000ai\000braking\000collision\000traction\000damageassi"
        "st\000copassist\000traffic\000oppnumber\000classLimiter\000winsize\000tr"
        "ipplebuffer\000carchrome\000carlight\000cardetail\000sfxlevel\000hrzleve"
        "l\000viewlevel\000zbuffer\000viewangle\000projtex\000tbuffer\000perspect"
        "\000widescreen\000foglist\000lensflare\000hudPlayerList\000hudOnOffList"
        "\000presetList\000speedoList\000tachList\000mapList\000feMapList\000spli"
        "tTimeList\000hudDamageList\000opponentList\000copRadarList\000rearViewLi"
        "st\000enginesound\000tunenames\000tunenamesCD\000audiotest\000musictype"
        "\000menutunes\000menutunesCD\000audiomode\000loads\000camera1\000camera2"
        "\000camera3\000camera4\000rectrk\000reclap\000posttitle\000compare\000co"
        "mpcat\000audfeedtime\000audfeedpos\000audfeedspeed\000dzjoylist\000glamI"
        "nt\000PPPages\000creditmode\000collisions\000\000\000\000\000title\000te"
        "xt\000image\000button\000cascade\000droplist\000tablist\000selectlist"
        "\000checkbox\000obj3d\000obj3dsupport\000particles\000ListBox\000List"
        "\000ScrollBar\000edstring\000edint\000edchar\000edfloat\000edfixed\000bo"
        "xoverlay\000slider\000carclrselect\000colorwheel\000controls\000speech"
        "\000summary\000sheet\000compare\000TextBx\000Rect\000InteriorBx\000Compa"
        "ss\000vidwall\000menu\000grid\000perfBar\000anim\000calogic\000flags\000"
        "x\000y\000priority\000help\000codelink\000postonly\000mainonly\000Enable"
        "ForDemo\000EnableForE3Demo\000text\000ypos\000textID\000fps\000baseName"
        "\000numFrames\000filename\000text\000texttype\000listname\000color\000it"
        "alic\000scale\000ypos\000align\000image\000filename\000fadelevel\000bord"
        "erColor\000text\000maxvisitem\000listname\000ypos\000notitle\000maxvisit"
        "em\000listname\000maxvisitem\000listname\000totalwidth\000text\000nextme"
        "nu\000buttontype\000value\000listname\000listpos\000listoff\000listx\000"
        "listy\000ypos\000align\000text\000value\000boxPosition\000wpos_start_x"
        "\000wpos_start_y\000wpos_start_z\000wang_start_x\000wang_start_y\000wang"
        "_start_z\000wangvel_start_x\000wangvel_start_y\000wangvel_start_z\000obj"
        "ecttype\000scripted\000reflection\000usercontroled\000genericobject\000s"
        "zShareTexture\000subObject\000w\000nVisible\000title\000head0\000head1"
        "\000head2\000head3\000head4\000head5\000head6\000head7\000head8\000head9"
        "\000w\000h\000nVisible\000nCol\000C0w\000C1w\000C2w\000C3w\000C4w\000C5w"
        "\000C6w\000C7w\000C8w\000C9w\000nextmenu\000w\000h\000text\000text\000te"
        "xt\000text\000text\000status\000status\000status\000status\000status\000"
        "bminmax\000bminmax\000bminmax\000bminmax\000min\000min\000min\000min\000"
        "max\000max\000max\000max\000unittype\000unittype\000unittype\000unittype"
        "\000impstr\000impstr\000impstr\000impstr\000metstr\000metstr\000metstr"
        "\000metstr\000nfractdig\000nfractdig\000text\000percenttype\000slidertyp"
        "e\000ypos\000useypos\000usealpha\000alpha\000snap\000r0_step\000r0_val"
        "\000r1_step\000r1_val\000r2_step\000r2_val\000text\000minlabeltext\000ma"
        "xlabeltext\000Title\000XAxisLabel\000YAxisLabel\000Width\000Height\000XD"
        "ivisions\000YDivisions\000XAxisMin\000XAxisMas\000YAxisMin\000YAxisMax"
        "\000XAxisData\000YAxisData\000NumPoints\000text\000player\000ypos\000tit"
        "le\000oktxt\000prevtxt\000w\000h\000vsx\000vsy\000vsw\000vsh\000hx\000hy"
        "\000hw\000hh\000cx\000cy\000cw\000ch\000okx\000oky\000prevx\000prevy\000"
        "ypos\000w0\000w1\000w2\000w3\000h\000maxvis\000text\000emptytext\000maxv"
        "is\000text\000fAlloced\000nLines\000width\000height\000nLinesVisible\000"
        "nFirstVisible\000color0\000color1\000color2\000color3\000width\000height"
        "\000thickness\000align\000style\000vidtype\000vidMode\000player\000image"
        "1\000image2\000filename1\000filename2\000fSlidesOnAndOff\000width\000hei"
        "ght\000slideX\000slideY\000hsOnOffButtontop\000hsOnOffButtonleft\000hsOn"
        "OffButtonwidth\000hsOnOffButtonheight\000mnuName\000flags\000flags\000w"
        "\000h\000defFontSize\000defFontColor\000defBackColor\000defGridColor\000"
        "hiFontColor\000hiColor\000HeaderTID\000HeaderColWidths\000ColJusts",
    100.0,
    -0.10000000149011612,
    1.52587890625e-05,
    0.009999999776482582,
    "DEAD_CANCEL",
    "SLDER_XAXIS",
    "SLDER_YAXIS",
    "SLDER_ZAXIS",
    "SLDER_ROTXAXIS",
    "SLDER_ROTYAXIS",
    "SLDER_ROTZAXIS",
    "SLDER_SLIDEA",
    "SLDER_SLIDEB",
    "DZ_JOYSEL",
    105.0,
    35.0,
    -15.0,
    48.0,
    -30.0,
    8.0,
    0.5,
    15.0,
    16.0,
    -48.0,
    33.0,
    -30.0,
    -60.0,
    "_",
    -30.0,
    {-60.0},
    0.5,
    {-15.0},
    -30.0,
    0.5,
    "W",
    "_",
    0.5,
    -30.0,
    0.5,
    5.0,
    30.0,
    -1.0,
    0.5,
    {-15.0},
    -30.0,
    0.5,
    15.0,
    35.0,
    140.0,
    5.0,
    -5.0,
    -16.0,
    15.0,
    -15.0,
    -1.0,
    10.0,
    -6.0,
    "W",
    "_",
    {0.5, -30.0},
    90.0,
    0.5,
    5.0,
    30.0,
    -1.0,
    -30.0,
    -41.0,
    15.0,
    -17.0,
    -15.0,
    -140.0,
    -120.0,
    5.0,
    -5.0,
    -75.0,
    2.0,
    -2.0,
    75.0,
    "nfsk",
    "but1",
    "but6",
    "cgl2",
    "teal",
    "whit",
    "rdon",
    "rdof",
    "but4",
    "32bi",
    "but5",
    "uda1",
    "dda1",
    "dda3",
    "uda2",
    "dda2",
    "yel1\000%sreplay.rp4\000%s\000%d %s\000%s\000%s\000%s, %s\000%s\000%s"
        "\000%s, %s\000%s\000%s\000%s %d\000%s\000%d %s\000%s\000%sSaves\134%s.ko"
        "t\000%sSaves\134%s.kot",
    '\000',
    "gst\000%sSaves\134%s.%s\000%sghost.gst",
    "gst\000%sSaves\134%s.%s\000%sSaves\134%s.trn",
    '\000',
    "trn\000%sSaves\134%s.%s\000%sreplay.rp4",
    "rp4\000%sSaves\134%s.%s\000%sreplay.vcr",
    "vcr\000%sSaves\134%s.%s",
    "rp4\000%sSaves\134%s.%s",
    "trn",
    "kot",
    "rp4",
    "gst\000%sSaves\134%s.",
    "rp4",
    "trn",
    "kot",
    "gst\000%sSaves\134%s.\000%sSaves\134%s.",
    "rp4",
    "trn",
    "kot",
    "gst",
    "DESCRIPTION_BOX",
    "FILE_LIST",
    "DESCRIPTION_BOX",
    "DELETE_FILE",
    "loadnow",
    "rp4",
    "rp4\000%sreplay.%s",
    "rp4\000%sSaves\134*.%s\000rp4\000gst\000kot\000trn",
    "0x%X\000\134nfs4\134frontend\134FeFlag.c\000\134nfs4\134frontend\134FeFl"
        "ag.c\000\134nfs4\134frontend\134FeFlag.c\000AMF=%d %s(%d) ",
    100.0,
    128.0,
    127.0,
    100.0,
    100.0,
    100.0,
    100.0,
    100.0,
    0.009999999776482582,
    0.009999999776482582,
    0.009999999776482582,
    0.009999999776482582,
    0.009999999776482582,
    {0.009999999776482582, 210.30966186523438, 3631345827840.0, 55872461996032.0, 223659248.0, 3321906432.0, 1.4214295008864895e+19, 773.2393798828125, 3172.391845703125, 7.652573590287221e-39, 210.30966186523438, 3277800704.0, 864568475648.0, 7.191610855253715e-39, 210.30966186523438, 827838784.0, 3300.579833984375, 222558158848.0, 55.8176383972168, 233288482816.0, 7.006872073507917e-39, 210.30966186523438, 3529458944.0, 213960900608.0, 8212.0712890625, 3125.144287109375, 810604480.0, 7.004344131078275e-39},
    "gl14",
    "\134nfs4\134frontend\134FeFx.c",
    "\134nfs4\134frontend\134FeFx.c",
    "\134nfs4\134frontend\134FeFx.c",
    "AMF=%d %s(%d) \000glb%d\000rg%02d\000gl%02d\000%d x %d x %d\000 (z)",
    {0.75, 1.3680603961110045e+69, 5.635943836198912e-307},
    -0.75,
    "GRAPH_FOG\000GRAPH_FOG_CASCADE\000CARSHADE\000CARSHADE_TEXT\000CANCEL_GR"
        "APHICS_OPTIONS\000germanonly\000GRAPH_PERSP\000GRAPH_PERSP_CASCADE\000GR"
        "APH_LENSFLARE\000GRAPH_LENSFLARE_CASCADE\000TRIPPLEBUFFER\000TRIPPLEBUFF"
        "ER_CASCADE\000Z_BUFFER\000Z_BUFFER_TEXT\000GAMMA_INTENSITY\000CANCEL_ADV"
        "GRAPHICS_OPTIONS\000PROJ_TEXT_BUTTON\000PROJ_TEXT_CASCADE",
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    "-",
    "-",
    '\000',
    "\000%d\000%d\000%f\000%f",
    "Ag\000Head %d",
    "\000Cell(%d,%d)",
    "\000Cell(%d,%d)",
    "\000uda1\000dda1\000uda2\000dda2\000\000\000bup1\000bdn1\000uda1\000dda1"
        "\000uda2\000dda2\000\000\000bup1\000bdn1\000\000\000\000\000\000\000\000"
        "\000G00\000B00\000B01\000B02\000B03\000B04\000B05\000B06\000B07\000B08"
        "\000maineffects\000gnbg\000gbg2\000hudPlayerSelect\000hudPlayerList\000h"
        "udPlayerSelect\000presetButton\000presetCascade\000presetButton\000prese"
        "tCascade\000opponentListButton\000opponentListCascade\000copRadarListBut"
        "ton\000copRadarListCascade\000splitTimeButton\000splitTimeCascade\000opp"
        "onentListButton\000opponentListCascade\000copRadarListButton\000copRadar"
        "ListCascade\000splitTimeButton\000splitTimeCascade\000opponentListButton"
        "\000opponentListCascade\000copRadarListButton\000copRadarListCascade\000"
        "presetButton\000presetCascade\000damageButton\000damageCascade\000damage"
        "Button\000damageCascade\000rearViewButton\000rearViewCascade\000rearView"
        "Button\000rearViewCascade\000maineffects\000MinH\000CANCEL_HUD_OPTIONS"
        "\000fullScrImage\000splitScrImage\000player1selected\000player2selected"
        "\000player1dim\000player2dim\000timeImage\000lapsImage\000mpfsImage\000r"
        "adrImage\000tikcImage\000tikrImage\000splitScrImage\000fullScrImage\000p"
        "layer1selected\000player2selected\000player1dim\000player2dim\000player1"
        "selected\000player2selected\000player2dim\000player1dim\000radrImage\000"
        "lapsImage\000oppcImage\000opplImage\000posiImage\000tikcImage\000tikrIma"
        "ge\000tikcImage2\000tikrImage2\000speedoList\000tachList\000presetButton"
        "\000menuTitle\000mirrorButton\000opponentListButton\000copRadarListButto"
        "n\000splittimeButton\000opponentListButton\000presetButton\000opponentLi"
        "stButton\000copRadarListButton\000presetButton\000damageListButton\000MA"
        "P_SCALE",
    -1.0,
    {0.3333333432674408, 13766259376128.0, 12.210758209228516, 51711288.0},
    {3.0, 6.771851540854491e+22, 1.544668090971189e+25, 4.070897635773747e+31, 60919172.0, 1.0694318917455457e-38, 7.441232623159925e+28, 7.55507745849081e+31, 7.714012518143906e+31, 7.747184475493476e+31, 2.3691408205014096e+21, 2.426198718583543e+20, 63538576.0, 61.11270523071289, 7.565513030836199e+28, 3.0082150738759987e+29, 7.745719257400103e+31, 57.35684585571289, 7.565513030836199e+28, 2.9586974723045835e+29, 7.03736801228556e+22, 1.5448168178452834e+25, 2.46500845046013e+32, 1.8526925134222195e+28, 2.9764237249240016e+29, 1.7751393317981307e+28, 1.8483822961965088e+31, 7.772586424815219e+31, 1.0141886425163149e-38, 258165227520.0, 4.464350583124028e+30, 7.714012518143906e+31, 7.747184475493476e+31, 9.476563282005638e+21, 1.0645501433363262e+24, 1.8483804828077794e+31, 7.772586424815219e+31, 1.0141886425163149e-38, 1.5006360095770542e+19, 50662732.0, 9.668959403841238e-44},
    -1.0,
    {0.3333333432674408, 13766259376128.0, 12.210758209228516, 51711288.0},
    3.0,
    "presetButton\000menuTitle\000mirrorButton\000opponentListButton\000copRa"
        "darListButton\000splittimeButton\000damageListButton\000aspdImage\000dmp"
        "hImage\000dkphImage\000bspdImage\000aspdImage2\000dmphImage2\000dkphImag"
        "e2\000atacImage\000dtacImage\000btacImage\000dtacImage2\000atacImage2"
        "\000damiImage\000damtImage\000dambImage\000damiImage2\000damtImage2\000d"
        "ambImage2\000timeImage\000timeImage2\000timcImage\000timcImage2\000posiI"
        "mage\000posiImage2\000lapsImage\000lapsImage2\000rearImage\000mpfsImage"
        "\000mpssImage\000mpssImage2\000opplImage\000oppcImage\000opplImage2\000o"
        "ppcImage2\000radrImage\000radrImage2\000tikrImage\000tikcImage\000tikrIm"
        "age2\000tikcImage2\000B00",
    "going to next audio segment %d\012\000B00\000B00\000LOCATION_TRACKS_LIST"
        "\000T00\000LOCATION_TRACKS_LIST\000B00\000LOCATION_LAPS_BUTTON\000LOCATI"
        "ON_LAPS_CASCADE\000LOCATION_DIR_BUTTON\000LOCATION_DIR_CASCADE\000LOCATI"
        "ON_MIR_BUTTON\000LOCATION_MIR_CASCADE\000LOCATION_NIGHT_BUTTON\000LOCATI"
        "ON_NIGHT_CASCADE\000LOCATION_WEATHER_BUTTON\000LOCATION_WEATHER_CASCADE"
        "\000 0x%lX\000 %ld\000 %f\000,\000kEnum%d\000kText\000kMenu\000,\000,"
        "\000%d\000,\000,\000,\000kEnum%d\000kText\000kMenu\000%s.mnu\000rb\000ne"
        "xtmenu\000flags\000PlayPan\000CommPan",
    "opcars\000ASSISTS_BUTTON\000ASSISTS\000PURSUIT_MODE_SELECTORb\000PURSUIT"
        "_MODE_SELECTORc\000MAIN_OPPONENT_CASCADE\000MAIN_OPPONENT_CASCADE\000ASS"
        "ISTS_BUTTON\000ASSISTS\000PURSUIT_MODE_SELECTORb\000PURSUIT_MODE_SELECTO"
        "Rc\000gamelevel1\000gamelevel2\000SUB_TITLE\000racetype\000%s - %s\000MA"
        "IN_OPPONENT_BUTTON\000MAIN_OPPONENT_CASCADE\000MAIN_OPPONENT_BUTTON\000M"
        "AIN_OPPONENT_CASCADE",
    "opcars\000ASSISTS_BUTTON\000ASSISTS\000MAIN_OPPONENT_CASCADE\000MAIN_OPP"
        "ONENT_CASCADE\000gamelevel1\000gamelevel2\000ASSISTS_BUTTON\000ASSISTS"
        "\000SUB_TITLE\000racetype\000%s - %s\000MAIN_OPPONENT_BUTTON\000MAIN_OPP"
        "ONENT_CASCADE\000MAIN_OPPONENT_BUTTON\000MAIN_OPPONENT_CASCADE\000SET_PL"
        "AYERNAME1\000SHOW_PLAYERNAME1\000MAIN_LOCATION_BUTTON\000MAIN_LOCATION_C"
        "ASCADE\000MAIN_OPPONENT_BUTTON\000SET_PLAYERNAME1\000SHOW_PLAYERNAME1"
        "\000MAIN_LOCATION_BUTTON\000MAIN_LOCATION_CASCADE\000MAIN_OPPONENT_BUTTO"
        "N\000SET_PLAYERNAME2\000SHOW_PLAYERNAME2\000racenow\000B00\000B00\000B00"
        "\000B00\000escape",
    0.015625,
    64.0,
    "hostonly\000mmnu\000%s%s.qfs\000%s%sfsh\000racenow\000credits\000CommPan"
        "\000racenow\000ipx\000rnethost\000postgame\000select\000setup\000mspause"
        "\000pause\000ad\000PSE_CONTINUE\000showcase\000interior\000history\000co"
        "mpare\000compare\000Cr_show",
    0.0078125,
    65536.0,
    "HideMe\000HideMeToo\000HideMe3\000HideMe4\000HideMe5\000HideMe6\000SAVE_"
        "GAME\000SAVE_REPLAY\000pstitle",
    " - ",
    " - ",
    " - ",
    " - ",
    " - \000PSE_QUITBUTTON",
    "ad\000PSE_QUITBUTTON\000PSE_RESTARTBUTTON\000PSE_LAUNCHCAREDIT\000PSE_AI"
        "TUNER\000Hud\000Hud_p1\000Hud_p2\000Hud\000Hud_p1\000Hud_p2\000PS_CONTRO"
        "LS\000SAVE_REPLAY\000AudioB\000CTRL1_FORCEFEED\000CTRL1_DEADZONE\000canc"
        "el\000GAMMA_INTENSITY\000GRAPH_PERSP\000GRAPH_LENSFLARE\000GRAPH_FOG\000"
        "WIDESCREEN_BUTTON\000CARSHADE\000Z_BUFFER\000PROJ_TEX\000PROJ_TEX\000PSG"
        "RAPH_CANCEL\000%scompare.qfs",
    "dgc2",
    "bgc2",
    "cabr\000circuit.qfs\000%s%s",
    "llb1",
    "rlb1",
    "glvb",
    "cr_upgrd",
    "gold\000hi%02d",
    -7.0,
    7.0,
    6.0,
    -6.0,
    -2.0,
    -7.0,
    -10.0,
    -14.0,
    -2.0,
    "nothing\077!\077\012",
    0.1,
    {-0.10000000149011612, 1.579291094848659e-19, 9.196867556404064e-39},
    "---\000---\000---\000---\000%s\000%d\000%d\000%d(+%d)\000%d\000%d (%s)"
        "\000%d(+%d)\000%d\000racenow\000PG_SPEECH\000TRACK_AND_LAPS\000%d %s %s"
        "\000 (%s: %s)\000HP_RECORDS_SHEET\000RECORDS_SHEET\000RACESUMMARY_SHEET"
        "\000TOURNAMENT_SHEET\000COP_SHEET\000TOGGLE_SHEETS\000TOGGLE_SHEETS\000T"
        "OGGLE_CASCADE\000PERFORMANCE_SHEET\000weel\000badg\000viewreplay\000save"
        "replay\000racenow\000Save_Ghost\000Save_Tourny\000Save_KO\000Main_Menu"
        "\000Quit\000RACESUMMARY_SHEET\0004.1.0.0\000%srecords.dat\000%srecords.d"
        "at\000\000%srecords.dat\000%s:  %s   %s   %s\000 \000MMB00\000MMT00\000R"
        "ECORD_DELETE\000HP_RECORDS_SHEET\000RECORDS_SHEET\000RECORDS_LAPBUT\000R"
        "ECORDS_LAPCAS\000weel\000badg",
    0.25,
    0.1,
    0.15,
    0.05,
    "bbr1",
    "orb1",
    "rdb1",
    "but3\000%s: %s",
    "REPAIR_ALL",
    "REPAIR_BODY",
    "REPAIR_ENGINE",
    "REPAIR_SUSPENSION",
    "REPAIR_STEERING",
    "REPAIR_3DOBJ",
    "REPAIR_BARS",
    0.009999999776482582,
    "MMT00\000MMB00\000I00\000I01\000T10\000PB00\000PB01\000PB02\000PB03\000P"
        "B04\000%s%s",
    0.00392156862745098,
    65536.0,
    65536.0,
    {65536.0},
    0.6,
    "aa",
    "axa",
    {0.1428571492433548},
    0.03333333333333333,
    255.0,
    2.0,
    {0.3333333432674408},
    0.6666666666666666,
    0.2,
    20.0,
    6.0,
    4.0,
    "   ",
    14.0,
    640.0,
    640.0,
    "....",
    "...",
    "%d/%d/%d",
    "%d/%d/%d",
    "%d:%d:%d",
    "%d:%d:%d",
    "%f",
    "%f",
    "$%0.0f",
    "%0.0f DM",
    "%0.0f F",
    "%0.0f pesos",
    "%0.0f C",
    "%0.0f L",
    "%1.1f mil SEK",
    "%0.0f SEK",
    "$%0.0f Y",
    1.75,
    5.68,
    9.2,
    {1852.0},
    7.5,
    1e-06,
    {1000000.0},
    119.3,
    "%c ",
    0.4,
    "TR 00-15:",
    "\134",
    "rb",
    "wb\000arial10b.ffn\000galext18.ffn",
    "cr_show",
    "mainCr\000Setup\000rnetlog\000B01\000B02\000SETUP_CIRCUITRACING\000SETUP"
        "_CONNECTPLAYERS\000SETUP_LOADBUTTON\000B00\000SETUP_NfsWebSite\000\134SH"
        "%s.qfs\000\134H%s.qfs\000\134SL%s%02d.qfs\000\134IN_%s.fsh\000compare"
        "\000compare2\000car1\000car2\000opponent\000showcase\000interior\000slid"
        "es\000Cr_show\000Cr_garag\000present\000BMW\000SHOWCASE_3DCAR\000statsch"
        "oice\000statschoiceb\000interior\000slides\000SHOWCASE_3DCAR\000Art\134"
        "\000.qfs\000cutout",
    "snam",
    "name\000cutout2",
    "snam",
    "name",
    "base",
    "base\000base2",
    "base",
    "left",
    "slef",
    "left\000nextslide\000prevslide\000slides\000cutout\000cutout2",
    "base\000base2\000%scompare.qfs",
    "dgc2",
    "dgc2",
    "bup1",
    "bdn1",
    "yup1",
    "ydn1",
    "compare",
    "compare2",
    "%d is bonus\012",
    "%d is Pursuit\012\000PB%02d",
    "done with cars\012\000PB%02d",
    0.1,
    0.4,
    20.0,
    3.0,
    20.0,
    0.5,
    "%scompare.qfs",
    "drc2",
    "dgc2",
    "brc2",
    "bgc2\000ZoomSlider\000GlamSub\000%s\000%s...\000ZoomSlider\000GlamNext"
        "\000R00",
    "---",
    "%5.2f %s",
    "%5.2f %s",
    3.5999999046325684,
    {2.236989974975586, 4.028617717199978e-11, 4.424672768625755e-39},
    "uda3",
    "dda1",
    "uda4",
    "dda2",
    0.00390625,
    -0.6000000238418579,
    0.6000000238418579,
    0.03999999910593033,
    -0.03999999910593033,
    206.0,
    50.0,
    "%s %s\000%s km\000%s km\000flag\000%s%s.qfs\0000\0001\0002\0003\0004\000"
        "5\0006\0007\0008\0009\000home\000redr\000atla\000rock\000coun\000lost"
        "\000aqua\000summ\000empi\0003.6\0005.4\0004.9\0005.5\0005.2\0006.3\0005."
        "3\0006.4\0004.6\0005,8\0008,6\0007,8\0008,8\0008,3\00010,1\0008,5\00010,"
        "2\0007,4\0005.8\0008.6\0007.8\0008.8\0008.3\00010.1\0008.5\00010.2\0007."
        "4\000glo1\000glo2\000glo4\000glo3\000glo4\000glo3\000glo1\000glo2\000glo"
        "4\000glo3\000glo2\000glo1\000glo1\000glo2\000glo3\000glo4\000glo2\000glo"
        "3\000glo1\000\000glo1\000glo2\000glo3\000\000glo1\000glo2\000glo3\000"
        "\000glo1\000glo2\000glo3\000\000glo3\000glo4\000glo2\000glo1\000ss01\000"
        "ss02\000ss04\000ss05\000ss04\000ss03\000ss02\000ss01\000ss05\000ss04\000"
        "ss03\000ss02\000ss04\000ss03\000ss02\000ss01\000ss04\000ss03\000ss02\000"
        "ss01\000ss04\000ss03\000ss01\000ss01\000ss03\000ss02\000ss01\000ss01\000"
        "ss03\000ss02\000ss01\000ss01\000ss04\000ss03\000ss02\000ss01\000%s..."
        "\000Cr_show\000%s...\000but4\000but5\00032bi\000dda3\000rnet\000CAR_SELE"
        "CT_OBJ3DP1\000CAR_SELECT_OBJ3DP2\000COLOR_EDIT",
    "Star\000%d %s\000%d %s\000%d\000Min Value %d, Max Value %d\000%d\000%d"
        "\000%d\000_\000\000%s\000%d %s\000%d %s\000%d\000Min Value %d, Max Value"
        " %d\000%d\000%d\000%s\000%.*f %s\000%.*f %s\000%.*f\000Min Value %f, Max"
        " Value %f\000%f\000%.6f\000%s\000%.*f %s\000%.*f %s\000%.*f",
    {1.52587890625e-05, 2.0194225250547023e-19, 2.9964752587103266e+32, 1.94947010825212e+23, 2.3649379768866544e+20, 2.4687142823626644e+20, 1.9435906131519328e-19, 3.664255354362964e-41},
    {1.52587890625e-05, 3.664255354362964e-41},
    {65536.0, 2.1508047906016137e+23, 4.463315440390983e+30, 1.1258680573860592e+24, 13565985.0, 1.7032690459995272e+25, 1.0504915213121922e-38},
    "Cr_Circ\000Cr_garag\000repair1\000Cr_show\000Cr_upgrd\000copassist1\000c"
        "opassist2\000braking1\000braking2\000collision1\000collision2\000tractio"
        "n1\000traction2\000copassist1\000copassist2\000braking1\000braking2\000c"
        "ollision1\000collision2\000traction1\000traction2\000copassist1\000copas"
        "sist2\000braking1\000braking2\000collision1\000collision2\000traction1"
        "\000traction2\000audiotestText\000glow\000nfslogo\000nfslogo\000screen"
        "\000%s%s\000.\134fedata\134%s\000%s%s",
    "  nm",
    "  hi\000A%02d\000 \000...\000LL1of1\000LL3of3\000...\000...\000racenow"
        "\000CIRCUIT%d\000\000\000\000\000\000p\301\000\000\200A\000\000\004Brace"
        "now\000exitprogram\000...\000LL1of1\000LL3of3\000...\000\000\000\000\000"
        "@B",
    480.0,
    "\000\000pA\000\000p\301trri\000trli\000opcars\000owned\000(AAA)\000(AA)"
        "\000(A)\000(B)\000%s\000opcars\000car2\000cars\000circShowRoom\000owned"
        "\000 (AAA)\000 (AA)\000 (A)\000 (B)\000tracks\000%s (%d %s)\000tracks"
        "\000rectrk\000donthide\000but4\000but5\000uda1\000dda1\000dda3\000uda2"
        "\000dda2\000weel\000badg\00032bi\000badd\000whld\000tracks\000rectrk\000"
        "(AAA)\000bup1\000bdn1\000yup1\000ydn1\000gamelist\000rnetname\000select"
        "\000rnetmain\000join\000rnetloby\000join\000ipx\000joingame\000tracks"
        "\000rectrk\000not anchored\077\012\000owned\000circShowRoom\000cars\000c"
        "ar2\000carCompare1\000carCompare2\000opcars\000tracks\000rectrk\000ib01"
        "\000ib02\000ibt5\000igl2\000B_pu\000bpuh\000but5\000cgl2\000mb01\000mb02"
        "\000but5\000cgl2\00032bi\000dda3\000uda1\000dda1\000uda2\000dda2\000weel"
        "\000badg\000badd\000whld\0004.1.0.0\000generic\000tab\000ndn1\000ndh1"
        "\000cgl2\000long\000toph\000arrowtab\000but1\000but6\000cgl2\000simple"
        "\000bk02\000bk01\000bk03\000LR1of3\000rb04\000rb02\000rbgl\000LR2of3\000"
        "rb05\000rb03\000bk03\000LR3of3\000bk02\000bk01\000bk03\000LR1of2\000rb05"
        "\000rb03\000bk03\000LR2of2\000bk02\000bk01\000bk03\000LL1of1\000bk02\000"
        "bk01\000bk03\000LL1of2\000bk02\000bk01\000bk03\000LL2of2\000bk02\000bk01"
        "\000bk03\000LL1of3\000bk02\000bk01\000bk03\000LL2of3\000bk02\000bk01\000"
        "bk03\000LL3of3\000bk02\000bk01\000bk03\000blist\000cricon\000trhi\000tri"
        "con\000trli\000ComPan\000B___\000B__h\000B__g\000repair\000but2\000but6"
        "\000cgl2\000qfs\000fsh\000%04d\000qfs\000fsh\000%04d",
    0.0031250000465661287,
    0.5,
    0.0625,
    0.998046875,
    0.4,
    10.0,
    "Ag",
    "<%s>",
    "%s\000%s3dobj.fsh",
    "chr0",
    "glw0",
    "shat",
    "engs",
    "Render_GetTm() raM out of raN\012",
    0.25,
    ":OL",
    {0.25},
    0.8,
    0.7,
    0.25,
    4.0,
    255.0,
    0.800000011920929,
    "\315\314\314\276\000\000\000\000\213\332|\252\252\252\372\077\000\000"
        "\000\000\000\000\320\077\000\000\000\000\000\000\020@\000\000\200>\000"
        "\000\000\000\232\231\231\231\231\231\351\077ffffff\346\077\000\000\000C"
        "\315\314L\077",
    {2.0},
    2.0,
    {0.25},
    1.5,
    {255.0},
    255.0,
    "\315\314\314\276\000\000\000\000\213\332|\252\252\252\372\077\000\000"
        "\000\000\000\000\320\077\000\000\000\000\000\000\020@\000\000\200>\000"
        "\000\000\000\232\231\231\231\231\231\351\077ffffff\346\077\000\000\000C"
        "\315\314L\077",
    0.20000000298023224,
    0.20000000298023224,
    0.85,
    0.25,
    0.025,
    0.0062500000931322575,
    0.004166666883975267,
    0.25,
    -0.25,
    0.30000001192092896,
    -0.30000001192092896,
    0.25,
    -1.0,
    -0.5,
    0.0015625000232830644,
    128.0,
    0.25,
    ":OD",
    ":OH",
    ":OC",
    ":HB",
    ":OT",
    ":OLM",
    ":ORM",
    ":OS",
    ":OL",
    ":HLFW",
    ":HRFW",
    ":HLRW",
    ":HRRW",
    ":HB",
    ":HLFW",
    ":HRFW",
    ":HLRW",
    ":HRRW",
    ":OT",
    0.5,
    2.0,
    "DIAMOND",
    "DIAMOND",
    {0.949999988079071},
    0.01,
    2.0,
    0.0027777778450399637,
    0.9800000190734863,
    0.0078125,
    {0},
    0.0027777777777777775,
    "nul\000%sgengo.viv\000go%02d\000%strkgo.viv",
    "%s",
    "%s%d",
    "%s",
    ".FCE",
    "%s%s",
    "tr.TGA\00000.TGA",
    "%s%s\000fedata.fsh",
    '\000',
    '\000',
    '\000',
    "logo",
    {0},
    0.5,
    "TRACK0\000TRACK1\000TRACK2\000TRACK3\000TRACK4\000hill\000germ\000cost"
        "\000park\000fran\000uk\000snow\000gt1\000gt2\000gt3\000home\000redr\000a"
        "tla\000roky\000coun\000lost\000aqua\000summ\000empr\000%d%c",
    0.0020833333333333333,
    0.0015625,
    0.5,
    2.0,
    100.0,
    -0.004999999888241291,
    {0.004999999888241291, 3.050928946140007e+21},
    0.5,
    2.0,
    100.0,
    -0.004999999888241291,
    {0.004999999888241291, 1.0252996673898451e-08, 3.227939616989861e-12, 1.0252989568471094e-08, 5.043655651546658e-14},
    100.0,
    -0.004999999888241291,
    {0.004999999888241291, 1.0252996673898451e-08, 3.227939616989861e-12, 1.0252989568471094e-08, 5.043655651546658e-14},
    100.0,
    -0.004999999888241291,
    0.004999999888241291,
    "SlNo\000SlHi\000SlGl\000Laye\000BkHi\000BoGl\000Fnew\000FBkH\000BoGl\000"
        "Bar \000FBar\000BHiL\000BGlL\000BHiR\000BGlR\000circ\000Dnew\000Bl b\000"
        "BoGl\000Red \000B_no\000B_hi\000B_gl\000Slid\000SliH\000MinH\000MinG\000"
        "PlsH\000PlsG\000%d)\000%d)\000%d\000---\000%d\000%d\000%d/%d\000%d\000%d"
        "\000uda1\000dda1\000dda3\000uda2\000dda2\000bdn1\000bup1\000uda1\000dda1"
        "\000dda3\000uda2\000dda2\000bdn1\000bup1\000\000Microsoft\000Microsoft"
        "\000Microsoft\000Microsoft",
    2.0,
    180.0,
    70.0,
    0.125,
    32500.0,
    -10000.0,
    0.125,
    10000.0,
    -10000.0,
    -0.029999999329447746,
    128.0,
    14000.0,
    10000.0,
    -0.029999999329447746,
    128.0,
    7000.0,
    5000.0,
    1000000.0,
    0.5,
    1000000.0,
    0.5,
    2.240000009536743,
    '\000',
    "\000%sconfig.dat\000%sconfig.dat",
    "\000%stitle_%c.qfs",
    1801675106,
    {0},
    "gridtest",
    "setup",
    "postgame",
    255.0,
    0.007874015718698502,
    0.003921568859368563,
    1.5,
    100.0,
    -50.0,
    0.01,
    "Human Car's Rating:%d \012",
    20.0,
    2.0,
    6.0,
    0.5,
    100.0,
    "4.1.0.0\000mainCR\000setup\000cr_circ\000mainCR\000setup\000cr_circ\000c"
        "r_troph\000mainCR\000setup\000loadsave\000setup\000main\000setup\000main"
        "splt\000setup\000mainmult\000connect\000setup\000connect\000setup\000rne"
        "tloby\000rnetmain\000rnetname\000rnetlog\000connect\000setup\000rnetlog"
        "\000connect\000setup",
    65536.0,
    {65536.0, 4.371962796969376e+24, 5.5581702435025804e-11, 1.0694316114858529e-38},
    65536.0,
    1.52587890625e-05,
    8.0,
    "Hills\000Germany\000Coastal\000Park\000France\000Uk\000Snowy\000Gt1\000G"
        "t2\000Gt3\000Hometown\000Redrock\000Atlantic\000RockyPas\000Country\000L"
        "ostCany\000Aquatica\000Summit\000Empire\000eng\000ger\000fre\000spa\000i"
        "ta\000swe\000jap\000TrNW.ini\000TrN.ini\000TrW.ini\000Tr.ini\000\000hrzS"
        "houldDrawBlack\000strip\000%d\000\000hrzMirror\000strip\000%d\000\000hrz"
        "HasPMX\000strip\000%d\000\000hrzBottomYOff\000strip\000%f\000\000hrzGour"
        "audHeight\000strip\000%f\000\000hrzGouraudMiddle\000strip\000%f\000\000h"
        "rzPmxTop\000strip\000%f\000\000hrzPmxBottom\000strip\000%f\000\000hrzSun"
        "Color\000strip\000[%d,%d,%d]\000\000hrzOppositeSunColor\000strip\000[%d,"
        "%d,%d]\000\000hrzEarthTopColor\000strip\000[%d,%d,%d]\000\000hrzEarthBot"
        "Color\000strip\000[%d,%d,%d]\000\000hrzSkyTopColor\000strip\000[%d,%d,%d"
        "]\000\000hrzfRadius\000strip\000%f\000\000hrzAngle\000strip\000%f\000"
        "\000cloudType\000clouds\000%d\000\000cloudBright\000clouds\000%d\000\000"
        "cloudVariance\000clouds\000%d\000\000cloudNimbus\000clouds\000%f\000\000"
        "cloudFog\000clouds\000%d\000\000cloudVisualHeight\000clouds\000%d\000"
        "\000windSpeed\000clouds\000%d\000\000windDir\000clouds\000%d\000\000clou"
        "dYOffset\000clouds\000%f\000\000cloudHeight\000clouds\000%f\000\000cloud"
        "Uscale\000clouds\000%f\000\000cloudVscale\000clouds\000%f\000\000lightni"
        "ngChance\000lightning\000%d\000\000lightningOffTicks\000lightning\000%d"
        "\000\000fogColor\000fog\000[%d,%d,%d]\000\000fogDensity\000fog\000%d\000"
        "\000fogHorizon\000fog\000%f\000\000fogNumRegions\000fog\000%d\000fog reg"
        "ion %d\000\000startSlice\000%d\000\000s_color\000[%d,%d,%d]\000\000s_den"
        "sity\000%d\000\000centerSlice\000%d\000\000c_color\000[%d,%d,%d]\000\000"
        "c_density\000%d\000\000endSlice\000%d\000\000e_color\000[%d,%d,%d]\000"
        "\000e_density\000%d\000\000type\000weather\000%d\000\000startSlice\000we"
        "ather\000%d\000\000endSlice\000weather\000%d\000\000fade\000weather\000%"
        "d\000\000stayTimeOn\000weather\000%d\000\000fadeTimeOff\000weather\000%d"
        "\000\000stayTimeOff\000weather\000%d\000\000fadeTimeOn\000weather\000%d"
        "\000\000denstiy\000weather\000%d\000\000AmbientRed\000light\000%d\000"
        "\000AmbientGreen\000light\000%d\000\000AmbientBlue\000light\000%d\000"
        "\000lightTheta\000light\000%f\000\000lightRho\000light\000%f\000\000cars"
        "hadow\000light\000[%d,%d,%d,%d]\000\000meteor\000special\000%d\000\000fl"
        "are\000special\000[%d,%d,%d]\000\000fireworks\000special\000%d\000\000fi"
        "reworksAngle\000special\000%f\000\000hasSun\000sun\000%d\000\000angleThe"
        "ta\000sun\000%f\000\000angleRho\000sun\000%f\000\000radius\000sun\000%f"
        "\000\000rotates\000sun\000%d\000\000additive\000sun\000%d\000\000inFront"
        "\000sun\000%d",
    {0.5, 7.163269593812746e-39, 7.98978345404081e-39, 1.307272781288353e+31, 8.024449348449707, 137715777536.0, 3561735847936.0, 6.366873841478416e-39, 773.2391357421875, 843059456.0, 869568896.0, 1.1770907100328463e-43},
    0.0027777778450399637,
    10.0,
    3000.0,
    -0.25,
    "sky.qfs\000CLWN\000CHNW\000SNNW\000CLDN\000CHRN\000SUNN\000CLWD\000CHRW"
        "\000SUNW\000CLDD\000CHRD\000SUND",
    1.52587890625e-05,
    -128.0,
    0.0078125,
    0.5,
    255.0,
    0.0078125,
    {0.003921568859368563},
    0.5,
    3000.0,
    -0.25,
    {-1.0},
    0.0027777777777777775,
    3e-05,
    0.5,
    6.283180236816406,
    {0.0625},
    0.5,
    8.0,
    16.0,
    16.0,
    16.0,
    16.0,
    0.009999999776482582,
    "Render_GetTm() raM out of raN\012",
    65536.0,
    5.0,
    0.75,
    {0.00016666666488163173},
    -0.125,
    0.25,
    0.01,
    0.25,
    0.0003333333333333333,
    0.5,
    3000.0,
    0.002222222276031971,
    {0.5},
    0.125,
    0.25,
    1500.0,
    0.800000011920929,
    50.0,
    125.0,
    -0.15312500298023224,
    {0.0078125},
    0.1,
    1.2000000476837158,
    0.0015625000232830644,
    0.800000011920929,
    0.6000000238418579,
    {0.5},
    0.03333333333333333,
    0.0125,
    0.009375,
    0.0015625000232830644,
    {0.0020833334419876337, 2.946651073551057e+32, 4.18877293961728e-11, 1.0597831110395908e-38, 6.750515808562341e-07, 2.961916615088626e+29, 1.6763881660608604e-07, 1.193992034131952e-07, 4.79417275289278e-39, 1.678279772932001e-07, 6.41094288766908e-10, 6.592699719476514e-10, 6.410800779121928e-10, 6.592557610929362e-10, 6.410658670574776e-10, 6.59241550238221e-10, 6.410516562027624e-10, 6.592273393835058e-10, 6.410374453480472e-10, 6.592131285287905e-10, 6.41023234493332e-10, 131376.0, 3458388197376.0, 876177850368.0, 2.45059075441124e-41},
    {0.5, 1.3911718094796892e-16, 1.6114932339735396e-43, 0.0, 0.0, 1.9324593470463833e-19, 1.1141242730917526e-16, 1.8107914629844426e+22, 2.158858360737415e+29, 0.0004900013445876539, 2.389928532853247e-12, 4.253555930908088e-31, 1.0574355157223074e-38, 9.610417184822452e-15, 6.604053628562325e-33, 1.947978516055535e+23, 9.107825604814934e-12, 2.0363397206561577e-33, 1.1106648052467089e-16, 1.5754944650840112e-19, 3.822651898255543e-14, 1.1974613858087362e-39, 0.0004898033221252263, 2.389928532853247e-12, 4.253555930908088e-31, 9.380493707169188e-39, 9.610417184822452e-15, 6.604053628562325e-33, 1.8216880036222622e-44},
    0.25,
    0.015625,
    0.01,
    192.0,
    48.0,
    96.0,
    144.0,
    -8.0,
    -12.0,
    48.0,
    0.5,
    -1.0,
    "_MPH\000(%f to %f)\000_RPM\000(%f to %f)\000dash.fce",
    "\000dash.fsh\000dash00.tga\000\000\000\000\000\000\000\000@S@\000\000"
        "\232\302:ORM\000:OLM\000:S\000_TOP\000:B\000:R\000:L\000:F\000_LDASH\000"
        "_RPM\000_MPH\000_W\000_DM\000_PM",
    {0.012987012974917889},
    0.012987012987012988,
    "\000\000\000\000\000\000\340\077\000\000\2007",
    "I",
    "+",
    "-",
    "+",
    "-",
    "-",
    "-",
    "99 %s",
    "999 %s",
    "999 %s",
    2.0,
    8.0,
    9.0,
    "/%d",
    "%d",
    8.0,
    4.0,
    3.0,
    "%d",
    0.5,
    32.0,
    0.0015625000232830644,
    0.0020833334419876337,
    64.0,
    3.5999999046325684,
    2.2369000911712646,
    "\000\000\200<",
    "\000\000\000\077",
    "BT\364;",
    "\000\000\200>",
    "\333\017\311@",
    "\000\000\240\077",
    "\253\252\252A",
    "\000\000\200@",
    "\000\000\200\277",
    "\012\327#<",
    "\000\000\000\077",
    "\315\314\014\077",
    "\313l\321;",
    "33\263>",
    "\333\017\311@",
    "\000\000\240\077",
    "UU\005B",
    "\000\000\200@",
    "\000\000\200\277",
    "5",
    "5",
    "%d,%d",
    "%d.%d",
    0.5,
    2.0,
    0.25,
    64.0,
    6.0,
    32.0,
    0.0015625000232830644,
    0.0020833334419876337,
    4.0,
    0.699999988079071,
    0.4000000059604645,
    57.0,
    66.0,
    10.0,
    18.0,
    2.0,
    0.5,
    "\000\000\200<",
    "\000\000\000\077",
    "g>\2638",
    "\012\327\243>",
    "\333\017\311@",
    "\000\000\240\077",
    "\253\252\252A",
    "\000\000\200@",
    "\000\000\200\277",
    "\210EJ<",
    "\000\000\000\077",
    "g>\2638",
    "33\263>",
    "\333\017\311@",
    "\000\000\240\077",
    "\000\000\330A",
    "\000\000\200@",
    "\000\000\200\277",
    {0.5, 1.616685861356674e-16, 5.188577345549561e-11, 1.3147958496833036e+22, 0.0008703023195266724, 1.3147958496833036e+22, 1.0253012661110006e-08, 1.2174963678638988e+22, 1.0252995785720032e-08, 1.4498287087281515e-16, 9.201553498468766e-39, 1.4518871311388774e-16, 3.166856290008277e-15, 1.0252995785720032e-08, 1.2174963678638988e+22, 1.0252995785720032e-08, 1.4498287087281515e-16, 9.201553498468766e-39, 1.5126024527980657e-16, 3.2428608409684756e-12, 1.3147958496833036e+22},
    2.0,
    2.0,
    0.25,
    1.5,
    255.0,
    18.0,
    32.0,
    14.0,
    0.5,
    0.1,
    0.5,
    6.0,
    2.0,
    9.0,
    24.0,
    0.0078125,
    0.0062500000931322575,
    2.0,
    " %",
    "%d",
    "E",
    "%d%%",
    "E",
    0.5,
    100.0,
    0.25,
    24.0,
    6.0,
    4.0,
    110.0,
    0.009999999776482582,
    "/%d",
    "%d",
    0.5,
    8.0,
    4.0,
    3.0,
    0.5,
    4.0,
    "-",
    "+",
    0.5,
    4.0,
    2.0,
    "/%d",
    "%d",
    4.0,
    3.0,
    "%d %s",
    0.5,
    4.0,
    2.0,
    0.3125,
    0.6875,
    0.91,
    0.9975,
    22.0,
    0.0015625000232830644,
    {20.0},
    300.0,
    255.0,
    0.003333333333333333,
    {2.0},
    0.5,
    0.3333333432674408,
    0.5,
    {2.0},
    300.0,
    0.003333333333333333,
    {5.0},
    600.0,
    {2.5},
    0.5,
    0.0015625,
    0.0020833333333333333,
    195.0,
    14.0,
    0.5,
    2.0,
    4.0,
    9.0,
    45.0,
    3.0,
    39.0,
    0.3125,
    0.6875,
    0.91,
    0.9975,
    {0.5},
    0.3125,
    0.6875,
    0.91,
    {0.9975, 8.981980316926623e+270, 9.457115633128514e-308, 1.168207913889276e-307, 1.390718694985069e-307},
    "A",
    "A",
    0.3125,
    0.6875,
    0.91,
    0.9975,
    0.4,
    0.5,
    0.5,
    10.0,
    0.5,
    0.5,
    0.5,
    -1.0,
    6.2831854820251465,
    {10.0},
    0.5,
    {1.52587890625e-05},
    0.3125,
    0.6875,
    0.91,
    0.9975,
    {0.5},
    0.5,
    9.0,
    0.0015625000232830644,
    22.0,
    14.0,
    10.0,
    0.10000000149011612,
    -0.10000000149011612,
    0.5,
    0.125,
    0.1,
    2.0,
    0.0015625,
    0.0020833333333333333,
    0.5,
    "%saccel.txt",
    " \011\015\012",
    "%i",
    " \011\015\012",
    "%s%s",
    "%04d",
    0.00390625,
    0.0625,
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000Micr"
        "osoft SideWinder game pad\000Microsoft SideWinder Freestyle Pro\000Micro"
        "soft SideWinder Force Feedback Wheel\000Microsoft SideWinder 3D Pro\000M"
        "icrosoft SideWinder Precision Pro\000Gravis GrIP\000Gravis Xterminator"
        "\000Logitech WingMan Extreme Digital\000Logitech WingMan Force\000Logite"
        "ch ThunderPad\000CH F-16 Combat Stick\000CH Steering Wheel\000ThrustMast"
        "er Sprint Racing Wheel\000Saitek Cyborg 3D Digital Stick\000glow%d\000[%"
        "d,%d,%d,%d], %d, %d, %d, %0.2f, (%d, %d), T%d\000track glows\000glow%d"
        "\000\000track glows\000[%d,%d,%d,%d], %d, %d, %d, %f, (%d, %d), T%d\000R"
        "ender_GetTm() raM out of raN\012\000\000\000\000\2007\315\314\314\314"
        "\314\314\360\077\232\231\231\231\231\231\231\077\000\000\000\077\000\000"
        "\200>\000\000\000\000\000\000\320\077\000\000\000\000\000\000\340\077"
        "\000\000\360A\000\000\000\000\000\000\000\000\000\000\350\077\000\000"
        "\000\077\000\000\200>\000\000\000\077\000\000\000\277\012\327#<\000\000@"
        "A\000\000\240@\315\314L=\000\000\000\000\000\000\340\077\000\000\200\277"
        "\000\000\200>\000\000@@\000\000\200G\000\000@\077",
    '\000',
    '\000',
    '\000',
    "_sb",
    0.0027777777777777775,
    0.75,
    {2.0},
    0.3,
    {0.75, 1.7039635441702567e-306, 1.7039635441702567e-306, 2.5366883104824415e-24, 16777220.239990234, 1.854010418458049e-130, 1.861156575459565e-25, 4.89330019e-315, 32.0, 131072.0331249237, 1.4757398930305686e+20, 7.478639203115143e+247, 5.988879356274825e-67, 1.2654432857745388e+161, 1.8611565754658502e-25, 4.89330019e-315, 93.0, 0.01, 79164855052032.0, 5.030333414235185e+175, 1.5490691744537212e+237, 1.218815565916787e-306},
    "initrender - too many frame buffers specified\012",
    '\000',
    0.015625,
    '\000',
    "showmad - no MAD chunks found\012",
    '\000',
    6.2831853,
    "Data\134Carp.txt\000wb\000\134nfs4\134frontend\134MenuCom.c\000\134nfs4"
        "\134frontend\134MenuCom.c\000\134nfs4\134frontend\134MenuCom.c\000AMF=%d"
        " %s(%d) '%s'.\012\000Cars\000Carp.txt\000car.viv\000carp.txt\000car.VIV"
        "\000host doesn't have car installed, But it should!!!\0004.1.0.0\000exit"
        "program\000escape\000%smouse.fsh",
    0.5,
    {-1.0, 0.00048935750965029, 48759092.0, 7.734988156869557e-39},
    0.5,
    '\000',
    '\000',
    "Cannot support texture type",
    '\000',
    "Invalid car texture type",
    "%s.viv",
    "car.fce",
    "\134nfs4\134game\134mrc.c",
    "%s(%d)\012",
    6.0,
    255.0,
    255.0,
    '\000',
    '\000',
    '\000',
    '\000',
    "MrC_ObjectInitTGA, object has %d textures",
    "%s.fce",
    "%s00.tga",
    "%s.art",
    "Render_GetTm() raM out of raN\012",
    -0.5,
    -0.25,
    65536.0,
    65536.0,
    {2.0},
    0.707106,
    0.5,
    "Contacting game host.\000TCP\000EA NPS\000IPX\000TCP gather\000DirectPla"
        "y\000IPX\000DirectPlay IPX\000TCP\000DirectPlay TCP\000P %d\0004.1.0.0"
        "\000\000\000\000RASAPI32\000RasDialA\000RasEnumConnectionsA\000RasEnumEn"
        "triesA\000RasGetConnectStatusA\000RasHangUpA\000RasGetProjectionInfoA",
    0.9722222222222222,
    0.5,
    {0.013888888992369175},
    0.5,
    0.95,
    {0.5},
    1024.0,
    {0.5},
    4.0,
    0.0833333,
    4.0,
    8.0,
    0.012500000186264515,
    0.05000000074505806,
    {0.5},
    0.1,
    {0.03125, 0.0, 0.0, 1.75},
    0.9722222222222222,
    0.02,
    0.5,
    -0.5,
    0.9722222222222222,
    0.1,
    0.25,
    0.2,
    0.20000000298023224,
    0.5,
    {4.0},
    0.75,
    5.0,
    2.4000000953674316,
    -2.4000000953674316,
    0.75,
    {0.20000000298023224},
    2.0,
    {0.03125},
    0.6,
    -0.06131250038743019,
    -0.30656251311302185,
    0.015625,
    0.015625,
    0.33000001311302185,
    16.0,
    0.125,
    10.0,
    {-0.06131250038743019},
    0.03125,
    0.015625,
    '\000',
    "play",
    '\000',
    '\000',
    {0},
    "NFS4_RUNNING_MUTEX",
    "The game is already running.",
    "Cannot allocate at least 26MiB of memory.",
    "http://www.NeedForSpeed.com",
    "http://www.cars.earacing.com",
    "http://www.EARacing.com\000%0.0f\000%0.1f\000%0.2f\000%0.3f\000%0.4f\000"
        "%0.5f\000%0.6f\000SOFTWARE\134Classes\134AudioCD\134shell",
    "nfs4.ini",
    "NFS4",
    "Language",
    "NoMovies",
    "SingleProcAffinity",
    "NoErrorReporting",
    "OwnHeapLimitMb",
    "Variant",
    "ThrashDriver",
    "dx6",
    "drivers\134",
    "\134thrash.ini",
    "THRASH",
    "File",
    "Type",
    "FogSupport",
    "DirectDrawLagFix",
    "ENV",
    "DDRAW.DLL",
    "SetAppCompatData",
    "KERNEL32.DLL",
    "SetProcessAffinityMask",
    "SetDllDirectoryA\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000-D3D\000%d\00012:29:53\000Feb 16 200"
        "1\000%s\011Build: %s  %s  E.A. Seattle\012\000Description\000Switch (pre"
        "ceed with dash)\000  %s\011   \011%s\012\000============================"
        "======\000=====================\000  %s\011   \011%s\012\000  %s%s\011"
        "\011%s\012",
    "Invalid argument",
    "Usage\000PatchRestart\000\000You have called a function that does not ex"
        "ist within the DLL you loaded.\015\012\000You have called a function tha"
        "t in a DLL that has been unloaded.\015\012\000NPSDLL_CheckVersionString"
        "\000NPSConnectToServer\000NPSInitIdleCallback\000NPSAddCommChannel\000NP"
        "SAddCommChannelAtSlot\000NPSRequestSlotPosition\000NPSFreeSlotPosition"
        "\000NPSSetChannelClosed\000NPSGetSlotList\000NPSQueryCommChannel\000NPSC"
        "loseCommChannel\000NPSLogOffServer\000NPSGetUserList\000NPSStartGame\000"
        "NPSGetMyUserData\000NPSSetMyUserData\000NPSGetUserData\000NPSSendMessage"
        "\000NPSSendLoggedMessage\000NPSSendCommand\000NPSGetUserCount\000NPSGetC"
        "ommChannelCount\000NPSGetLastCommError\000NPSInitializeCommProfile\000NP"
        "SGetCommProfile\000NPSStartGameServer\000NPSGetUsersOnServer\000NPSGetRI"
        "FFList\000NPSGetServerInfo\000NPSGetReadyList\000NPSSetCommChannelFlags"
        "\000NPSSetServerFlags\000NPSReadGameMessage\000NPSGetServerList\000NPSSe"
        "tHeartbeatTimeout\000NPSGetHeartbeatTimeout\000NPSSetCommChannelData\000"
        "NPSGetCommChannelData\000NPSSendFileToPlugIn\000NPSBootUserFromChannel"
        "\000NPSLocatePlayer\000NPSTerminateGameServer\000NPSGetGameServersList"
        "\000NPSStartGameServerOnHost\000NPSSetTimeoutRate\000AnalyzeInit\000Anal"
        "yzeClose\000AnalyzeSetInternals\000AnalyzeSetProtocol\000AnalyzeProtocol"
        "Init\000AnalyzeProtocolClose\000AnalyzeProtocolPing\000AnalyzeLatency"
        "\000AnalyzeThroughput\000AnalyzeHops\000NPSUserLogin\000NPSLogOutUser"
        "\000NPSLogOutGameUser\000NPSCreateEaAccount\000NPSUpdateEaAccount\000NPS"
        "GetFirstGamePersona\000NPSGetNextGamePersona\000NPSSelectGamePersona\000"
        "NPSCreateGamePersona\000NPSUpdateGamePersona\000NPSDeleteGamePersona\000"
        "NPSGetPersonaInfo\000NPSGetPersonaInfoByName\000NPSUpdateGameBlob\000NPS"
        "GetFirstBuddy\000NPSGetNextBuddy\000NPSAddToBuddyList\000NPSAddToBuddyLi"
        "stByName\000NPSRemoveFromBuddyList\000NPSClearBuddyList\000NPSGetBuddyIn"
        "fo\000NPSGetBuddyInfoByName\000NPSGetGameVersion\000NPSGetNextServer\000"
        "NPSGetFirstServerData\000NPSGetNextServerData\000NPSGetGenericHighScoreD"
        "ata\000NPSPutGenericHighScoreData\000NPSGetPlayerRank\000NPSGetGenericFi"
        "eldRanking\000NPSGetFirstTopPlayer\000NPSGetNextTopPlayer\000NPSGetFirst"
        "LeaderBoard\000NPSGetNextLeaderBoard\000NPSFileBugReport\000NPSDeleteGen"
        "ericHighScoreData\000NPSLOGINCLIENTDLL_CheckVersionString\000NPSGetMail"
        "\000NPSSendMail\000NPSGetFirstMail\000NPSGetNextMail\000NPSDeleteMail"
        "\000SetVerboseMode\000SetLobbyMode\000GetLastNPSError\000GetErrorString"
        "\000ConnectToLobbyServer\000DisconnectFromLobbyServer\000ChangeUserInfor"
        "mation\000GetLobbyUserInformation\000SetLobbyUserInformation\000RequestP"
        "ingUpdate\000FindLobbyCommID\000ConnectToRoomServer\000SetRoomServerSlee"
        "p\000SetRoomClosed\000SetLobbyServerSleep\000DisconnectFromRoomServer"
        "\000ChangeToRoom\000ChangeToRoomAtSlot\000ConnectToRoomLobby\000ChangeTo"
        "CreatedRoom\000ChangeToCreatedRoomAtSlot\000ChangeRoomInformation\000Boo"
        "tUserFromRoom\000LeaveRoom\000SendChatToRoom\000SendChatToUserInRoom\000"
        "SendChatToUsersInRoom\000SendChatToLobby\000SendChatToBuddy\000SendLogge"
        "dChatToRoom\000SendLoggedChatToUserInRoom\000SendLoggedChatToUsersInRoom"
        "\000SendLoggedChatToLobby\000SendLoggedChatToBuddy\000RoomReadyPlayer"
        "\000StartGameServer\000GetGameServerInfo\000RegisterChatCallbacks\000Reg"
        "isterListCallbacks\000RegisterStatusCallbacks\000RegisterFindCallbacks"
        "\000GetCurrentRoomName\000GetLobbyUserCount\000GetRoomServerUserCount"
        "\000GetRoomUserCount\000GetFirstLobby\000ConnectToRoomLobby\000StartSing"
        "lePlayerGame\000KickUserOutOfSystem\000KickUserOutOfRoom\000SendSystemMe"
        "ssageToRoom\000SendChatToAllUsersLoggedIn\000SendLoggedChatToAllUsersLog"
        "gedIn\000ExitCommunicate\000InitCommunicate\000NPSClientDLL_CheckVersion"
        "String\000GetRoomListFromPartialName\000GetLobbyListFromPartialName\000G"
        "etUserListFromPartialName\000UpdateLobbyList\000UpdateRoomList\000Update"
        "RoomUserList\000GetRoomUpdate\000SetAnalyzeConnectionRange\000UpdateRoom"
        "SlotList\000RoomRequestSlot\000RoomFreeSlot\000NPSPush_EnQPatch\000NPSPu"
        "sh_EnQSystemPatch\000NPSPush_DeQPatch\000NPSPush_StartUpdates\000NPSPush"
        "_GetStatus\000NPSPush_GetUpdateStatus\000NPSPush_GetPath_PBA\000NPSPush_"
        "Cancel\000NPSPush_Abort\000LoadUnloadFunctions DLLType case not found"
        "\012\000Error %d on LoadLibrary %s\012\000SOFTWARE\134Electronic Arts"
        "\134Network Play System\134DLL\000DEVELOP_MODE\000ON\0001\000on\000yes"
        "\000YES\000SOFTWARE\134Electronic Arts\134Network Play System\134DLL\000"
        "_DEVELOP\000\134\000LoginServerIP\000LobbyServerIP\000PatchServerIP\000L"
        "oginServerPort\000LobbyServerPort\000PatchServerPort\000LoginServerIP"
        "\000LobbyServerIP\000PatchServerIP\000LoginServerPort\000LobbyServerPort"
        "\000PatchServerPort\000PBA.EXE\0004.1.0.0\000NPSDLL\000LoginClient\000An"
        "alyzeAPI\000NPSClientDLL\000NPSPush\000Marimba\000NPSDLL\000LoginClient"
        "\000AnalyzeAPI\000NPSClientDLL\000NPSPush\000mrbupd",
    "\134nfs4\134game\134packet.c",
    "\134nfs4\134game\134packet.c",
    "\134nfs4\134game\134packet.c",
    "AMF=%d %s(%d) \012Game Versions Differ:\012Local = %s\012Host  = %s\0004"
        ".1.0.0\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000SaveData\134\000Data\134Tracks\134\000Data\134GameArt\134\000Data"
        "\134Cars\134\000Data\134Audio\134Music\134\000Data\134Audio\134SFX\134"
        "\000Data\134Audio\134Speech\134\000Data\134Menus\134\000Data\134Text\134"
        "\000Data\134Movies\134\000Data\134FeArt\134\000Data\134Showcase\134\000D"
        "ata\134FeArt\134Track\134\000Data\134FeArt\134VidWall\134",
    0.625,
    0.46000000834465027,
    0.5600000023841858,
    0.5,
    0.05000000074505806,
    0.75,
    0.30000001192092896,
    0.699999988079071,
    -0.05000000074505806,
    -1.0,
    0.25,
    -0.10000000149011612,
    0.10000000149011612,
    1.75,
    0.3333333432674408,
    1.5,
    0.3675715923309326,
    0.9800000190734863,
    0.5,
    0.6700000166893005,
    256.0,
    0.0020000000949949026,
    {0.25},
    0.05,
    {0.03125},
    0.05,
    0.5,
    0.9800000190734863,
    -1.0,
    60.0,
    0.003921568859368563,
    0.0078125,
    {0.5},
    0.25,
    0.8,
    0.9,
    1.409999966621399,
    10.0,
    1.75,
    1.5,
    0.3333333432674408,
    0.3675715923309326,
    0.5,
    0.009999999776482582,
    14.0,
    10.0,
    -6.0,
    8.0,
    500.0,
    -0.30000001192092896,
    10240.0,
    1.149999976158142,
    0.6000000238418579,
    1.5,
    2.0,
    4.0,
    -0.800000011920929,
    24.0,
    12.0,
    3.0,
    6.0,
    32.0,
    16.0,
    40.0,
    28.0,
    4.0,
    12.0,
    0.25,
    0.949999988079071,
    0.5,
    0.05000000074505806,
    0.15000000596046448,
    2.0,
    5.0,
    1.5,
    0.25,
    0.949999988079071,
    0.5,
    {0.8500000238418579},
    -0.5,
    -12.56636,
    0.8,
    0.75,
    0.5,
    2.0,
    4.0,
    0.019999999552965164,
    13.399999618530273,
    127.0,
    0.25,
    0.014999999664723873,
    0.800000011920929,
    1.399999976158142,
    10.0,
    0.5,
    0.25,
    0.00559999980032444,
    0.8500000238418579,
    0.550000011920929,
    -0.05000000074505806,
    {2.0},
    -0.15,
    {40.0},
    0.015,
    1.5,
    0.0078125,
    0.0027777778450399637,
    -1.0,
    5.0,
    32.0,
    0.5,
    -11.175749778747559,
    0.0694444477558136,
    0.02777777798473835,
    0.5,
    1.2,
    0.05000000074505806,
    0.25,
    2.0,
    0.10000000149011612,
    {0.03125},
    4.0,
    0.03125,
    0.75,
    1.100000023841858,
    0.5,
    0.8999999761581421,
    0.10000000149011612,
    -1.0,
    64.0,
    5.0,
    2.0,
    -1.0,
    0.09000000357627869,
    0.8999999761581421,
    0.9900000095367432,
    0.9984999895095825,
    0.9994999766349792,
    0.5,
    64.0,
    5.0,
    4.0,
    0.949999988079071,
    {6.2831854820251465},
    0.5,
    0.9800000190734863,
    0.20000000298023224,
    {0.9900000095367432},
    2.0,
    0.8999999761581421,
    0.699999988079071,
    0.800000011920929,
    4.0,
    5.0,
    0.800000011920929,
    0.5,
    20.0,
    32.0,
    32.0,
    0.012500000186264515,
    -0.25,
    0.10000000149011612,
    0.5,
    ", \011\012\015\000%d\000, \011\012\015\000, \011\012\015\000%f\000, \011"
        "\012\015\000(%d)",
    "\000%s(%d)\015\012",
    "%d",
    "%d",
    ",",
    "%d",
    ",",
    "%d",
    ",",
    "%ld",
    ",",
    "%f",
    ",",
    "%f",
    ",",
    "\015\012",
    '\000',
    '\000',
    1.52587890625e-05,
    "%s(%d)\000Serial Number\000Car Classification\000mass [kg]\000number of "
        "gears (reverse + neutral + forward gears)\000number of gears (automatic,"
        " r, n, forward)\000gear shift delay (ticks)\000shift blip in rpm (size 8"
        ")\000brake blip in rpm (size 8)\000velocity to rpm ratio (size 8)\000vel"
        "ocity to rpm ratio automatic(size 8)\000gear ratios (size 8)\000gear rat"
        "ios automatic (size 8)\000gear efficiency (size 8)\000gear efficiency au"
        "tomatic (size 8)\000torque curve (size 21) in 500 rpm increments\000fina"
        "l gear\000final gear automatic\000engine minimum rpm\000engine redline i"
        "n rpm\000maximum velocity of car [m/s]\000top speed cap [m/s]\000front d"
        "rive ratio\000Uses Antilock Brake System\000maximum braking deceleration"
        "\000front bias brake ratio\000gas increasing curve\000gas decreasing cur"
        "ve\000brake increasing curve\000brake decreasing curve\000wheel base\000"
        "front grip bias\000power steering (boolean)\000minimum steering accelera"
        "tion\000turn in ramp\000turn out ramp\000lateral acceleration grip multi"
        "plier\000understeer gradient\000aerodynamic downforce multiplier\000gas "
        "off factor\000g transfer factor\000turning circle radius\000tire specs f"
        "ront\000tire specs rear\000tire wear\000Slide Multiplier\000Spin Velocit"
        "y Cap\000Slide Velocity Cap\000Slide Assistance Factor\000Push Factor"
        "\000Low Turn Factor (the lower the figure, the better the turn)\000High "
        "Turn Factor (the lower the figure, the better the turn)\000pitch roll fa"
        "ctor\000road bumpiness factor\000spoiler function type\000spoiler activa"
        "tion speed [m/s]\000gradual turn cutoff\000medium turn cutoff\000sharp t"
        "urn cutoff\000medium turn speed modifier\000sharp turn speed modifier"
        "\000extreme turn speed modifier\000subdivide level\000camera arm\000Body"
        " Damage\000Engine Damage\000Suspension Damage\000Engine Tuning\000Brake "
        "Balance\000Steering Speed\000Gear Rat Factor\000Suspension Stiffness\000"
        "Aero Factor\000Tire Factor\000AI ACC0 acceleration table section\000AI A"
        "CC1 acceleration table section\000AI ACC2 acceleration table section\000"
        "AI ACC3 acceleration table section\000AI ACC4 acceleration table section"
        "\000AI ACC5 acceleration table section\000AI ACC6 acceleration table sec"
        "tion\000AI ACC7 acceleration table section",
    '\000',
    '\000',
    '\000',
    "\134nfs4\134game\134platform.c",
    "\134nfs4\134game\134platform.c",
    "\134nfs4\134game\134platform.c",
    "AMF=%d %s(%d) ",
    "0",
    "SST_SLIDETECT",
    "\134nfs4\134game\134platform.c",
    "\134nfs4\134game\134platform.c",
    "\134nfs4\134game\134platform.c",
    "AMF=%d %s(%d) ",
    '\000',
    "\134nfs4\134game\134platform.c",
    "\134nfs4\134game\134platform.c",
    "\134nfs4\134game\134platform.c",
    "AMF=%d %s(%d) ",
    "%d",
    "%s: At %ld %s\012\012",
    "SOFTWARE\134Microsoft\134Windows\134CurrentVersion\134Explorer\134Shell "
        "Folders",
    "Desktop",
    "DDRAW.DLL",
    "DirectDrawCreate",
    '\000',
    "SST_VIDEO_24BPP",
    '\000',
    "FX_GLIDE_SHAMELESS_PLUG",
    "1",
    "FX_GLIDE_NO_SPLASH",
    "1",
    "SST_DUALHEAD",
    "1",
    "SSTV2_DUALHEAD",
    "SST_RGAMMA",
    '\000',
    "SST_RGAMMA",
    "SSTV2_RGAMMA",
    '\000',
    "SSTV2_RGAMMA",
    "SST_RGAMMA",
    '\000',
    "SST_GGAMMA",
    "SSTV2_RGAMMA",
    '\000',
    "SSTV2_GGAMMA",
    "SST_RGAMMA",
    '\000',
    "SST_BGAMMA",
    "SSTV2_RGAMMA",
    '\000',
    "SSTV2_BGAMMA",
    "SST_RGAMMA",
    '\000',
    "SST_GAMMA",
    "SSTV2_RGAMMA",
    '\000',
    "SSTV2_GAMMA",
    "0",
    "SST_SWAP_EN_WAIT_ON_VSYNC",
    "0",
    "SSTV2_SWAP_EN_WAIT_ON_VSYNC\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000The Microsoft DirectX 6 drivers must"
        " be installed for Need For Speed to run!\000Sie m\374ssen die Microsoft "
        "DirectX 6-Treiber installieren, um Need For Speed zu starten.\000Vous de"
        "vez installer les gestionnaires DirectX 6 de Microsoft pour que Need For"
        " Speed fonctionne.\000Para que funcione Need For Speed los controladores"
        " DirectX 6 de Microsoft han de estar instalados.\000I driver DirectX 6 d"
        "i Microsoft devono essere installati per poter eseguire Need For Speed!"
        "\000Microsoft DirectX 6 drivrutinerna m\345ste installeras f\366r att Ne"
        "ed For Speed ska fungera\000A required DLL was not found. (%s)\000Eine b"
        "en\366tigte DLL-Datei wurde nicht gefunden. (%s)\000Un fichier DLL requi"
        "s est introuvable. (%s)\000El fichero DLL requerido no ha sido encontrad"
        "o. (%s)\000Una DLL necessaria non \350 stata trovata. (%s)\000En n\366dv"
        "\344ndig DLL fil hittades ej. (%s)\000Need For Speed cannot run if deskt"
        "op bitdepth is less than 8.\000Need For Speed l\344uft nicht, wenn die D"
        "esktop-Bit-Tiefe weniger als 8 ist.\000Need For Speed ne peut pas foncti"
        "onner si le bureau n'affiche pas au moins 256 couleurs.\000Need For Spee"
        "d cannot run if desktop bitdepth is less than 8.\000Need For Speed canno"
        "t run if desktop bitdepth is less than 8.\000Need For Speed cannot run i"
        "f desktop bitdepth is less than 8.\000Need For Speed files are corrupted"
        "; please re-install.\000Dateien von Need For Speed sind defekt. Bitte ne"
        "u installieren.\000Les fichiers de Need For Speed sont alt\351r\351s ; v"
        "euillez r\351installer le jeu.\000Need For Speed files are corrupted; pl"
        "ease re-install.\000Need For Speed files are corrupted; please re-instal"
        "l.\000Need For Speed files are corrupted; please re-install.\000Warning "
        "#   \000Warnung #   \000Avertissement #   \000Advertencia #   \000Attenz"
        "ione #   \000Varning #   \000bytes, your texture RAM resources are too l"
        "ow to run Need For Speed.\012If you encounter problems please refer to t"
        "he system requirements.\000Ihre Systemvoraussetzungen sind m\366glicherw"
        "eise nicht ausreichend,\012um Need For Speed laufen zu lassen.  Falls Si"
        "e auf Probleme sto\337en, ziehen\012Sie bitte die Referenzkarte oder die"
        " Readme-Datei zu Rate.\000La m\351moire de votre syst\350me peut \352tre"
        " insuffisante pour ex\351cuter \012Need For Speed.  Si le probl\350me es"
        "t confirm\351, veuillez vous reporter \340 la \012carte de r\351f\351ren"
        "ce et/ou au fichier lisezmoi.\000Las caracter\355sticas de tu sistema no"
        " son lo suficiente r\341pidas para \012Need For Speed.  Si tienes alg"
        "\372n problema por favor consulta la tarjeta \012de referencia y/o el fi"
        "chero Leeme\000Le risorse del PC possono non essere sufficienti per eseg"
        "uire\012Need For Speed.  Se si verificano problemi leggi il manuale e/o "
        "il file readme.\000Dina systemresurser kan vara f\366r l\345ga f\366r at"
        "t kunna k\366ra \012Need For Speed.  Om n\345gra problem uppst\345r, var"
        " v\344nlig konsultera \012referensh\344ftet och/eller readme filen\000Wa"
        "rning\000Warnung\000Avertissement\000Advertencia\000Attenzione\000Varnin"
        "g\000Your system resources may be too low to run Need For Speed.\012If y"
        "ou encounter problems please refer to the reference card and/or readme f"
        "ile.\000Ihre Systemvoraussetzungen sind m\366glicherweise nicht ausreich"
        "end,\012um Need For Speed laufen zu lassen.  Falls Sie auf Probleme sto"
        "\337en, ziehen\012Sie bitte die Referenzkarte oder die Readme-Datei zu R"
        "ate.\000La m\351moire de votre syst\350me peut \352tre insuffisante pour"
        " ex\351cuter \012Need For Speed.  Si le probl\350me est confirm\351, veu"
        "illez vous reporter \340 la \012carte de r\351f\351rence et/ou au fichie"
        "r lisezmoi.\000Las caracter\355sticas de tu sistema no son lo suficiente"
        " r\341pidas para \012Need For Speed.  Si tienes alg\372n problema por fa"
        "vor consulta la tarjeta \012de referencia y/o el fichero Leeme\000Le ris"
        "orse del PC possono non essere sufficienti per eseguire\012Need For Spee"
        "d.  Se si verificano problemi leggi il manuale e/o il file readme.\000Di"
        "na systemresurser kan vara f\366r l\345ga f\366r att kunna k\366ra \012N"
        "eed For Speed.  Om n\345gra problem uppst\345r, var v\344nlig konsultera"
        " \012referensh\344ftet och/eller readme filen\000Warning\000Warnung\000A"
        "vertissement\000Advertencia\000Attenzione\000Varning\000Your hard drive "
        "has less than 1MB free space.\012If you encounter problems please refer "
        "to the reference card.\000Auf Ihrer Festplatte sind weniger als 1 MB fre"
        "i.\012Falls Sie auf Probleme sto\337en, ziehen Sie bitte die\012Referenz"
        "karte oder die Readme-Datei zu Rate.\000Votre disque dur dispose de moin"
        "s d' 1 Mo d'espace libre.\012  Si le probl\350me est confirm\351, veuill"
        "ez vous\012 reporter \340 la carte de r\351f\351rence et/ou au fichier l"
        "isezmoi.\000Tu disco duro tiene menos de 1Mb de espacio libre disponible"
        ".\012  Si tienes alg\372n problema por favor consulta\012 la tarjeta de "
        "referencia y/o el fichero Leeme\000Il tuo hard disk dispone di meno di 1"
        "MB di spazio libero.\012Se si verificano problemi leggi il manuale e/o i"
        "l file readme.\000Din h\345rd disk har mindre \344n 1MB ledigt utrymme. "
        " Om n\345gra \012problem uppst\345r, var v\344nlig konsultera referensh"
        "\344ftet\012 och/eller readme filen\000Warning\000Warnung\000Avertisseme"
        "nt\000Advertencia\000Attenzione\000Varning\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000---\000%s, %s\000playpan\000%s:  \000%s:"
        " %d\000%s: %d\000%s: %d\000%s %d\000-\000%s: \000%s\000-",
    "but5",
    "but4\000PlayPan\000TT00\000TG00\000DDL00\000T10\000T11\000TB10\000TG10"
        "\000DDL00\000CEG00\000CEG01\000DDL00\000RSG00\000RST00\000DDL00\000PRESE"
        "NTATION_3DCAR",
    0.0001,
    "\000\000\000\077\000\000\000@:LICENSE\000EURO\000:LICMED\000:LICLOW\000R"
        "ender_GetTm() raM out of raN\012\000%splate.fsh",
    "\000:LICENSE\000EURO\000%04x",
    "back\000%04x",
    0.0078125,
    0.5,
    0.25,
    0.85,
    0.25,
    "%s.fce",
    "\000%s00.tga",
    "germ.tga",
    "uk.tga",
    "fran.tga",
    "aus.tga\000%s.fce",
    "\000cop.fce",
    "\000cop.art\000%s%d\000:HLFW\000:MLFW\000:HRFW\000:MRFW\000:HRRW\000:MLR"
        "W\000:HLRW\000:MRRW",
    0.5,
    30.0,
    0.10000000149011612,
    0.05000000074505806,
    0.75,
    0.3333333432674408,
    {65536.0},
    0.0013071895424836603,
    0.3,
    {0.699999988079071},
    30.0,
    -30.0,
    0.03333333507180214,
    0.5,
    0.00048828125,
    228.0,
    0.20000000298023224,
    0.25,
    4.0,
    0.8,
    128.0,
    0.25,
    255.0,
    198.0,
    {2.0},
    2.0,
    1.5,
    255.0,
    -0.15000000596046448,
    0.03333333507180214,
    0.1,
    0.5,
    -0.5,
    0.25,
    {-1.0},
    -1.0,
    {1.52587890625e-05},
    0.025,
    {0.03333333507180214},
    0.1,
    0.5,
    -0.5,
    0.05000000074505806,
    -0.05000000074505806,
    0.25,
    {-1.0},
    -1.0,
    0.025,
    2.0,
    0.25,
    -0.25,
    0.30000001192092896,
    -0.30000001192092896,
    0.9,
    1.52587890625e-05,
    0.0625,
    {65536.0, 6.087052755032786e-39, 13074.056640625, 190465.359375, 8.014914340700011e-39, 219346272256.0, 190465.359375, 8.019219129582417e-39, 6.088846417067122e-39, 13075.306640625, 195036528.0, 8.014914340700011e-39, 225809694720.0, 195036528.0, 8.01921072179163e-39, 6.088487684660254e-39, 6.091357543915192e-39},
    1.52587890625e-05,
    {0.25},
    0.1,
    1.52587890625e-05,
    0.10000000149011612,
    {-0.10000000149011612, 6.091357543915192e-39, 6.088487684660254e-39, 6.088846417067122e-39, 6.087052755032786e-39, 6.088846417067122e-39, 6.088487684660254e-39, 6.091357543915192e-39},
    {255.0},
    0.125,
    0.85,
    0.85,
    0.125,
    ":HB\000:MB\000:LB\000:TB\000:HLFW\000:MLFW\000:HRFW\000:MRFW\000:HLRW"
        "\000:MRRW\000:HRRW\000:MLRW\000:HLMW\000:MLMW\000:HRMW\000:MRMW\000:OL"
        "\000:OL\000:OND\000:OND\000:OND\000:OD\000:OD\000:OD\000:OH\000:OH\000:O"
        "H\000:OC\000:OC\000:OC\000:OLM\000:ORM\000:OS\000:OS\000:OS\000:OT\000:O"
        "T\000:OT\000:ODL\000:ORB\000:OLB\000NFS High Stakes\000NFS High Stakes"
        "\000NFS High Stakes\000NFS High Stakes\0004.1.0.0",
    "rb",
    "\000Render_GetTm() raM out of raN\012\000rp4\000%sreplay.%s\000\000rp4"
        "\000%sreplay.%s\000rb+\000rb+\000escape\000logon\000create\000accountinf"
        "o\0004.1.0.0\000escape\000create\000select\000delete\000personalist\000s"
        "elect\000delete\000select\000delete\000create\000personalist\000%s \042%"
        "s\042\077\000personalist\000Connecting to main lobby.\000Connecting to m"
        "ain lobby.\012(Note: Scores not loaded)\000Creating persona\000Leading a"
        "nd trailing spaces are not allowed\000%.0f\000%.0f",
    0.009999999776482582,
    1.1574074074074073e-05,
    "4.1.0.0\000escape\000join\000shiftme\000lobbylist",
    "\000join\000lobbylist\000%d\0004.1.0.0\000escape\000create",
    "join\000%s %s\000shiftme\000lobbylist",
    '\000',
    "join\000Knockout\000Tournament\000Connecting to %s lobby.\000lobbylist",
    0,
    "join",
    0,
    "%d\0004.1.0.0\000escape\000%s %s\000shiftme\000Leaving -> \042%s\042\000"
        "Verifying game version.\000Contacted %d of %d racers.\000Contacted %d of"
        " %d racers.\000Closing old game connection.\000Connecting to game server"
        ".\000LOCATION_TRACKS_LIST\000LOCATION_LAPS_BUTTON\000LOCATION_LAPS_CASCA"
        "DE\000LOCATION_DIR_BUTTON\000LOCATION_DIR_CASCADE\000LOCATION_MIR_BUTTON"
        "\000LOCATION_MIR_CASCADE\000LOCATION_NIGHT_BUTTON\000LOCATION_NIGHT_CASC"
        "ADE\000LOCATION_WEATHER_BUTTON\000LOCATION_WEATHER_CASCADE\000hostonly"
        "\0004.1.0.0\000NFS 4\000Your account is registered.  Please go to www.EA"
        "racing.com to activate this game for your account.\000Please reboot your"
        " computer for the last patch to complete (%d).\000Error loading NPS DLL'"
        "s (%d).\000NFS High Stakes\000NFS High Stakes\000NFS High Stakes\000\000"
        "TCPwDrop\000www.earacing.com\0004.1.0.0",
    "Software\134Microsoft\134Windows\134CurrentVersion\134App Paths\134roger"
        ".exe",
    " /leave",
    " /create",
    " /join ",
    "Software\134Microsoft\134Windows\134CurrentVersion\134App Paths\134roger"
        ".exe",
    " /leave",
    '\000',
    "\134nfs4\134game\134screen.c",
    "\134nfs4\134game\134screen.c",
    "\134nfs4\134game\134screen.c",
    "AMF=%d %s(%d) ",
    "\134nfs4\134game\134screen.c",
    "\134nfs4\134game\134screen.c",
    "\134nfs4\134game\134screen.c",
    "AMF=%d %s(%d) Failed to set the video mode",
    "uda3",
    "uda4",
    "uda5",
    "dda1",
    "dda2",
    "dda5\000%s\134NfsHS_%02d.tga\000Sc32\000Sc64\000\134nfs4\134game\134sim."
        "c\000\134nfs4\134game\134sim.c\000\134nfs4\134game\134sim.c\000AMF=%d %s"
        "(%d) Timer problem-exiting!\012 Try launching game again. clock_realTime"
        ".time64Hz == %d\012\000<--- Paused the game.",
    "...",
    0.800000011920929,
    0.0015625000232830644,
    "\0004.1.0.0",
    0.1,
    0.2,
    0.22,
    0.6,
    0.75,
    0.9,
    0.11,
    0.185,
    0.09,
    0.02,
    0.3,
    0.32,
    0.025,
    "%d\000%d\000%s %s\000%d\000%d\000%d\000%d\000%d",
    -2.0,
    0.5,
    0.00390625,
    100.0,
    {256.0, 1.7590503949955177e+22, 57202.39453125, 4.1094709022634513e+27, 3.1723108111794384e+30, 4.961114692907438e+28, 4.9658389483369e+28, 2.7915291370590935e+20, 3.6966253488888674e-42},
    0.30000001192092896,
    0.75,
    120.0,
    '\000',
    {2.0, 2.51553310813126e+180, 9.16528958852289e+242, 5.73e-322},
    15.0,
    0.8999999761581421,
    0.5,
    0.05000000074505806,
    0.25,
    0.33329999446868896,
    1599.0,
    8.0,
    0.25,
    10.0,
    8.0,
    0.3333,
    {8.0},
    0.25,
    {8.0},
    0.3333,
    0.949999988079071,
    -1.0,
    0.0026041667442768812,
    65536.0,
    1.52587890625e-05,
    65536.0,
    1.52587890625e-05,
    65536.0,
    1.52587890625e-05,
    "4.1.0.0\000.bnk",
    "\000Track\000%sAudio\134%s\134%s%02d\000%sAudio\134%s\000\134%sCDes\000%"
        "sAudio\134%s\000\134%sMDes\000%s%s\134%s\000sp\000English\000German\000F"
        "rench\000Spanish\000Italian\000Swedish\000English\000pgnorm\000pgknoc"
        "\000pgbegt\000pgexpt\000pgcop\000pgcirc\000pgcirtor\000pgcirKO",
    -2.0,
    2.0,
    0.5,
    0.30000001192092896,
    0.5,
    0.30000001192092896,
    {0.5},
    4.0,
    150.0,
    0.5,
    {-0.5, 2.0, 0.5},
    -0.5,
    {6.2831854820251465},
    0.75,
    0.25,
    {20.0},
    6.0,
    -3.0,
    0.25,
    0.75,
    {0.009999999776482582},
    0.25,
    0.1,
    2.0,
    -1.0,
    2.235150098800659,
    0.020833333333333332,
    0.5,
    0.5,
    0.2,
    -0.1,
    0.5,
    {0.03125, 0.0, 1.625, 0.0, -1.625},
    {6.2831854820251465},
    {0.015625, 208406617220.56454, 4.498462468060689e+174, 8.987539309925928e-307, 5.442959112015e-310},
    {0.75, 1.7590503949955177e+22, 57202.39453125, 4.1094709022634513e+27, 3.1723108111794384e+30, 4.961114692907438e+28, 4.9658389483369e+28, 2.7915291370590935e+20, 3.6966253488888674e-42},
    0.5,
    "initrender - too many frame buffers specified\012",
    '\000',
    '\000',
    "showmad - no MAD chunks found\012",
    "emptying frame %d\012",
    0.5,
    0.10000000149011612,
    1.52587890625e-05,
    3.0,
    6.0,
    {64.0, 1.096332554448224e-52, 8.114974506351659e-308},
    3.5999999046325684,
    {2.236989974975586, 1.3074171520538198e+22, 6.016754316995332e-10, 3.0509326053147043e+21, 1.3147958496833036e+22},
    1.5625,
    "STREAM - invalid chunk file (chunk too large)\012",
    "STREAM - chunk received at abort tap\012",
    "STREAM - unable to open file '%s'\012",
    "STREAM - unable to initiate file open\012",
    "STREAM - unable to initiate file open\012",
    "STREAM - unable to initiate file close\012",
    "STREAM - unable to initiate file read\012",
    "STREAM_create - stream buffer too small\012",
    "STREAM_create - a minimum of two requests is required\012",
    "STREAM_create - too many requests\012",
    "STREAM_create - invalid number of filters\012",
    "STREAM_create - invalid number of taps\012",
    "STREAM_setfilter - invalid stream handle\012",
    "STREAM_setfilter - invalid filter number\012",
    "STREAM_setfilter - last filter must be null\012",
    "STREAM_setfilter - invalid tap number\012",
    "STREAM_setfilter - stream must be idle to set filter\012",
    "STREAM_destroy - invalid stream handle\012",
    "STREAM_setpriority - invalid stream handle\012",
    "STREAM_setgreedylevel - invalid stream handle\012",
    "STREAM_setgreedystate - invalid stream handle\012",
    "STREAM_taphandle - invalid stream handle\012",
    "STREAM_taphandle - invalid tap number\012",
    "STREAM_tapnum - invalid stream handle\012",
    "STREAM_queuefile - invalid stream handle\012",
    "STREAM_queuemem - invalid stream handle\012",
    "STREAM_cancelrequest - invalid stream handle\012",
    "STREAM_kill - invalid stream handle\012",
    "STREAM_get - invalid stream handle\012",
    "STREAM_release - invalid stream handle\012",
    "STREAM_release - chunk does not belong to specified stream\012",
    "STREAM_release - chunk has already been released\012",
    "STREAM_gettable - invalid stream handle\012",
    "STREAM_state - invalid stream handle\012",
    "STREAM_isendofstream - invalid stream handle\012",
    "STREAM_buffersize - invalid stream handle\012",
    "STREAM_bufferusage - invalid stream handle\012",
    "STREAM_taprequestid - invalid stream handle\012",
    "STREAM_requeststate - invalid stream handle\012\000NODRIVE_SURFACE\000PA"
        "VED_SURFACE\000GRAVEL_SURFACE\000GRASS_SURFACE\000LEAVES_SURFACE\000DIRT"
        "_SURFACE\000WATER_SURFACE\000WOOD_SURFACE\000ICE_SURFACE\000SNOW_SURFACE"
        "\000PAVED_SHLDR\000LEAVES_SHLDR\000WOOD_SHLDR\000DIRT_SHLDR\000SIMNULL_S"
        "URFACE\000SNOW_SHLDR\000Surface_Cobble\000Shldr_Cobble\000Surface_Stairs"
        "\000Shldr_Stairs\000Surface_Slabs\000Shldr_Slabs\000Surface_RRTrack\000S"
        "hldr_RRTrack\000B_pu\000bpuh\000but5\000cgl2\00032bi\000dda3\000uda1\000"
        "dda1\000uda2\000dda2\000weel\000badg\0004.1.0.0",
    {65536.0, 1.699196019444571e-07, 2.717490750129807e+23, 1.3072779796693773e+31, 4.00623527407884e-11, 1.0138638215322844e-38},
    65536.0,
    0.0031250000465661287,
    65536.0,
    65536.0,
    65536.0,
    65536.0,
    65536.0,
    65536.0,
    "kTextStartingIndex\000kTextSuspension\000kTextGoToDisconnect\000kTextPro"
        "dEnded\000kTextTractControl\000kTextDynamicStab\000kText178Limited\000kT"
        "extSecEst\000kTextScrollingCredits\000kTextPhotos\000kTextPauseCr\000kTe"
        "xtResume\000kTextCheatHeliCamera\000kTextSpudsAreGood\000kTextYourMonkey"
        "SmellsLikeAWombat\000kTextReady\000kTextCar2\000kTextDelay\000kTextLobby"
        "Points\000kTextTotalPoints\000kTextToParticipate\000kTextThisWillExit"
        "\000kTextIfYouAlready\000kTextSendChatOnly\000kTextSelectWhich\000kTextR"
        "emoveSelected\000kTextLimitEight\000kTextPleaseEnterPit\000kTextPleaseEn"
        "terPass\000kTextConnectingToEA\000kTextEnterAccount\000kTextMainLobby"
        "\000kTextLobbies\000kTextErrorTimeout\000kTextErrorInvalid\000kTextError"
        "NotAvail\000kTextErrorInUse\000kTextErrorDenied\000kTextErrorInvalidPass"
        "\000kTextErrorServorFull\000kTextErrorNotResponding\000kTextCreatingPers"
        "ona\000kTextCreatingPit\000kTextConnectingToServer\000kTextStartingGameS"
        "erver\000kTextCRFerrariEngine\000kTextCheatCodes\000kTextHelpCheatCodes"
        "\000kTextCheatDriveTraffic\000kTextCeatBonusCar\000kTextCheatPursuitCar"
        "\000kTextCheatAllBonusCar\000kTextCheatAllBonusTracks\000kTextCheatSuper"
        "Engine\000kTextCheatSuperTrany\000kTextCheatLowGravity\000kTextCheatSupe"
        "rAI\000kTextCheatFreeCar\000kTextCheatNoUp\000kTextCheatFirstUp\000kText"
        "CheatSecondUp\000kTextCheatThirdUp\000kTextCheatLotsOCash\000kTextCheatA"
        "llTiers\000kTextUpgradeTo\000kTextTheyGotAway\000kTextYouGotAway\000kTex"
        "tBase\000kTextSusp\000kTextAero\000kTextEngine\000kTextSetMoney\000kText"
        "MusicType\000kTextTierName\000kTextGameMode\000kTextRepairAllCost\000kTe"
        "xtBalance\000kTextUpgradeCost\000kTextSellPrice\000kTextKeyLookLeft\000k"
        "TextKeyLookRight\000kTextKeyRoadblock\000kTextHelpEARacingOnline\000kTex"
        "tAdd\000kTextAltEARacingOnline\000kTextRemove\000kTextSelect\000kTextBoo"
        "t\000kTextBootRacer\000kTextMultJoin\000kTextMultHost\000kTextPlayers"
        "\000kTextLobby\000kTextPit\000kTextPits\000kTextPersona\000kTextBuddy"
        "\000kTextLatency\000kTextOnLine\000kTextConnection\000kTextStatus\000kTe"
        "xtPing\000kTextRank\000kTextRating\000kTextSingleRacePoints\000kTextTour"
        "namentPoints\000kTextKnockoutPoints\000kTextAbandons\000kTextCreatePit"
        "\000kTextCreateRace\000kTextPersonaInfo\000kTextPersonaInformation\000kT"
        "extDeletePersona\000kTextSelectPersona\000kTextCreatenewpersona\000kText"
        "AvailableRaces\000kTextAvailablePits\000kTextHostRace\000kTextHostNewRac"
        "e\000kTextObserver\000kTextMultEnter\000kTextEnterPit\000kTextEnterRace"
        "\000kTextWhisper\000kTextAddBuddy\000kTextRemoveBuddy\000kTextAddtoBuddy"
        "List\000kTextMute\000kTextMultChat\000kTextTeam\000kTextOptional\000kTex"
        "tPassword\000kTextPitName\000kTextPitSettings\000kTextRaceSettings\000kT"
        "extRaceOptions\000kTextRacerOptions\000kTextPlayerOptions\000kTextPlayer"
        "List\000kTextRacers\000kTextRacerList\000kTextBuddies\000kTextBuddyList"
        "\000kTextContacts\000kTextContactList\000kTextteam\000kTextteamList\000k"
        "TextLobbyList\000kTextRoomList\000kTextJoinraceasaspectator\000kTextSpec"
        "tate\000kTextSpectators\000kTextSpectatorList\000kTextObserve\000kTextOb"
        "servers\000kTextObserverList\000kTextList\000kTextRaceNet\000kTextEARaci"
        "ng\000kTextRacing\000kTextRememberPassword\000kTextRemembermyPassword"
        "\000kTextSavemyPassword\000kTextLogon\000kTextLogin\000kTextCreateAccoun"
        "t\000kTextVerificationNumber\000kTextStandings\000kTextSelectOrCreatePro"
        "file\000kTextTrackAndType\000kTextTracksAndType\000kTextPleaseWait\000kT"
        "extHelpTrack\000kTextHelpAccount\000kTextHelpRacingOnline\000kTextHelpNe"
        "tworkIPX\000kTextHelpNetworkTCP\000kTextHelpModem\000kTextHelpSerial\000"
        "kTextHelpCreate\000kTextHelpLogOn\000kTextHelpVerify\000kTextHelpJoin"
        "\000kTextHelpHost\000kTextHelpObserve\000kTextHelpJoinRace\000kTextHelpR"
        "aceOptions\000kTextHelpreject\000kTextHelpMute\000kTextHelpChat\000kText"
        "HelpWhisper\000kTextHelpReady\000kTextHelpRace\000kTextHelpSlideout\000k"
        "TextHelpCarRepair\000kTextHelpUpgradeCar\000kTextHelpShowcase\000kTextHe"
        "lpRepairBody\000kTextHelpRepairEngine\000kTextHelpRepairSuspension\000kT"
        "extHelpRepairSteering\000kTextHelpRepairGauges\000kTextHelpUpgradeGauges"
        "\000kTextHelpAssistBraking\000kTextHelpAssistCollision\000kTextHelpAssis"
        "tTraction\000kTextHelpAssistPursuit\000kTextHelpShowroom\000kTextHelpKOD"
        "ifficulty\000kTextHelpTournDifficulty\000kTextHelpOptions\000kTextHelpCi"
        "rcuitIcon\000kTextHelpGarage\000kTextHelpTournament\000kTextHelpKnockout"
        "\000kTextHelpLoad\000kTextHelpCareerPlay\000kTextHelpConnectPlayers\000k"
        "TextHelpHotPursuit\000kTextHelpClassic\000kTextHelpGetAway\000kTextHelpT"
        "imeTrap\000kTextCDAudioNA\000kTextEnterGameDisk\000kTextSelectMusicType"
        "\000kTextGameCDNotFound\000kTextAudioCDNotFound\000kTextEnterAudioCD\000"
        "kTextEnterGameCD\000kTextNotAudioCD\000kTextNotGameCD\000kTextCancelGame"
        "CD\000kTextCancelAudioCD\000kTextCantUpgradeDamagedCars\000kTextToLevel1"
        "\000kTextToLevel2\000kTextToLevel3\000kTextPressEscToDisconnect\000kText"
        "TotalPurse\000kMenuHARDKEYSToggleMa001\000kTextABonusCarAwarded\000kText"
        "BonusCarsAwarded\000kTextYouveUnlockedABonusTier\000kTextYouveCompletedT"
        "heTier\000kTextYouveCompletedTheCircuit\000kTextMoveOnToNextTier\000kTex"
        "tMoveOnToNextCircuit\000kTextMustPurchaseCar\000kTextCarPurchaseCost\000"
        "kTextPressAnykey\000kTextYouveOpenedArcadeTrack\000kTextPurchaseYourInit"
        "ialCar\000kTextAccount\000kTextEnterCareer\000kTextPlayerName\000kTextPr"
        "eset4\000kTextPreset3\000kTextPreset2\000kTextPreset1\000kTextDamageDisp"
        "lay\000kTextMapFullScrNonRot\000kTextMapFullScrRot\000kTextMapWinNonRot"
        "\000kTextMapWinRot\000kTextLargeDials\000kTextPreset\000kTextDamageText"
        "\000kTextDamageBars\000kTextDamageIcons\000kTextQuitNFS3\000kTextForfeit"
        "Tourn\000kTextForfeitKnockout\000kTextMapBrakeToReverse\000kTextKeyBrake"
        "Reverse\000kTextPositionUC\000kTextTicketsUC\000kTextCenter\000kTextRigh"
        "tfront\000kTextLeftfront\000kTextRightrear\000kTextLeftrear\000kTextAudi"
        "oTest\000kTextPressToContinue\000kTextSteering\000kTextBody\000kTextDama"
        "geUC\000kTextTrippleBuffer\000kTextLensFlare\000kTextForfietRace\000kTex"
        "tBlockRoad\000kTextPursuitABonusTrackAwarded\000kTextPursuitBonusTracksA"
        "warded\000kTextActivateCopScanner\000kTextLocationGermany\000kTextLocati"
        "onScotland\000kTextLocationFrance\000kTextLocationEngland\000kTextLocati"
        "onUSA\000kTextLocationCanada\000kTextLocationItaly\000kTextLocationSpain"
        "\000kTextTrack1\000kTextTrack2\000kTextTrack3\000kTextTrack4\000kTextTra"
        "ck5\000kTextTrack6\000kTextTrack7\000kTextTrack8\000kTextTrack9\000kText"
        "Track10\000kTextTrack11\000kTextTrack12\000kTextTrack13\000kTextTrack14"
        "\000kTextTrack15\000kTextTrack16\000kTextTrack17\000kTextTrack18\000kTex"
        "tTrack19\000kTextAmateur\000kTextChampion\000kTextLame\000kTextStopPrese"
        "ntation\000kTextStartPresentation\000kTextLap\000kTextTime\000kTextTourn"
        "Rookie\000kTextTournNFS\000kTextKnockoutRookie\000kTextKnockoutNFS\000kT"
        "extPursuitRookie\000kTextPursuitNFS\000kTextRookie\000kTextNFS\000kTextW"
        "ins\000kTextTournPro\000kTextKnockoutPro\000kTextPursuitPro\000kTextPro"
        "\000kTextStatsSummary\000kTextPresentation\000kTextPurchase\000kTextUpgr"
        "adeLevel\000kTextUpgrade1Susp\000kTextUpgrade2Aero\000kTextUpgrade3Engin"
        "e\000kTextUpgrade1Desc\000kTextUpgrade2Desc\000kTextUpgrade3Desc\000kTex"
        "tUpgradeCompleted\000kTextUpgradeNotAvailable\000kTextUpgradeAvailable"
        "\000kTextUpgradeHelp\000kTextCostToFullyRepair\000kTextRepairCost\000kTe"
        "xtMakeModel\000kTextRepairSteeringHelp\000kTextRepairSuspHelp\000kTextRe"
        "pairEngineHelp\000kTextRepairBodyHelp\000kTextRepairHelp\000kTextMaxPerf"
        "ormHelp\000kTextPerformanceRating\000kTextTotalSpentOnRepairs\000kTextPu"
        "rchaseConfirm\000kTextPurchasePrice\000kTextCarExpenses\000kTextSellCarI"
        "nUse\000kTextSellConfirm\000kTextSellDenial\000kTextSellHelp\000kTextSel"
        "l\000kTextSplitArcade\000kTextSingleArcade\000kTextCRTooManyPersonas\000"
        "kTextOverall\000kTextArcade\000kTextCREligible\000kTextCDPressEscape\000"
        "kTextForfeitPrompt\000kTextForfeitHint\000kTextEmptyPlayerList\000kTextP"
        "layerAlreadyExists\000kTextPinkSlipPurse\000kTextCircuitStandings\000kTe"
        "xtRaceType\000kTextCircuitInfo\000kTextTierDescription\000kTextCircuitDe"
        "scription\000kTextStopVideo\000kTextStartVideo\000kTextStartPosition\000"
        "kTextStatusGold\000kTextStatusSilver\000kTextStatusBronze\000kTextStatus"
        "NoTrophy\000kTextStatusNeverRaced\000kTextStatusNeverEntered\000kTextSta"
        "tusNextRace\000kTextStatusFinishes\000kTextStatusTotalEarnings\000kTextS"
        "tatusMostRecent\000kTextStatusBestFinish\000kTextStatusRacedCount\000kTe"
        "xtStatusRacesRemaining\000kTextAwardTheCarsResaleValue\000kTextAwardTheC"
        "arHasDamage\000kTextAwardTheCarHasUpgrades\000kTextAwardWonFemaleCar\000"
        "kTextAwardWonMaleCar\000kTextAwardLostCar\000kTextAwardPlacedUnlocked"
        "\000kTextAwardPlaced\000kTextAwardTierCompleted\000kTextAwardCircuitPlac"
        "eAndEarned\000kTextAwardTierTrophyAndEarned\000kTextAwardTierCompletedNo"
        "Trophy\000kTextAwardExceeded\000kTextAwardNotImproved\000kTextAwardEarni"
        "ngs\000kTextHighStakes\000kTextCannotRiskOnlyCar\000kTextCircuitAlreadyI"
        "nProgress\000kTextNoCarsEligibleSuggestion\000kTextNoCarsEligible\000kTe"
        "xtPleaseSelectAnotherCar\000kTextCarDoesNotMeetReq\000kTextConfirmUpgrad"
        "e\000kTextInsufficientFundsForUpgrade\000kTextInsufficientFundsForCar"
        "\000kTextEnterCircuitConfirm\000kTextInsufficientFunds\000kTextBankroll"
        "\000kTextFinish\000kTextTrack\000kTextEntry\000kTextClickCircuitPrompt"
        "\000kTextTrophyRoom\000kTextCareerPlay\000kTextInProgress\000kTextBetwee"
        "nCircuits\000kTextCircuit\000kTextTrackList\000kTextTrackOnly\000kTextFo"
        "g\000kTextUpgrade\000kTextDamage\000kTextVisualOnly\000kTextPhysicsOnly"
        "\000kTextConvertible\000kTextTopUp\000kTextTopDown\000kTextSelectTier"
        "\000kTextTier\000kTextShowroom\000kTextRace\000kTextContinueCircuit\000k"
        "TextEnterCircuit\000kTextCircuitNo1\000kTextCircuitNo2\000kTextCircuitNo"
        "3\000kTextCircuitNo4\000kTextCircuitNo5\000kTextGold\000kTextSilver\000k"
        "TextBronze\000kTextCarRepair\000kTextEngineDamage\000kTextSupensionDamag"
        "e\000kTextBodyDamage\000kTextSteeringDamage\000kTextRepairEngineDamage"
        "\000kTextRepairSuspensionDamage\000kTextRepairBodyDamage\000kTextRepairS"
        "teeringDamage\000kTextRepairAllDamage\000kTextAccelerationDegradation"
        "\000kTextTractionLoss\000kTextTopSpeedLoss\000kTextSteeringImpairment"
        "\000kTextCircuitRacing\000kTextQuitCircuitRacing\000kTextCRPlayerList"
        "\000kTextCRInProgress\000kTextCREligibleTiers\000kTextCRTrophys\000kText"
        "CRGarage\000kTextCRBusyLoadingPlayer\000kTextCRBusyCreatingPlayer\000kTe"
        "xtCRInvalidNamePrompt\000kTextCRRenamePlayer\000kTextCRCreatePlayer\000k"
        "TextCRDeletePlayerConfirm\000kTextCRDeletePlayer\000kTextCRLoadPlayer"
        "\000kTextCRBeginTier\000kTextCRForfeitTier\000kTextCRForfeit\000kTextCRM"
        "oney\000kTextCRPlayerID\000kTextCRTierID\000kTextCRCircuitID\000kTextCRC"
        "urrentCircuit\000kTextCRNextRace\000kTextCRPoints\000kTextCRCircuitCount"
        "\000kTextCRPurse\000kTextCRUnderClassBonus\000kTextCRLowDamageBonus\000k"
        "TextCREntranceFee\000kTextCRNumberOfRaces\000kTextCROpponents\000kTextCR"
        "Restrictions\000kTextCRClass\000kTextCRClassAndUnder\000kTextCROpen\000k"
        "TextCRModel\000kTextCRManufacturer\000kTextCROpenModel\000kTextCRLoaner"
        "\000kTextSkillLevel\000kTextCar\000kTextEasySP\000kTextHardSP\000kTextLa"
        "ps\000kTextLapsSwLC\000kTextMiles\000kTextBeginnerTrack\000kTextIntermed"
        "iateTrack\000kTextExpertTrack\000kTextBonusTrack\000kTextEnterDomain\000"
        "kTextEscToCancel\000kTextConnecting\000kTextSynchronizingFE\000kTextAskG"
        "ame\000kTextAskPhoneNumber\000kTextTCPConnect\000kTextSerialConnect\000k"
        "TextModemConnect\000kTextModemType\000kTextComPort\000kTextHost\000kText"
        "PhoneNumber\000kTextJoin\000kTextConnect\000kTextDial\000kTextAnswer\000"
        "kTextPeerToPeer\000kTextClientServer\000kTextPositionalUpdate\000kTextCo"
        "ntrollerUpdate\000kTextPeerToPeerHelp\000kTextClientServerHelp\000kTextP"
        "ositionalUpdateHelp\000kTextControllerUpdateHelp\000kTextChat\000kTextCo"
        "lor\000kTextTrans\000kTextReadyToRace\000kTextEmpty\000kTextTotalTime"
        "\000kTextTopSpeed\000kTextRaceResults\000kTextCustomSP\000kTextAI\000kTe"
        "xtSimulation1\000kTextArcade1\000kTextWild\000kTextFirst1French\000kText"
        "First1\000kTextSecond1\000kTextThird1\000kTextFourth1\000kTextFifth1\000"
        "kTextSixth1\000kTextSeventh1\000kTextEigth1\000kTextNinth1\000kTextTenth"
        "1\000kTextEleventh1\000kTextTwelfth1\000kTextOverwrite\000kTextSaveKnock"
        "outAs\000kTextSaveTournamentAs\000kTextSaveGhostAs\000kTextSaveReplayAs"
        "\000kTextLoadFailed\000kTextFileSaved\000kTextSaveFailed\000kTextCenter2"
        "\000kTextEnterKey\000kTextKeyLeft\000kTextKeyRight\000kTextKeyGas\000kTe"
        "xtKeyBrake\000kTextKeyHandBrake\000kTextKeyShiftUp\000kTextKeyShiftDown"
        "\000kTextKeyCamera\000kTextKeyLookBehind\000kTextKeyHorn\000kTextKeyLigh"
        "ts\000kTextKeyReset\000kTextUnderscores\000kTextKeyboard\000kTextJoystic"
        "k\000kTextButton\000kTextPov\000kTextAxis\000kTextSpace\000kTextEnter"
        "\000kTextInsert\000kTextDelete\000kTextHome\000kTextEnd\000kTextPgup\000"
        "kTextPgdown\000kTextUp\000kTextDown\000kTextLeft\000kTextRight\000kTextB"
        "ackspace\000kTextTab\000kTextRaceSummary\000kTextRaceSummaryShort\000kTe"
        "xtTrackRecords\000kTextConfig1\000kTextConfig2\000kTextConfig3\000kTextC"
        "onfig4\000kTextConfig5\000kTextSplit1\000kTextSplit2\000kTextSplit3\000k"
        "TextSplit4\000kTextSplit5\000kTextDigital\000kTextAnalog\000kTextImperia"
        "lDigital\000kTextImperialAnalog\000kTextMetricDigital\000kTextMetricAnal"
        "og\000kTextMagnifiedAnalog\000kTextMapNonrotating\000kTextMapRotating"
        "\000kText1x\000kText2x\000kText3x\000kText4x\000kTextAggressive\000kText"
        "TimeTrial0\000kTextHeadToHead2\000kTextTwo\000kTextThree\000kTextFour"
        "\000kTextFive\000kTextSix\000kTextFull10\000kTextInCar\000kTextBumperCam"
        "\000kTextHeliCam2\000kTextRoofCam\000kTextStaticHeliCam2\000kTextStaticR"
        "oofCam\000kText16\000kText8\000kTextStereo\000kTextMono\000kTextDolby"
        "\000kTextD3DEAX\000kTextGameMusic\000kTextAudioCD\000kTextCDTrack1\000kT"
        "extCDTrack2\000kTextCDTrack3\000kTextCDTrack4\000kTextCDTrack5\000kTextC"
        "DTrack6\000kTextCDTrack7\000kTextCDTrack8\000kTextCDTrack9\000kTextCDTra"
        "ck10\000kTextCDTrack11\000kTextCDTrack12\000kTextCDTrack13\000kTextCDTra"
        "ck14\000kTextCDTrack15\000kTextCDTrack16\000kTextCDTrack17\000kTextCDTra"
        "ck18\000kTextCDTrack19\000kTextCDTrack20\000kTextCDTrack21\000kTextCDTra"
        "ck22\000kTextCDTrack23\000kTextCDTrack24\000kTextCircTrack1\000kTextCirc"
        "Track2\000kTextCircTrack3\000kTextCircTrack4\000kTextCircTrack5\000kText"
        "CircTrack6\000kTextCircTrack7\000kTextCircTrack8\000kTextRandomTrack\000"
        "kTextEntireDisk\000kTextStandard\000kTextOptimal\000kTextTune0\000kTextT"
        "une1\000kTextTune2\000kTextTune3\000kTextTune4\000kTextTune5\000kTextTun"
        "e6\000kTextTune7\000kTextTune8\000kTextTune9\000kTextTune10\000kTextTune"
        "11\000kTextTune12\000kTextTune13\000kTextTune14\000kTextTune15\000kTextT"
        "une16\000kTextTune17\000kTextTune18\000kTextTuneTaiwan1\000kTextTuneTaiw"
        "an2\000kTextTuneTaiwan3\000kTextTuneTaiwan4\000kTextTuneKorea1\000kTextT"
        "uneKorea2\000kTextTuneKorea3\000kTextTuneKorea4\000kTextTuneOz1\000kText"
        "TuneOz2\000kTextTuneOz3\000kTextTuneOz4\000kTextRandom\000kTextNormal"
        "\000kTextBackwards\000kTextMirrored\000kTextForward\000kTextBackward\000"
        "kTextClose\000kTextMedium1\000kTextFar\000kTextFull\000kTextLow1\000kTex"
        "tMedium2\000kTextHigh1\000kTextTBD\000kTextNoGames\000kTextClassA\000kTe"
        "xtClassB\000kTextClassC\000kTextClassD\000kTextNone\000kTextFailedConnec"
        "t\000kTextName\000kTextYes\000kTextNo\000kTextCancel\000kTextEnterName2"
        "\000kTextPlayer\000kTextPlayerOne\000kTextPlayerTwo\000kTextSpace1\000kT"
        "extSpace2\000kTextPRHFatalCrashHistory\000kTextPRHBestLapHistory\000kTex"
        "tPRHTotalTimeHistory\000kTextPRHTopSpeedHistory\000kTextPRHFatalCrash"
        "\000kTextPRHBestLap\000kTextPRHTotalTime\000kTextPRHTopSpeed\000kTextSin"
        "gleRace\000kTextTournament\000kTextKnockout\000kTextPursuit\000kTextTest"
        "Drive\000kTextTopCop\000kTextNormal4\000kTextExtended8\000kTextQuick2"
        "\000kTextAutomatic\000kTextManual\000kTextPlace\000kTextOn\000kTextOff"
        "\000kTextCollisionOn\000kTextCollisionOff\000kTextWideOn\000kTextWideOff"
        "\000kTextRecordLapTime\000kTextAborted\000kTextEliminated\000kTextNA\000"
        "kTextTournamentStandings\000kTextScore\000kTextTotalScore\000kTextContin"
        "ueRace\000kTextRaceAgain\000kTextUnlimited\000kTextExitGame\000kTextBust"
        "ed\000kTextPursuitSummary\000kTextPursuitSummaryShort\000kTextBusts\000k"
        "TextAskName\000kTextOk\000kTextDefaultName1\000kTextDefaultName2\000kTex"
        "tQuitRace\000kTextQuitReplay\000kTextDisconnect\000kTextPlayerCar\000kTe"
        "xtPlayer2Car\000kTextPause\000kTextMainMenu\000kTextCarTuning\000kTextCa"
        "rTuneDlg1\000kTextCarTuneDlg1b\000kTextCarTuneDlg2\000kTextCarTuneDlg2b"
        "\000kTextCarTuneDlg3\000kTextCarTuneDlg4\000kTextCarTuneDlg5\000kTextCar"
        "TuneDlg5b\000kTextSelectRaceType\000kTextProjected\000kTextVertex\000kTe"
        "xtWide\000kTextNarrow\000kTextConnectionLost\000kTextSyncronizing\000kTe"
        "xtNumber1\000kTextNumber2\000kTextNumber3\000kTextNumber4\000kTextNumber"
        "5\000kTextNumber6\000kTextNumber7\000kTextNumber8\000kTextNumber9\000kTe"
        "xtFunction1\000kTextFunction2\000kTextFunction3\000kTextFunction4\000kTe"
        "xtFunction5\000kTextFunction6\000kTextFunction7\000kTextFunction8\000kTe"
        "xtFunction9\000kTextFunction10\000kTextAudSpeech1\000kTextAudSpeech2\000"
        "kTextAudSpeech3\000kTextAudSpeech4\000kTextAudSpeech5\000kTextAudSpeech6"
        "\000kTextAudSpeech7\000kTextAudSpeech8\000kTextAudSpeech9\000kTextAudSpe"
        "ech10\000kTextAudSpeech11\000kTextAudSpeech12\000kTextAudSpeech13\000kTe"
        "xtAudSpeech14\000kTextAudSpeech15\000kTextAudSpeech16\000kTextAudSpeech1"
        "7\000kTextAudSpeech18\000kTextAudSpeech19\000kTextAudSpeech20\000kTextAu"
        "dSpeech21\000kTextAudSpeech22\000kTextAudSpeech23\000kTextLoadReplay\000"
        "kTextLoadGhost\000kTextLoadTournament\000kTextLoadKnockout\000kTextLastR"
        "eplay\000kTextDeleteFile\000kTextDeleteTrackRec\000kTextSkill\000kTextHu"
        "dArrested\000kTextHudFinished\000kTextHudOneTicket\000kTextHudTickets"
        "\000kTextHudOneCredit\000kTextHudCredits\000kTextHudGO\000kTextHudWrongW"
        "ay\000kTextHudBestLanePct\000kTextHudOneConeHit\000kTextHudConesHit\000k"
        "TextHudLaps\000kTextHudMph\000kTextHudKph\000kTextHudGears6\000kTextHudG"
        "ears5\000kTextHudN\000kTextHudR\000kTextHudRpm\000kTextHudTimes1000\000k"
        "TextHudOver\000kTextStatus2\000kTextGen1\000kTextGen2\000kTextGen3\000kT"
        "extGen4\000kTextGen5\000kTextGen6\000kTextGen7\000kTextGen8\000kTextPerf"
        "1\000kTextPerf2\000kTextPerf3\000kTextPerf4\000kTextPerf5\000kTextPerf6"
        "\000kTextPerf7\000kTextMech1\000kTextMech2\000kTextMech3\000kTextMech4"
        "\000kTextMech5\000kTextMech6\000kTextMech7\000kTextMech8\000Aceleraci"
        "\363n\000Acceleration\000kTextCompAccel\000kTextCompTopSpeed\000kTextCom"
        "pHandling\000kTextCompBraking\000kTextCompAll\000kTextCompH2H\000kTextCo"
        "mpClassA\000kTextCompClassB\000kTextCompClassC\000kTextCompClassD\000kTe"
        "xtKnockoutLevelHelp\000kTextTournLevelHelp\000kTextSingleRaceHelp\000kTe"
        "xtTournamentHelp\000kTextKnockoutHelp\000kTextPursuitHelp\000kTextCancel"
        "RaceTypeHelp\000kTextAssisted\000kTextTickets\000kTextMetQuota\000kTextQ"
        "uotaTime\000kTextAssOn\000kTextAssOff\000kTextPerformance\000kTextSortBy"
        "\000kTextBack\000kTextBackDots\000kTextAdvanced\000kTextRacerHud\000kTex"
        "tCopHud\000kTextHudOff\000kTextP1RacerHud\000kTextP1CopHud\000kTextP1Hud"
        "Off\000kTextP2RacerHud\000kTextP2CopHud\000kTextP2HudOff\000kTextHudTick"
        "eted\000kTextHudBusted\000kTextNumber0\000kTextGameSetup\000kTextPlayer1"
        "Car\000kTextResetToDefault\000kTextQuit\000kTextToPost\000kTextToMain"
        "\000kTextReplay\000kTextToSystem\000kTextToGameSetup\000kTextPursuitLamb"
        "Awarded\000kTextPursuitElNinoAwarded\000kTextPaused\000kTextStartRace"
        "\000kTextKeySpikeStrip\000kTextHudDisplay\000kTextHudDisplayCas\000kText"
        "NoNetConnection\000kTextConfirmWeb1\000kTextConfirmWeb2\000kTextUnableTo"
        "Launch\000kTextLimitToA\000kTextLimitToB\000kTextLimitToC\000kTextLimitT"
        "oD\000kTextLimitToNone\000kTextBadData\000kTextCrName\000kTextCrBirthpla"
        "ce\000kTextCrBirthdate\000kTextCrDrivingStyle\000kTextCrVehicle\000kText"
        "CouldNotSaveReplay\000kTextDownloadableCarsNotInstalled\000kTextMenuTune"
        "0\000kTextMenuTune1\000kTextMenuTune2\000kTextMenuTune3\000kTextMenuTune"
        "4\000kTextMenuTune5\000kTextMenuTune6\000kTextMenuTune7\000kTextMenuTune"
        "8\000kTextMenuTune9\000kTextMenuTune10\000kTextDupRemoved\000kTextQuitQu"
        "itTo\000kTextQuitRaceResults\000kTextQuitMainMenu\000kTextQuitWindows"
        "\000kTextQuitGameSetup\000kTextLoading\000kTextProgrammers\000kTextArtis"
        "ts\000kTextBonusPursuit\000kTextBonus\000kTextOthers\000kTextSwitchAudio"
        "Mode\000kTextMore\000kTextZoom\000kTextResetCurCar\000kTextRestart\000kT"
        "extClassRestrict\000kTextClassRestrictSelect\000kTextOpponentCar\000kTex"
        "tSelectOpponentCar\000kTextSystem\000kTextCtrlMsg1\000kTextCtrlMsg2\000k"
        "TextCtrlMsg3\000kTextConfirmOnline1\000kTextConfirmOnline2\000kTextHelpE"
        "ngine\000kTextHelpBrake\000kTextHelpSteering\000kTextHelpGearRatio\000kT"
        "extHelpSuspension\000kTextHelpAero\000kTextHelpTires\000kMenuMAKECSVSetu"
        "p001\000kMenuMAKECSVPostGame001\000kMenuMAKECSVPause001\000kMenuSETUPOne"
        "playe001\000kMenuSETUPOnePlaye001\000kMenuSETUPGameSetu001\000kMenuSETUP"
        "Twoplaye001\000kMenuSETUPTwoPlaye001\000kMenuSETUPConnectt002\000kMenuSE"
        "TUPConnectP001\000kMenuSETUPLoadsave001\000kMenuSETUPLoad001\000kMenuSET"
        "UPNFSWebsi001\000kMenuSETUPExitGame001\000kMenuSETUPGAMESETU001\000kMenu"
        "POSTGAMEPostGame001\000kMenuPOSTGAMESingleRa001\000kMenuPOSTGAMEHotPursu"
        "001\000kMenuPOSTGAMERaceAgai001\000kMenuPOSTGAMEOptions001\000kMenuPOSTG"
        "AMEExitGame001\000kMenuPOSTGAMEMore001\000kMenuPOSTGAMEselect001\000kMen"
        "uPOSTGAMESaveRepl001\000kMenuPOSTGAMESaveGhos001\000kMenuPOSTGAMEViewRep"
        "l001\000kMenuPOSTGAMESaveTour001\000kMenuPOSTGAMESaveKnoc001\000kMenuPOS"
        "TGAMEracesumm001\000kMenuPOSTGAMECar001\000kMenuPOSTGAMEmphaccel001\000k"
        "MenuPOSTGAMEmphaccel002\000kMenuPOSTGAMEmiletime001\000kMenuPOSTGAMEmile"
        "time002\000kMenuPOSTGAMECar002\000kMenuPOSTGAMEkmhaccel001\000kMenuPOSTG"
        "AMEkmhaccel002\000kMenuPOSTGAMEmetertim001\000kMenuPOSTGAMEmetertim002"
        "\000kMenuPAUSEContinue002\000kMenuPAUSERestart001\000kMenuPAUSEQuit001"
        "\000kMenuPAUSEAudio001\000kMenuPAUSEControls001\000kMenuPAUSECameras001"
        "\000kMenuPAUSEGraphics001\000kMenuPAUSEPlayerHU001\000kMenuPAUSEPlayerHU"
        "002\000kMenuPAUSEHeadsUpD001\000kMenuPAUSEAITuner001\000kMenuMAINMainMen"
        "u001\000kMenuMAINType001\000kMenuMAINselectga001\000kMenuMAINPlayerCa001"
        "\000kMenuMAINselectca001\000kMenuMAINLocation001\000kMenuMAINselectlo001"
        "\000kMenuMAINOpponent002\000kMenuMAINselectop001\000kMenuMAINDrivingA001"
        "\000kMenuMAINPlayerNa001\000kMenuMAINPlayer001\000kMenuMAINRACE001\000kM"
        "enuMAINOptions001\000kMenuMAINExitGame001\000kMenuMAINMainMenu002\000kMe"
        "nuMAINONEPLAYE001\000kMenuMAINHotPursu001\000kMenuMAINSPLTMainMenu001"
        "\000kMenuMAINSPLTType001\000kMenuMAINSPLTselectga001\000kMenuMAINSPLTPla"
        "yerCa001\000kMenuMAINSPLTselectca001\000kMenuMAINSPLTPlayerCa002\000kMen"
        "uMAINSPLTselectca002\000kMenuMAINSPLTLocation001\000kMenuMAINSPLTselectl"
        "o001\000kMenuMAINSPLTOpponent002\000kMenuMAINSPLTselectop001\000kMenuMAI"
        "NSPLTDrivingA001\000kMenuMAINSPLTPlayerNa001\000kMenuMAINSPLTPlayer001"
        "\000kMenuMAINSPLTPlayerNa002\000kMenuMAINSPLT001\000kMenuMAINSPLTRACE001"
        "\000kMenuMAINSPLTOptions001\000kMenuMAINSPLTExitGame001\000kMenuMAINSPLT"
        "MAINMENU001\000kMenuMAINSPLTTWOPLAYE001\000kMenuMAINSPLTHotPursu001\000k"
        "MenuCONNECTConnectt001\000kMenuCONNECTRaceNet001\000kMenuCONNECTConnectt"
        "002\000kMenuCONNECTNetworkI001\000kMenuCONNECTConnectt003\000kMenuCONNEC"
        "TNetworkT001\000kMenuCONNECTConnectt004\000kMenuCONNECTModem001\000kMenu"
        "CONNECTConnectt005\000kMenuCONNECTSerial001\000kMenuCONNECTCONNECTP001"
        "\000kMenuLOADSAVEReplays001\000kMenuLOADSAVEGhosts001\000kMenuLOADSAVEKn"
        "ockout001\000kMenuLOADSAVETourname001\000kMenuLOADSAVELOAD001\000kMenuLO"
        "ADSAVECancel001\000kMenuLOADSAVELoadRepl001\000kMenuLOADSAVEempty001\000"
        "kMenuLOADSAVELOAD002\000kMenuLOADSAVEDelete001\000kMenuLOADSAVEExitGame0"
        "01\000kMenuOPTIONSAudio001\000kMenuOPTIONSControll001\000kMenuOPTIONSCam"
        "eras001\000kMenuOPTIONSGraphics001\000kMenuOPTIONSHeadsUpD001\000kMenuOP"
        "TIONSLoad001\000kMenuOPTIONSRACE001\000kMenuOPTIONSCredits001\000kMenuOP"
        "TIONSExitGame001\000kMenuOPTIONSOPTIONS001\000kMenuPSAUDIODone001\000kMe"
        "nuPSAUDIOCancel001\000kMenuPSAUDIORacingMu001\000kMenuPSAUDIOSoundEff001"
        "\000kMenuPSAUDIOEngineVo001\000kMenuPSAUDIOSpeechVo001\000kMenuPSAUDIOAu"
        "dio001\000kMenuPSCNTL1Done001\000kMenuPSCNTL1Cancel001\000kMenuPSCNTL1De"
        "adZone001\000kMenuPSCNTL1ForceFee001\000kMenuPSCNTL1Controll001\000kMenu"
        "PSCAMERACamera001\000kMenuPSCAMERACamera002\000kMenuPSCAMERACamera003"
        "\000kMenuPSCAMERACamera004\000kMenuPSCAMERACameras001\000kMenuPSCAMERADo"
        "ne001\000kMenuPSCAMERACancel001\000kMenuPSGRAPHWideScre001\000kMenuPSGRA"
        "PHCarChrom001\000kMenuPSGRAPHCarShadi001\000kMenuPSGRAPHCarDetai001\000k"
        "MenuPSGRAPHSpecialE001\000kMenuPSGRAPHHorizon001\000kMenuPSGRAPHViewDist"
        "001\000kMenuPSGRAPHZBuffer001\000kMenuPSGRAPHAlphaInt001\000kMenuPSGRAPH"
        "ViewAngl001\000kMenuPSGRAPHHeadligh001\000kMenuPSGRAPHPerspect001\000kMe"
        "nuPSGRAPHDone001\000kMenuPSGRAPHCancel001\000kMenuPSGRAPHGraphics001\000"
        "kMenuPSHUD1PMapScale001\000kMenuPSHUD1PPosition001\000kMenuPSHUD1PPlayer"
        "He001\000kMenuPSHUD1PDone001\000kMenuPSHUD1PCancel001\000kMenuPSHUD1PSpe"
        "edome001\000kMenuPSHUD1PTachomet001\000kMenuPSHUD1PMap001\000kMenuPSHUD1"
        "PSplitTim001\000kMenuPSHUD1POpponent001\000kMenuPSHUD1POpponent002\000kM"
        "enuPSHUD2PMapScale001\000kMenuPSHUD2PPosition001\000kMenuPSHUD2PPlayerHe"
        "001\000kMenuPSHUD2PDone001\000kMenuPSHUD2PCancel001\000kMenuPSHUD2PSpeed"
        "ome001\000kMenuPSHUD2PTachomet001\000kMenuPSHUD2PMap001\000kMenuPSHUD2PS"
        "plitTim001\000kMenuPSHUD2POpponent001\000kMenuPSHUD2POpponent002\000kMen"
        "uPSHUDMapScale001\000kMenuPSHUDPosition002\000kMenuPSHUDDone001\000kMenu"
        "PSHUDCancel001\000kMenuPSHUDHeadsUpD001\000kMenuPSHUDSpeedome001\000kMen"
        "uPSHUDTachomet001\000kMenuPSHUDMap001\000kMenuPSHUDSplitTim001\000kMenuP"
        "SHUDOpponent001\000kMenuPSHUDOpponent002\000kMenuPSHUDRearView001\000kMe"
        "nuCEDMAINCAREDITO001\000kMenuCEDMAINGeometry001\000kMenuCEDMAINGearboxD0"
        "01\000kMenuCEDMAINEngineDB001\000kMenuCEDMAINBrakesDB001\000kMenuCEDMAIN"
        "TiresDBG001\000kMenuCEDMAINSuspensi001\000kMenuCEDMAINHandling001\000kMe"
        "nuCEDMAINBack001\000kMenuAITUNERAISKILL001\000kMenuAITUNERAISTYLE001\000"
        "kMenuAITUNERAIATTITU001\000kMenuAITUNERfmstr001\000kMenuAITUNERftrk001"
        "\000kMenuAITUNERftrkNORM001\000kMenuAITUNERAIF004\000kMenuAITUNERAIF005"
        "\000kMenuAITUNERAIF006\000kMenuAITUNERAIF007\000kMenuAITUNERAIF008\000kM"
        "enuAITUNERfgluedis001\000kMenuAITUNERfdvrdisa001\000kMenuAITUNERAII003"
        "\000kMenuAITUNERAII004\000kMenuAITUNERDUMMYTEX001\000kMenuAITUNERDUMMYTE"
        "X002\000kMenuAITUNERBack001\000kMenuCAR1Transmis001\000kMenuCAR1selecttr"
        "001\000kMenuCAR1Color001\000kMenuCAR1selectco001\000kMenuCAR1CarCompa001"
        "\000kMenuCAR1Showcase001\000kMenuCAR1CarTunin001\000kMenuCAR1Download001"
        "\000kMenuCAR1RACE001\000kMenuCAR1Options001\000kMenuCAR1ExitGame001\000k"
        "MenuCAR1customco001\000kMenuCAR1Accept001\000kMenuCAR1Preview001\000kMen"
        "uLOCATIONLocation001\000kMenuLOCATIONLaps001\000kMenuLOCATIONselectla001"
        "\000kMenuLOCATIONDirectio001\000kMenuLOCATIONselectdi001\000kMenuLOCATIO"
        "NMirrored001\000kMenuLOCATIONsetmirro001\000kMenuLOCATIONNightDri001\000"
        "kMenuLOCATIONsetnight001\000kMenuLOCATIONWeather001\000kMenuLOCATIONsetw"
        "eath001\000kMenuLOCATIONTrackRec001\000kMenuLOCATIONTrackInf001\000kMenu"
        "LOCATIONRACE001\000kMenuLOCATIONOptions001\000kMenuLOCATIONExitGame001"
        "\000kMenuLOCATIONLOCATION001\000kMenuOPPONENTOpponent001\000kMenuOPPONEN"
        "TSkillLev001\000kMenuOPPONENTSkillLev002\000kMenuOPPONENTNumber001\000kM"
        "enuOPPONENTnumberof001\000kMenuOPPONENTTraffic001\000kMenuOPPONENTtraffi"
        "ci001\000kMenuOPPONENTCarCompa001\000kMenuOPPONENTShowcase001\000kMenuOP"
        "PONENTRACE001\000kMenuOPPONENTOptions001\000kMenuOPPONENTExitGame001\000"
        "kMenuOPPONENTOPPONENT001\000kMenuLEVELSlowscar001\000kMenuLEVELBraking00"
        "1\000kMenuLEVELBrakingA002\000kMenuLEVELReducesn001\000kMenuLEVELCollisi"
        "o001\000kMenuLEVELCollisio002\000kMenuLEVELImproves001\000kMenuLEVELTrac"
        "tion003\000kMenuLEVELTraction002\000kMenuLEVELShowsopt001\000kMenuLEVELB"
        "estLine001\000kMenuLEVELBestLine002\000kMenuLEVELToggletr002\000kMenuLEV"
        "ELNavigato001\000kMenuLEVELNavigato002\000kMenuLEVELTeleport001\000kMenu"
        "LEVELPursuit001\000kMenuLEVELPursuitA001\000kMenuLEVELRACE001\000kMenuLE"
        "VELOptions001\000kMenuLEVELExitGame001\000kMenuLEVELASSISTS001\000kMenuC"
        "AR2PlayerTw001\000kMenuCAR2Transmis001\000kMenuCAR2selecttr001\000kMenuC"
        "AR2Color001\000kMenuCAR2selectco001\000kMenuCAR2CarCompa001\000kMenuCAR2"
        "Showcase001\000kMenuCAR2Download001\000kMenuCAR2RACE001\000kMenuCAR2Opti"
        "ons001\000kMenuCAR2ExitGame001\000kMenuCAR2customco001\000kMenuCAR2Accep"
        "t001\000kMenuCAR2Preview001\000kMenuMAINMULTMainMenu001\000kMenuMAINMULT"
        "Type001\000kMenuMAINMULTselectga001\000kMenuMAINMULTClass001\000kMenuMAI"
        "NMULTselectcl001\000kMenuMAINMULTPlayerCa001\000kMenuMAINMULTselectca001"
        "\000kMenuMAINMULTLocation001\000kMenuMAINMULTselectlo001\000kMenuMAINMUL"
        "TOpponent002\000kMenuMAINMULTselectop001\000kMenuMAINMULTDrivingA001\000"
        "kMenuMAINMULTPlayer001\000kMenuMAINMULTRACE001\000kMenuMAINMULTOptions00"
        "1\000kMenuMAINMULTExitGame001\000kMenuMAINMULTMAINMENU001\000kMenuMAINMU"
        "LTMULTIPLA001\000kMenuMAINMULTRACETYPE001\000kMenuIPXCreateGa001\000kMen"
        "uIPXGamesAva001\000kMenuIPXJoinGame001\000kMenuIPXRefreshG001\000kMenuIP"
        "XCancel001\000kMenuIPXNETWORKC001\000kMenuAUDIOMenuMusi001\000kMenuAUDIO"
        "RacingMu001\000kMenuAUDIOSoundEff001\000kMenuAUDIOEngineVo001\000kMenuAU"
        "DIOSpeechVo001\000kMenuAUDIOAudioMod001\000kMenuAUDIOSelectmo001\000kMen"
        "uAUDIORacingTu001\000kMenuAUDIOselecttu001\000kMenuAUDIOMenuTune001\000k"
        "MenuAUDIOSelectMe001\000kMenuAUDIODone001\000kMenuAUDIOCancel001\000kMen"
        "uAUDIORACE001\000kMenuAUDIOCredits001\000kMenuAUDIOExitGame001\000kMenuA"
        "UDIOAUDIO001\000kMenuCONTROL1DeadZone001\000kMenuCONTROL1ForceFee001\000"
        "kMenuCONTROL1AudioFee001\000kMenuCONTROL1Function001\000kMenuCONTROL1Pre"
        "defin001\000kMenuCONTROL1ResetToD001\000kMenuCONTROL1Done001\000kMenuCON"
        "TROL1Cancel001\000kMenuCONTROL1CONTROLL001\000kMenuCAMERACamera001\000kM"
        "enuCAMERASetcamer001\000kMenuCAMERACamera002\000kMenuCAMERASetcamer002"
        "\000kMenuCAMERACamera003\000kMenuCAMERASetcamer003\000kMenuCAMERACamera0"
        "04\000kMenuCAMERASetcamer004\000kMenuCAMERACAMERAS001\000kMenuCAMERADone"
        "001\000kMenuCAMERACancel001\000kMenuGRAPHICSScreenSi001\000kMenuGRAPHICS"
        "setscree001\000kMenuGRAPHICSWideScre001\000kMenuGRAPHICSwidescre001\000k"
        "MenuGRAPHICSCarChrom001\000kMenuGRAPHICSchromeis001\000kMenuGRAPHICSCars"
        "hadi001\000kMenuGRAPHICSshadingi001\000kMenuGRAPHICSCarDetai001\000kMenu"
        "GRAPHICSsetcarde001\000kMenuGRAPHICSSpecialE001\000kMenuGRAPHICSselectef"
        "001\000kMenuGRAPHICSHorizon001\000kMenuGRAPHICSselectho001\000kMenuGRAPH"
        "ICSAdvanced001\000kMenuGRAPHICSGRAPHICS001\000kMenuGRAPHICSDone001\000kM"
        "enuGRAPHICSCancel001\000kMenuGRAPHICSRACE001\000kMenuGRAPHICSCredits001"
        "\000kMenuGRAPHICSExitGame001\000kMenuHUDSpeedome001\000kMenuHUDSpeedome0"
        "02\000kMenuHUDTachomet001\000kMenuHUDTachomet002\000kMenuHUDMap001\000kM"
        "enuHUDMapDispl001\000kMenuHUDMapScale001\000kMenuHUDMapScale002\000kMenu"
        "HUDSplitTim001\000kMenuHUDSplitTim002\000kMenuHUDOpponent001\000kMenuHUD"
        "Opponent002\000kMenuHUDOpponent003\000kMenuHUDOpponent004\000kMenuHUDRea"
        "rView001\000kMenuHUDMirrorDi001\000kMenuHUDHEADSUPD001\000kMenuHUDDone00"
        "1\000kMenuHUDCancel001\000kMenuHUDRACE001\000kMenuHUDCredits001\000kMenu"
        "HUDExitGame001\000kMenuCREDITSNext001\000kMenuCREDITSPrevious001\000kMen"
        "uCREDITSCREDITS001\000kMenuPSDEADZDone001\000kMenuPSDEADZCancel001\000kM"
        "enuPSDEADZDeadZone001\000kMenuPSDEADZSelectDe001\000kMenuPSDEADZXAxis001"
        "\000kMenuPSDEADZYAxis001\000kMenuPSDEADZZAxis001\000kMenuPSDEADZXRotatio"
        "001\000kMenuPSDEADZYRotatio001\000kMenuPSDEADZZRotatio001\000kMenuPSDEAD"
        "ZSliderA001\000kMenuPSDEADZSliderB001\000kMenuPSFORCEDone001\000kMenuPSF"
        "ORCECancel001\000kMenuPSFORCEForceFee001\000kMenuPSFORCEStickVol001\000k"
        "MenuPSFORCERoadEffe001\000kMenuPSFORCECollisio001\000kMenuPSFORCEEngine0"
        "01\000kMenuPSFORCEBodyRoll001\000kMenuPSFORCERoadGrip001\000kMenuPS1PCOP"
        "Cancel001\000kMenuPS1PCOPReset001\000kMenuPS1PCOPDone001\000kMenuPS1PRAC"
        "ECancel001\000kMenuPS1PRACEReset001\000kMenuPS1PRACEDone001\000kMenuPS2P"
        "2RCancel001\000kMenuPS2P2RReset001\000kMenuPS2P2RDone001\000kMenuPS2P2CC"
        "ancel001\000kMenuPS2P2CReset001\000kMenuPS2P2CDone001\000kMenuPS2P1C2RCa"
        "ncel001\000kMenuPS2P1C2RReset001\000kMenuPS2P1C2RDone001\000kMenuPS2P1R2"
        "CCancel001\000kMenuPS2P1R2CReset001\000kMenuPS2P1R2CDone001\000kMenuCED0"
        "1DBGBASICPAR001\000kMenuCED01DBGMass001\000kMenuCED01DBGKg001\000kMenuCE"
        "D01DBGWheelbas001\000kMenuCED01DBGAerodyna001\000kMenuCED01DBGMaximumS00"
        "1\000kMenuCED01DBGpitchrol001\000kMenuCED01DBGBack001\000kMenuCED02DBGGE"
        "ARBOX001\000kMenuCED02DBGNumberof001\000kMenuCED02DBGGearShif001\000kMen"
        "uCED02DBGGearEffi001\000kMenuCED02DBGGearRati001\000kMenuCED02DBGBack001"
        "\000kMenuCED03DBGENGINE001\000kMenuCED03DBGEngineRe001\000kMenuCED03DBGE"
        "ngineId001\000kMenuCED03DBGTorqueCu001\000kMenuCED03DBGGasIncre001\000kM"
        "enuCED03DBGGasDecre001\000kMenuCED03DBGBack001\000kMenuCED04DBGBRAKES001"
        "\000kMenuCED04DBGABSEquip001\000kMenuCED04DBGMaxBraki001\000kMenuCED04DB"
        "GFrontbia001\000kMenuCED04DBGGasOffFa001\000kMenuCED04DBGFrontGri001\000"
        "kMenuCED04DBGBrakeInc001\000kMenuCED04DBGBrakeDec001\000kMenuCED04DBGBac"
        "k001\000kMenuCED06DBGTIRES001\000kMenuCED06DBGFrontTir001\000kMenuCED06D"
        "BGFrontTir002\000kMenuCED06DBGFrontRim001\000kMenuCED06DBGRearTire001"
        "\000kMenuCED06DBGRearTire002\000kMenuCED06DBGRearRimD001\000kMenuCED06DB"
        "GBack001\000kMenuCED07DBGSUSPENSI001\000kMenuCED07DBGLateralG001\000kMen"
        "uCED07DBGGTransfe001\000kMenuCED07DBGLowTurnF001\000kMenuCED07DBGHighTur"
        "n001\000kMenuCED07DBGBack001\000kMenuCED05DBGHANDLING001\000kMenuCED05DB"
        "GFrontDri001\000kMenuCED05DBGPushFact001\000kMenuCED05DBGMaxSteer001\000"
        "kMenuCED05DBGTurninRa001\000kMenuCED05DBGTurnOutR001\000kMenuCED05DBGSli"
        "deMul001\000kMenuCED05DBGSpinVelo001\000kMenuCED05DBGSlideVel001\000kMen"
        "uCED05DBGSlideAss001\000kMenuCED05DBGgradualt001\000kMenuCED05DBGmediumt"
        "u001\000kMenuCED05DBGsharptur001\000kMenuCED05DBGnormaltu001\000kMenuCED"
        "05DBGsharptur002\000kMenuCED05DBGextremet001\000kMenuCED05DBGBack001\000"
        "kMenuCEDBASICAdvanced001\000kMenuCEDBASICCarTunin001\000kMenuCEDBASICEng"
        "ineTu001\000kMenuCEDBASICLowEnd001\000kMenuCEDBASICHighEnd001\000kMenuCE"
        "DBASICBrakeBal001\000kMenuCEDBASICFront001\000kMenuCEDBASICRear001\000kM"
        "enuCEDBASICSteering001\000kMenuCEDBASICSlow001\000kMenuCEDBASICQuick001"
        "\000kMenuCEDBASICGearRati001\000kMenuCEDBASICSuspensi001\000kMenuCEDBASI"
        "CSoft001\000kMenuCEDBASICStiff001\000kMenuCEDBASICAerodyna001\000kMenuCE"
        "DBASICLow001\000kMenuCEDBASICHigh001\000kMenuCEDBASICTires001\000kMenuCE"
        "DBASICRain001\000kMenuCEDBASICRacing001\000kMenuCEDBASICSetDefau001\000k"
        "MenuCEDBASICRACE001\000kMenuCEDBASICOptions001\000kMenuCEDBASICExitGame0"
        "01\000kMenuCOMPARE2CarCompa001\000kMenuCOMPARE2CARCOMPA001\000kMenuCOMPA"
        "RE2CompareC001\000kMenuCOMPARE2Compareb001\000kMenuCOMPARE2RACE001\000kM"
        "enuCOMPARE2Options001\000kMenuCOMPARE2ExitGame001\000kMenuSHOWCASECarSho"
        "wc001\000kMenuSHOWCASECARSHOWC001\000kMenuSHOWCASEStats001\000kMenuSHOWC"
        "ASESelectst001\000kMenuSHOWCASEHistory001\000kMenuSHOWCASECarInter001"
        "\000kMenuSHOWCASESlideSho001\000kMenuSHOWCASERACE001\000kMenuSHOWCASEOpt"
        "ions001\000kMenuSHOWCASEExitGame001\000kMenuCOMPARECARCOMPA001\000kMenuC"
        "OMPARERACE001\000kMenuCOMPAREOptions001\000kMenuCOMPAREExitGame001\000kM"
        "enuRECORDSTrackRec001\000kMenuRECORDSDeleteRe001\000kMenuRECORDSRACE001"
        "\000kMenuRECORDSOptions001\000kMenuRECORDSExitGame001\000kMenuRECORDSTRA"
        "CKREC001\000kMenuRECORDSLaps001\000kMenuRECORDSLaps002\000kMenuTRKINFOTr"
        "ackInf001\000kMenuTRKINFORACE001\000kMenuTRKINFOOptions001\000kMenuTRKIN"
        "FOExitGame001\000kMenuTRKINFOTRACKINF001\000kMenuDEADZONEDone001\000kMen"
        "uDEADZONECancel001\000kMenuDEADZONEDEADZONE001\000kMenuDEADZONEXAxis001"
        "\000kMenuDEADZONEYAxis001\000kMenuDEADZONEZAxis001\000kMenuDEADZONEXRota"
        "tio001\000kMenuDEADZONEYRotatio001\000kMenuDEADZONEZRotatio001\000kMenuD"
        "EADZONESliderA001\000kMenuDEADZONESliderB001\000kMenuDEADZONETest001\000"
        "kMenuDEADZONER001\000kMenuDEADZONE001\000kMenuDEADZONER002\000kMenuDEADZ"
        "ONE002\000kMenuDEADZONER003\000kMenuDEADZONE003\000kMenuDEADZONERACE001"
        "\000kMenuDEADZONECredits001\000kMenuDEADZONEExitGame001\000kMenuFORCEDon"
        "e001\000kMenuFORCECancel001\000kMenuFORCEFORCEFEE001\000kMenuFORCEStickV"
        "ol001\000kMenuFORCERoadEffe001\000kMenuFORCECollisio001\000kMenuFORCEEng"
        "ine001\000kMenuFORCEBodyRoll001\000kMenuFORCERoadGrip001\000kMenuFORCERA"
        "CE001\000kMenuFORCECredits001\000kMenuFORCEExitGame001\000kMenuAUDFEEDRA"
        "CE001\000kMenuAUDFEEDCredits001\000kMenuAUDFEEDExitGame001\000kMenuAUDFE"
        "EDTimeBack001\000kMenuAUDFEEDSelectKe001\000kMenuAUDFEEDPosition001\000k"
        "MenuAUDFEEDSelectKe002\000kMenuAUDFEEDSpeed001\000kMenuAUDFEEDSelectKe00"
        "3\000kMenuAUDFEEDDone001\000kMenuAUDFEEDCancel001\000kMenuAUDFEEDAUDIOFE"
        "E001\000kMenuFUNKEYSFF001\000kMenuFUNKEYSFF002\000kMenuFUNKEYSFUNCTION00"
        "1\000kMenuFUNKEYSHidePaus001\000kMenuFUNKEYSRotatePa001\000kMenuFUNKEYSS"
        "topPaus001\000kMenuFUNKEYSRotatePa002\000kMenuFUNKEYSActivate001\000kMen"
        "uFUNKEYSActivate002\000kMenuFUNKEYSActivate003\000kMenuFUNKEYSActivate00"
        "4\000kMenuFUNKEYSDecrease001\000kMenuFUNKEYSRACE001\000kMenuFUNKEYSCredi"
        "ts001\000kMenuFUNKEYSExitGame001\000kMenuHARDKEYSEscape001\000kMenuHARDK"
        "EYSTab001\000kMenuHARDKEYSKeypadPl001\000kMenuHARDKEYSKeypadMi001\000kMe"
        "nuHARDKEYSAltP001\000kMenuHARDKEYSPredefin001\000kMenuHARDKEYSPauseGam00"
        "1\000kMenuHARDKEYSIncrease001\000kMenuHARDKEYSDecrease001\000kMenuHARDKE"
        "YSSaveScre001\000kMenuHARDKEYSRACE001\000kMenuHARDKEYSCredits001\000kMen"
        "uHARDKEYSExitGame001\000kMenuADVGRPHModifyvi001\000kMenuADVGRPHViewDist0"
        "01\000kMenuADVGRPHsetviewd001\000kMenuADVGRPHTurnofft001\000kMenuADVGRPH"
        "ZBuffer001\000kMenuADVGRPHzbufferi001\000kMenuADVGRPHViewAngl001\000kMen"
        "uADVGRPHsetviewa001\000kMenuADVGRPHHeadligh001\000kMenuADVGRPHlighting00"
        "1\000kMenuADVGRPHPerspect001\000kMenuADVGRPHcorrecti001\000kMenuADVGRPHA"
        "lphaInt001\000kMenuADVGRPHnone001\000kMenuADVGRPHfull001\000kMenuADVGRPH"
        "ADVANCED001\000kMenuADVGRPHGRAPHICS001\000kMenuADVGRPHDone001\000kMenuAD"
        "VGRPHCancel001\000kMenuADVGRPHRACE001\000kMenuADVGRPHCredits001\000kMenu"
        "ADVGRPHExitGame001\000kMenuCED2CDBGGEAREFFI001\000kMenuCED2CDBGR001\000k"
        "MenuCED2CDBG001\000kMenuCED2CDBG002\000kMenuCED2CDBG003\000kMenuCED2CDBG"
        "004\000kMenuCED2CDBG005\000kMenuCED2CDBG006\000kMenuCED2CDBGBack001\000k"
        "MenuCED2DDBGGEARRATI001\000kMenuCED2DDBGGearRati001\000kMenuCED2DDBGMaxi"
        "mumS001\000kMenuCED2DDBGR001\000kMenuCED2DDBG001\000kMenuCED2DDBG002\000"
        "kMenuCED2DDBG003\000kMenuCED2DDBG004\000kMenuCED2DDBG005\000kMenuCED2DDB"
        "G006\000kMenuCED2DDBGFINAL001\000kMenuCED2DDBGR002\000kMenuCED2DDBG007"
        "\000kMenuCED2DDBG008\000kMenuCED2DDBG009\000kMenuCED2DDBG010\000kMenuCED"
        "2DDBG011\000kMenuCED2DDBG012\000kMenuCED2DDBGBack001\000kMenuCED3BDBGTOR"
        "QUECU001\000kMenuCED3BDBG001\000kMenuCED3BDBG002\000kMenuCED3BDBG003\000"
        "kMenuCED3BDBG004\000kMenuCED3BDBG005\000kMenuCED3BDBG006\000kMenuCED3BDB"
        "G007\000kMenuCED3BDBG008\000kMenuCED3BDBG009\000kMenuCED3BDBG010\000kMen"
        "uCED3BDBG011\000kMenuCED3BDBG012\000kMenuCED3BDBG013\000kMenuCED3BDBG014"
        "\000kMenuCED3BDBG015\000kMenuCED3BDBG016\000kMenuCED3BDBG017\000kMenuCED"
        "3BDBG018\000kMenuCED3BDBG019\000kMenuCED3BDBG020\000kMenuCED3BDBG021\000"
        "kMenuCED3BDBG022\000kMenuCED3BDBG023\000kMenuCED3BDBG024\000kMenuCED3BDB"
        "G025\000kMenuCED3BDBG026\000kMenuCED3BDBG027\000kMenuCED3BDBG028\000kMen"
        "uCED3BDBG029\000kMenuCED3BDBG030\000kMenuCED3BDBG031\000kMenuCED3BDBG032"
        "\000kMenuCED3BDBG033\000kMenuCED3BDBG034\000kMenuCED3BDBG035\000kMenuCED"
        "3BDBG036\000kMenuCED3BDBG037\000kMenuCED3BDBG038\000kMenuCED3BDBG039\000"
        "kMenuCED3BDBG040\000kMenuCED3BDBG041\000kMenuCED3BDBGBack001\000kMenuCED"
        "3CDBGGASINCRE001\000kMenuCED3CDBG001\000kMenuCED3CDBG002\000kMenuCED3CDB"
        "G003\000kMenuCED3CDBG004\000kMenuCED3CDBG005\000kMenuCED3CDBG006\000kMen"
        "uCED3CDBG007\000kMenuCED3CDBG008\000kMenuCED3CDBGBack001\000kMenuCED3DDB"
        "GGASDECRE001\000kMenuCED3DDBG001\000kMenuCED3DDBG002\000kMenuCED3DDBG003"
        "\000kMenuCED3DDBG004\000kMenuCED3DDBG005\000kMenuCED3DDBG006\000kMenuCED"
        "3DDBG007\000kMenuCED3DDBG008\000kMenuCED3DDBGBack001\000kMenuCED4BDBGBRA"
        "KEINC001\000kMenuCED4BDBG001\000kMenuCED4BDBG002\000kMenuCED4BDBG003\000"
        "kMenuCED4BDBG004\000kMenuCED4BDBG005\000kMenuCED4BDBG006\000kMenuCED4BDB"
        "G007\000kMenuCED4BDBG008\000kMenuCED4BDBGBack001\000kMenuCED4CDBGBRAKEDE"
        "C001\000kMenuCED4CDBG001\000kMenuCED4CDBG002\000kMenuCED4CDBG003\000kMen"
        "uCED4CDBG004\000kMenuCED4CDBG005\000kMenuCED4CDBG006\000kMenuCED4CDBG007"
        "\000kMenuCED4CDBG008\000kMenuCED4CDBGBack001\000kMenuHISTORYHistory001"
        "\000kMenuHISTORYHISTORY001\000kMenuHISTORYRACE001\000kMenuHISTORYOptions"
        "001\000kMenuHISTORYExitGame001\000kMenuSLIDESSlideSho001\000kMenuSLIDESN"
        "extSlid001\000kMenuSLIDESCarShowc001\000kMenuSLIDESPrevious001\000kMenuI"
        "NTERIORCarInter001\000kMenuINTERIORCarInter002\000kMenuINTERIORFerrariM0"
        "01\000kMenuINTERIORRACE001\000kMenuINTERIOROptions001\000kMenuINTERIOREx"
        "itGame001\000kTextClassic\000kTextCatAndMouse\000kTextKeepItSafe\000kTex"
        "tPoliceTeam\000kTextWingman\000kTextJumpTo\000kTextNextCop\000kTextWin"
        "\000kTextLose\000kTextUnitDisplay\000kTextVans\000kTextVogt\000kTextCred"
        "itsStart\000kTextC34\000kTextC35\000kTextDeas\000kTextC36a\000kTextC58"
        "\000kTextMcCo\000kTextC60\000kTextC61\000kTextTibb\000kTextC62a\000kText"
        "C64a\000kTextC64b\000kTextBlin\000kTextC65a\000kTextC140\000kTextRidi"
        "\000kTextC141a\000kTextC141b\000kTextC141c\000kTextC38\000kTextAndr\000k"
        "TextBerk\000kTextDear\000kTextDesp\000kTextFawc\000kTextHall\000kTextLan"
        "k\000kTextLudl\000kTextPott\000kTextSull\000kTextWalt\000kTextZuvi\000kT"
        "extC52\000kTextC52a\000kTextC52b\000kTextC52c\000kTextC52d\000kTextC52e"
        "\000kTextC52f\000kTextC52g\000kTextC53h\000kTextC52i\000kTextC53\000kTex"
        "tC54\000kTextC67\000kTextBake\000kTextBeck\000kTextDuLo\000kTextGee\000k"
        "TextGiff\000kTextHowe\000kTextHow2\000kTextHydo\000kTextRJoh\000kTextNea"
        "g\000kTextRapp\000kTextRing\000kTextRobe\000kTextRose\000kTextSchw\000kT"
        "extThur\000kTextWong\000kTextAdam\000kTextAgos\000kTextAlla\000kTextBuzz"
        "\000kTextCrag\000kTextGoad\000kTextHoin\000kTextKind\000kTextLeon\000kTe"
        "xtScul\000kTextC95a\000kTextC138\000kTextC139\000kTextC143\000kTextWein"
        "\000kTextRaga\000kTextC146\000kTextHirs\000kTextC148\000kTextC149\000kTe"
        "xtHand\000kTextKask\000kTextTeal\000kTextPris\000kTextC154\000kTextC155"
        "\000kTextDiPr\000kTextC157\000kTextC158\000kTextC159\000kTextC160\000kTe"
        "xtC161\000kTextMars\000kTextC163\000kTextC164\000kTextC165a\000kTextC165"
        "b\000kTextC166\000kTextC167\000kTextC168\000kTextC169\000kTextC170\000kT"
        "extC171\000kTextC172\000kTextC173\000kTextC174\000kTextC175\000kTextC176"
        "\000kTextC177\000kTextC178\000kTextC183\000kTextC184\000kTextC185\000kTe"
        "xtC186\000kTextC187\000kTextC188\000kTextC189\000kTextC190\000kTextC191"
        "\000kTextC192\000kTextC193\000kTextC193a\000kTextC137\000kTextC137a\000k"
        "TextC00\000kTextC01\000kTextLued\000kTextC03\000kTextC04\000kTextMath"
        "\000kTextC06a\000kTextC55\000kTextBoll\000kTextC06b\000kTextC07\000kText"
        "C08\000kTextC09\000kTextC10\000kTextMadl\000kTextC12\000kTextC13\000kTex"
        "tCoat\000kTextC15\000kTextC16\000kTextEdmu\000kTextC18\000kTextC19\000kT"
        "extLind\000kTextTane\000kTextPant\000kTextC23a\000kTextC24\000kTextPetr"
        "\000kTextC26\000kTextC27\000kTextNels\000kTextC29\000kTextC30\000kTextLe"
        "mk\000kTextC31a\000kTextC219\000kTextC220\000kTextC221a\000kTextWalk\000"
        "kTextC221c\000kTextC221d\000kTextC221e\000kTextC221f\000kTextC221g\000kT"
        "extC221h\000kTextC221h1\000kTextC221i\000kTextC221j\000kTextC221k\000kTe"
        "xtC221l\000kTextC221m\000kTextC221n\000kTextC221o\000kTextC221p\000kText"
        "C221q\000kTextC221r\000kTextC221s\000kTextC222\000kTextC222a\000kTextC22"
        "2b\000kTextC222b1\000kTextC222c\000kTextC222c1\000kTextC222d\000kTextC22"
        "2e\000kTextC222f\000kTextC222g\000kTextC222h\000kTextC222i\000kTextC222j"
        "1\000kTextC222j2\000kTextC222j3\000kTextC222j4\000kTextC222j5\000kTextC2"
        "22j6\000kTextC222j7\000kTextC222k\000kTextC222l\000kTextC222m\000kTextC2"
        "22n\000kTextC222o\000kTextC222p\000kTextC222q\000kTextC222r\000kTextC222"
        "s\000kTextC222t\000kTextC222u\000kTextC222v\000kTextC222w\000kTextC222x"
        "\000kTextC222y\000kTextC222z\000kTextC222aa\000kTextC222bb\000kTextC222c"
        "c\000kTextC222dd\000kTextC222ee\000kTextC222ee2\000kTextC222ff\000kTextC"
        "222gg\000kTextC222hh\000kTextC222ii\000kTextC222jj\000kTextC222kk\000kTe"
        "xtC222ll\000kTextC224\000kTextC225\000kTextC226\000kTextStri\000kTextC22"
        "7\000kTextC227a\000kTextC97\000kTextC98\000kTextC99\000kTextFilo\000kTex"
        "tC101\000kTextC102\000kTextCody\000kTextC104\000kTextC105\000kTextLarg"
        "\000kTextReyn\000kTextC108\000kTextC109\000kTextC110\000kTextC111\000kTe"
        "xtC112\000kTextC113\000kTextC114\000kTextC115\000kTextC116\000kTextC117"
        "\000kTextC118\000kTextC119\000kTextC120\000kTextC121\000kTextC122\000kTe"
        "xtC123\000kTextC124\000kTextC125\000kTextC126\000kTextC127\000kTextC128"
        "\000kTextC129\000kTextC129a\000kTextC129b\000kTextC130\000kTextC131\000k"
        "TextC132\000kTextC133\000kTextC134\000kTextJohn\000kTextC135a\000kTextC2"
        "01a\000kTextC201b\000kTextC202\000kTextC203\000kTextC204\000kTextC205"
        "\000kTextC206\000kTextC207\000kTextC208\000kTextC209\000kTextC210\000kTe"
        "xtC211\000kTextC212\000kTextC213\000kTextC214\000kTextC215\000kTextC216"
        "\000kTextC217\000kTextC217a\000kTextC229\000kTextC230\000kTextC231\000kT"
        "extC232\000kTextC233\000kTextC233a\000kTextC196\000kTextC197\000kTextC19"
        "8\000kTextC199a\000kTextC199b\000kTextC199c\000kTextC199d\000kTextC199e"
        "\000kTextC199f\000kTextC199g\000kTextC199h\000kTextC199i\000kTextC199j"
        "\000kTextC199k\000kTextC199l\000kTextC199m\000kTextC199n\000kTextC199o"
        "\000kTextC199p\000kTextC199q\000kTextC199r\000kTextC199s\000kTextC199t"
        "\000kTextC199u\000kTextC199v\000kTextC199w\000kTextC199x\000kTextC199y"
        "\000kTextC199z\000kTextC199aa\000kTextC199bb\000kTextC199cc\000kTextC199"
        "dd\000kTextC199ee\000kTextC199ff\000kTextC199gg\000kTextC199hh\000kTextC"
        "199ii\000kTextC199jj\000kTextCaaa\000kTextC199qqc\000kTextCbbb\000kTextC"
        "ccc\000kTextC199kk\000kTextC199ll\000kTextC199mm\000kTextC199nn\000kText"
        "C199oo\000kTextC199pp\000kTextC199qq\000kTextC199rr\000kTextC199ss\000kT"
        "extC199qqa\000kTextCddd\000kTextCeee\000kTextC199qqb\000kTextCfff\000kTe"
        "xtCggg\000kTextCMusa\000kTextCMusb\000kTextCMusc\000kTextCMusd\000kTextC"
        "Muse\000kTextCMusf\000kTextCMusg\000kTextCMush\000kTextCMusi\000kTextCMu"
        "sj\000kTextCMusk\000kTextCMusl\000kTextCMusm\000kTextCMusn\000kTextCMuso"
        "\000kTextCMusp\000kTextCMusq\000kTextCMusr\000kTextCMuss\000kTextCMust"
        "\000kTextCMusu\000kTextCMusv\000kTextCMusw\000kTextCMusx\000kTextCMusy"
        "\000kTextCMusz\000kTextCMusaa\000kTextCMusbb\000kTextCMuscc\000kTextCMus"
        "dd\000kTextCMusee\000kTextCMusff\000kTextCMusgg\000kTextCMushh\000kTextC"
        "Musii\000kTextCMusjj\000kTextCMuskk\000kTextCMusll\000kTextCMusmm\000kTe"
        "xtCMusnn\000kTextCMusloo\000kTextCMuspp\000kTextCMusqq\000kTextCMusrr"
        "\000kTextCMusss\000kTextCMustt\000kTextCMusuu\000kTextCMusvv\000kTextCMu"
        "sww\000kTextCMusxx\000kTextCMusyy\000kTextCMuszz\000kTextCMusaaa\000kTex"
        "tCMusbbb\000kTextCMusccc\000kTextCMusddd\000kTextCMuseee\000kTextCMusfff"
        "\000kTextCMusggg\000kTextCMushhh\000kTextCMusiii\000kTextCMusjjj\000kTex"
        "tCMuskkk\000kTextCMuslll\000kTextCMusmmm\000kTextCMusnnn\000kTextCMusnnn"
        "n\000kTextCMusooo\000kTextCMusppp\000kTextCMusqqq\000kTextCMusrrr\000kTe"
        "xtCMussss\000kTextCMusttt\000kTextCMusuuu\000kTextCMusvvv\000kTextCTaa"
        "\000kTextCTab\000kTextCTac\000kTextCTad\000kTextCTae\000kTextCTaf\000kTe"
        "xtCTag\000kTextCTah\000kTextCTai\000kTextCTaj\000kTextCTal\000kTextCTam"
        "\000kTextCTan\000kTextCTao\000kTextCTap\000kTextCTaq\000kTextCTar\000kTe"
        "xtCTas\000kTextCTat\000kTextCTau\000kTextCTav\000kTextCTaw\000kTextCTax"
        "\000kTextCTay\000kTextCTaz\000kTextCTazz\000kTextCKoa\000kTextCKob\000kT"
        "extCKoc\000kTextCKod\000kTextCKoe\000kTextCKof\000kTextCKog\000kTextCKoh"
        "\000kTextCKoi\000kTextCKoj\000kTextCKok\000kTextCKol\000kTextCKom\000kTe"
        "xtCKon\000kTextCKoo\000kTextCKop\000kTextCKoq\000kTextCKor\000kTextCKos"
        "\000kTextCKot\000kTextCKou\000kTextCKov\000kTextCKow\000kTextCKox\000kTe"
        "xtCKoy\000kTextCKoz\000kTextCMusvvva\000kTextC238\000kTextC239\000kTextC"
        "240\000kTextC241\000kTextC242a\000kTextC242b\000kTextC243\000kTextC244"
        "\000kTextC245\000kTextC246\000kTextC247\000kTextC248\000kTextC248a\000kT"
        "extC249\000kTextC250\000kTextC251\000kTextC252\000kTextC253\000kTextCred"
        "itsEnd",
    "%stext.%s\000\134nfs4\134frontend\134Textsys.c\000\134nfs4\134frontend"
        "\134Textsys.c\000\134nfs4\134frontend\134Textsys.c\000AMF=%d %s(%d) ",
    "\000eng\000ger\000fre\000spa\000ita\000swe",
    '\000',
    '\000',
    "<additive>",
    "<additive>",
    "\000%ssfx.fsh\000lin%d",
    "shad",
    "csha",
    "skd0",
    "skd1",
    "skdg",
    "glw0",
    "glw1",
    "glw2",
    "glw5",
    "glw6",
    "glw3",
    "glw4",
    "glw7",
    "tchr",
    "tchr",
    "spk8",
    "spkb",
    "mous",
    "c080",
    "c090",
    "c100",
    "c110",
    "shat",
    "GHST",
    "GHST",
    0.2,
    0.4,
    0.6,
    0.8,
    '\000',
    "FeThrash_talloc type not supported!",
    '\000',
    '\000',
    '\000',
    "BAD CLUT",
    '\000',
    '\000',
    "\134nfs4\134frontend\134Thrashed.c",
    "\134nfs4\134frontend\134Thrashed.c",
    "\134nfs4\134frontend\134Thrashed.c",
    "AMF=%d %s(%d) Internal Error.\012",
    32.0,
    {0.0027777777777777775, 5.222099017e-315},
    0.0027777777777777775,
    32.0,
    {0.5, 1.0253049076425214e-08, 9.196962844699638e-39},
    {32.0},
    0.0015625,
    0.0020833333333333333,
    0.0015625,
    0.0020833333333333333,
    0.0027777778450399637,
    1.52587890625e-05,
    {2.0},
    0.8,
    {0.7699999809265137},
    0.98,
    0.015625,
    65536.0,
    2.0,
    0.2,
    0.3,
    0.8,
    0.9,
    1.34834,
    "Ping   %d\012",
    "Online for ",
    "%d.%d day(s)\012",
    "%d.%d hour(s)\012",
    "%d minute(s)\012",
    "Created %d days ago\012",
    "Rank: %d\012",
    "Single Race: %d points\012",
    "Knockout: %d points\012",
    "Tournament: %d points\012",
    "Completion Ratio: %d%%\012",
    "%s created %d days ago\012",
    "Online for ",
    "%d.%d day(s)\012",
    "%d.%d hour(s)\012",
    "%d minute(s)\012",
    "Total Points %d\012",
    "%s not found online\012",
    "Info on %d",
    0.009999999776482582,
    1.1574074051168282e-05,
    0.00027777778450399637,
    3600.0,
    0.016666666666666666,
    "%d",
    "%d",
    "%d",
    "%d",
    "%d",
    "%d\0004.1.0.0\000carspecs\134",
    ".spc\000player1\000player2\000player1\000player2\000%s.mad",
    "%s\012",
    -60.0,
    0.9,
    65536.0,
    '\000',
    '\000',
    {0},
    520.0,
    520.0,
    -60.0,
    -30.0,
    520.0,
    -60.0,
    "shp1\000%s.qfs\000%s%s\000%s.qfs\000%s%s\000shp2",
    "It's a downloaded car!\012\000%sCars\134%s\134%s.qfs\000shp2\000%s.qfs"
        "\000%s%s\000%s.qfs\000%s%s\000shp2",
    "It's a downloaded car p2!\012\000%sCars\134%s\134%s.qfs\000shp2\000%s.qf"
        "s\000%s%s\000%s.qfs\000%s%s\000shp2",
    "It's a downloaded car showcase!\012\000%sCars\134%s\134%s.qfs\000shp2"
        "\000%s%d.qfs\000%s%s\000%s%d.qfs\000%s%s\000shp1",
    "It's a downloaded car showcase!\012\000%sCars\134%s\134%s.qfs\000shp1"
        "\000T%02d.qfs\000%s%s\000%sblack.qfs",
    "ANNE FIX ME!!!!!!!!!\012\000%s.qfs\000%s%s\000%s.qfs\000%s%s\000shp1",
    "It's a downloaded car opponent!\012\000%sCars\134%s\134%s.qfs\000shp1"
        "\000%shud.qfs",
    "splb",
    "scrb\000%scam.qfs",
    "%d %d %d %d\012\000cam%d",
    "%d %d %d %d\012\000cam%d",
    "%d %d %d %d\012\000cam%d",
    "%d %d %d %d\012\000cam%d",
    "%d %d %d %d\012\000cam%d",
    "Initializing\012\000cam%d",
    "Initializing\012\000cam%d",
    "Initializing\012\000cam%d",
    "Initializing\012\000%s%s.qfs\000%s%s.qfs",
    "shp1",
    "file %s doesn't exist #2\012\000%slogo.qfs\000%slogo.qfs",
    "image 1\012",
    '\000',
    '\000',
    '\000',
    '\000',
    "\000shp1",
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    "\000T%d_00.mad\000T%d_01.mad\000T%d_02.mad\000T%d_03.mad",
    "Starting movie #%d\012",
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    '\000',
    "\000T%d_00.mad\000T%d_01.mad\000T%d_02.mad\000T%d_03.mad",
    "shac",
    "shav",
    "Starting movie\012\000T0_03\000T1_02\000T1_03\000T2_01\000T3_01\000T4_01"
        "\000T5_03\000T6_02\000%sweather.fsh\000DRP%d\000SPL%d",
    1.52587890625e-05,
    0.10000000149011612,
    6.2831854820251465,
    2.0,
    2.0,
    1.52587890625e-05,
    2.0,
    0.5,
    "Render_GetTm() raM out of raN\012",
    -3.0,
    {2.0},
    3.0,
    2.0,
    -3.0,
    {2.0},
    3.0,
    0.5,
    "\000at\000 \000%s  %lX%lX\012\000%04X.prf\000rt\000root  %lX%lX\012\000"
        "\000%s LOW\000\000%s HIGH\000[%5d] sorry, not implemented",
    6.283184714,
    6.283184714,
    0.159154958,
    0.159154958,
    "eacsnd.dll\000\000_iSNDdllversion@0\000\000\000_iSNDdirectsetfunctions@3"
        "2\000\000_iSNDdirectcaps@4\000\000\000_iSNDdirectstart@8\000\000_iSNDdir"
        "ectstop@0\000\000\000_iSNDdirectmixlatency@0\000_iSNDdirectfxinit@12\000"
        "\000\000\000_iSNDdirectrecordstart@16\000\000\000_iSNDdirectrecordpacket"
        "@4\000\000\000_iSNDdirectrecordstop@0\000_iSNDdirectserve@0\000\000_iSND"
        "directcreate3dbuf@28\000\000\000_iSNDdirectremovebuf@4\000\000_iSNDdirec"
        "tplay3d@32\000\000\000\000_iSNDdirectpos3d@12\000_iSNDdirectvol@8\000"
        "\000\000\000_iSNDdirectfxlevel@8\000\000\000\000_iSNDdirectrate@8\000"
        "\000\000_iSNDdirectstopbuf@4\000\000\000\000GenuineIntel\000\000\000\000"
        "AuthenticAMD\000\000\000\000CyrixInstead\000\000\000\000ISMMX\000\000"
        "\000\000\000\000\000\000\000 \300\211\210\010=\217\302\365<UU\005B\016t"
        "\332<\000\000\026B\000\000\000\000\000\000\000\000\000\200@@a\362\016"
        "\030\314\260\275>\000\000\000\000\000\300d@\231\342|;\016*\227>\000\000"
        "\000\000\000\200V@\0124;%\235j\245>\000\000\000\000\000 m@\366(5|\222"
        "\320\207>\000$tIA:\134",
    12582912.0,
    {1.52587890625e-05, 4.5976797515286716e+24, 0.0, 52757784.0, 641.0667114257812, 4.2325485134723657e+21, 2.793152895830993e+20, 7.15035747225677e+22, 9.317133997104742e-39},
    "\000\000\000\000FAILED TO ACQUIRE DDRAW2 INTERFACE\000\000DIRECTDRAW IS "
        "NOT INITIALIZED\000\000\000GDI WINDOW DOES NOT EXIST.\000\000COULD NOT E"
        "NUMERATE DISPLAY MODES",
    "DDRAWMODES\000\000FAILED TO ALLOCATE MEMORY FOR MODE LIST\000FAILED TO S"
        "etCooperativeLevel\000\000\000ONLY 1 OR 2 VIDEO PAGES SUPPORTED.\000\000"
        "FAILED TO CREATE PRIMARY SURFACE\000\000\000\000%dx%dx%d",
    1.52587890625e-05,
    65536.0,
    "asyncreader",
    "asyncfile\000\000\000\000\000\000\000\000\000\360\277",
    "SOFTFONT",
    -0.3441,
    1.772,
    1.402,
    -0.7141,
    0.5,
    "IPX\000TCP/IP",
    "TCPDATA",
    "socket\000\000exception missing from function exception specification"
        "\000violation of function exception specification!\000return from \042un"
        "expected\042 function!\000violation of function exception specification!"
        "\000throw during destructor while unwinding stack to catch exception!"
        "\000throw while \042terminate\042 function active!\000throw during const"
        "ruction of exception!\000throw during destructor for handled exception!"
        "\000re-throw when no exception handler active!\000no handler active to c"
        "atch thrown object!\000undefined constructor or destructor called!",
    "%sa",
    "_THRASH_about@0",
    "_THRASH_clearwindow@0",
    "_THRASH_clip@16",
    "_THRASH_drawline@8",
    "_THRASH_drawlinemesh@12",
    "_THRASH_drawlinestrip@8",
    "_THRASH_drawpoint@4",
    "_THRASH_drawpointstrip@8",
    "_THRASH_drawpointmesh@12",
    "_THRASH_drawquad@16",
    "_THRASH_drawquadmesh@12",
    "_THRASH_drawtri@12",
    "_THRASH_drawtrifan@8",
    "_THRASH_drawtrimesh@12",
    "_THRASH_drawtristrip@8",
    "_THRASH_flushwindow@0",
    "_THRASH_init@0",
    "_THRASH_is@0",
    "_THRASH_lockwindow@0",
    "_THRASH_pageflip@0",
    "_THRASH_readrect@20",
    "_THRASH_restore@0",
    "_THRASH_selectdisplay@4",
    "_THRASH_setstate@8",
    "_THRASH_settexture@4",
    "_THRASH_setvideomode@12",
    "_THRASH_sync@4",
    "_THRASH_talloc@20",
    "_THRASH_treset@0",
    "_THRASH_tupdate@12",
    "_THRASH_unlockwindow@4",
    "_THRASH_window@4",
    "_THRASH_writerect@20",
    "THRASH_DRIVERNAME",
    "VRAMFONTTYPE",
    "THRASHFONT\000\000RETRY",
    "\000\000\000\000MODE\000\000\000\000SEND",
    "OPEN",
    {0},
    {0x46435243U, 0x0U, 0x454e494cU, 0x5645445fU, 0x54415453U, 0x61702045U, 0x316d6172U, 0x6425203aU, 0x61702020U, 0x326d6172U, 0x6425203aU, 0x61702020U, 0x336d6172U, 0x6425203aU, 0xaU, 0x454e494cU, 0x5045525fU, 0x2020594cU, 0x61726170U, 0x203a316dU, 0x70206425U, 0x6d617261U, 0x25203a32U, 0x70202064U, 0x6d617261U, 0x25203a33U, 0xa64U, 0x454e494cU, 0x4c41435fU, 0x464e494cU, 0x6170204fU, 0x316d6172U, 0x6425203aU, 0x72617020U, 0x3a326d61U, 0x20642520U, 0x72617020U, 0x3a336d61U, 0xa642520U, 0x0U, 0x454e494cU, 0x4c41435fU, 0x4154534cU, 0x20204554U, 0x61726170U, 0x203a316dU, 0x70206425U, 0x6d617261U, 0x25203a32U, 0x70202064U, 0x6d617261U, 0x25203a33U, 0xa64U, 0x61686e55U, 0x656c646eU, 0x656d2064U, 0x67617373U, 0x25203a65U, 0x61702064U, 0x316d6172U, 0x6425203aU, 0x61702020U, 0x326d6172U, 0x6425203aU, 0x61702020U, 0x336d6172U, 0x6425203aU, 0xaU},
    "lineClose failed\012",
    "Closing Modem Handle Failed\012",
    "lineShutdown failed\012\000\000\000\000modemBuf\000\000\000\000tapiname"
        "\000\000\000\000comm/datamodem\000\000tapiLineDevCaps\000tapiLineCallPar"
        "ams\000\000tapiVarString",
    "Hangup - lineDrop processed\012\000\000\000\000inversetbl\000\000inverse"
        "tmp\000\000\000\000\000\000con\000TMP\000TEMP\000\000\000\000TMPDIR\000"
        "\000TEMPDIR\000\000\000\000\000wb+\000C++ floating-point support not loa"
        "ded\015\012\0005p\360\337\377\377\357G\233c\012\000\000\000\02085p\360"
        "\337\377\377\357\307\233c\012\000\000\000\020\270",
    1.52587890625e-05,
    -1.0,
    0.5,
    12582912.0,
    ".\000\000\000 :\134\000\000\000\2009\000\000\000\000\000\000\000\000\000"
        "\000\360@",
    "VIDWIND\000rowtbl\000\000packed\000\000%dto%d",
    "fontdraw\000\000\000\000Not enough memory to allocate file structures"
        "\015\012\000LAYER\000\000\000socket\000\000EAGAME:%08x.%04x%04x.%02x%02x"
        "%02x%02x.%02x%02x%02x%02x",
    "NETSRVR\000rasapi32.dll\000\000\000\000RasEnumConnectionsA\000RasGetProj"
        "ectionInfoA\000\000\000Software\134Microsoft\134Windows\134CurrentVersio"
        "n\134Internet Settings\000EnableAutodial",
    "GLA\000compiler error: eliminated virtual function call!\000return from "
        "\042unexpected\042 function!\000stack data has been corrupted!\000return"
        " from \042terminate\042 function!\000no memory left to handle thrown exc"
        "eption!\000\000\000\000.bat\000\000\000\000.com\000\000\000\000.exe\000"
        "\000\000\000COMSPEC\000CMD\000COMMAND\000SHP%dx%dx%d\000ATE1\015\000\000"
        "\000OK\000\000_0_\0000\000\000\000CONNECT\000_1_\0001\000\000\000RING"
        "\000\000\000\000_2_\0002\000\000\000NO CARRIER\000\000_3_\0003\000\000"
        "\000ERROR\000\000\000_4_\0004\000\000\000CONNECT 1200\000\000\000\000_5_"
        "\0005\000\000\000NO DIALTONE\000_6_\0006\000\000\000NO DIAL TONE\000\000"
        "\000\000BUSY\000\000\000\000_7_\0007\000\000\000NO ANSWER\000\000\000_8_"
        "\0008\000\000\000CONNECT 2400\000\000\000\000_10_\000\000\000\00010\000"
        "\000CONNECT 9600\000\000\000\000_13_\000\000\000\00013\000\000CONNECT 96"
        "00/ARQ\000\000\000\000_17_\000\000\000\00017\000\000CONNECT 9600/HST\000"
        "\000\000\000_23_\000\000\000\00023\000\000CONNECT 9600/ARQ/HST\000\000"
        "\000\000_27_\000\000\000\00027\000\000CONNECT 14400\000\000\000_25_\000"
        "\000\000\00025\000\000CONNECT 14400/ARQ\000\000\000_26_\000\000\000\0002"
        "6\000\000CONNECT 14400/HST\000\000\000_35_\000\000\000\00035\000\000CONN"
        "ECT 14400/ARQ/HST\000\000\000_36_\000\000\000\00036\000\000CONNECT 28800"
        "\000\000\000_107_\000\000\000107\000ATZS7=60S11=55\000\000ATE1Q0X4\000"
        "\000\000\000ATH0\000\000\000\000ATD\000T\000\000\000P\000\000\000ATS0=1"
        "\000\000ATA\015\000\000\000\000\015\000\000\000+++\000AT\000\000ATM0",
    "serialbuf\000\000\000\134\134.\134COM%d\000\000\000PKTBUF\000\000PKTBUF"
        "\000\000Unable to allocate semaphore data\015\012\000Unable to allocate "
        "semaphore data\015\012\000USER32.DLL\000\000GetActiveWindow\000The instr"
        "uction at 0x00000000 caused a stack overflow floating point\012exception"
        ".\012\000\000\000\000The instruction at 0x00000000 caused a stack underf"
        "low floating point\012exception.\012\000\000\000The instruction at 0x000"
        "00000 caused a denormal operand floating point\012exception.\012\000\000"
        "The instruction at 0x00000000 caused a division by zero floating point"
        "\012exception.\012\000\000The instruction at 0x00000000 caused an inexac"
        "t value floating point\012exception.\012\000\000\000\000The instruction "
        "at 0x00000000 caused an overflow floating point exception.\012\000The in"
        "struction at 0x00000000 caused an underflow floating point exception."
        "\012\000\000\000\000The instruction at 0x00000000 caused an invalid oper"
        "ation floating point\012exception.\012\000\000\000\000The instruction at"
        " 0x00000000 referenced memory \000\000\000\000at 0x00000000.\012The memo"
        "ry could not be \000read.\012\000\000written.\012\000\000\000A privilege"
        "d instruction was executed at address 0x00000000.\012\000\000\000An ille"
        "gal instruction was executed at address 0x00000000.\012\000An integer di"
        "vide by zero was encountered at address 0x00000000.\012\000\000\000A sta"
        "ck overflow was encountered at address 0x00000000.\012\000\000\000\000Th"
        "e program encountered exception 0x00000000 at \000\000\000\000address 0x"
        "00000000 and\012cannot continue.\012\000\000\000\000Floating-point suppo"
        "rt not loaded\015\012\000con",
    {0.000244140625},
    65536.0,
    1.5258e-05,
    1.5258e-05,
    12582912.0,
    1.5258e-05,
    1.5258e-05,
    0.001953125,
    12582912.0,
    12582912.0,
    256.0,
    "\000\000\2009",
    "\000\000\000\000\000\000\360@",
    {0.7, 2.38529326944e-312, 2.2889611002881092e+243, 2.6311346877426796e-144, 3.993705735543773e+252, 4.451970049777939e+252, 2.771143107e-315, 2.7894392309706535e+45, 5.081986496e-315, 8.9123823249e-313, 3.739401685794826e+193, 1.4692299984034947e+195, 4.266197710776072e+180, 1.4148041332583858e+161, 8.33237147e-316, 2.347843843266704e+251, 6.849791314600394e+180, 5.0024777283556185e-90, 7.668705413846047e+170, 1.397939961833835e-308, 2.347843843266704e+251, 6.849791314600394e+180, 5.0024777283556185e-90, 7.668705413846047e+170, 1.397939961833835e-308},
    "conin$",
    "conout$\000C_FILE_INFO\000C_FILE_INFO=\000\000\000\000acos\000asin\000sq"
        "rt\000exp\000cosh\000sinh\000pow\000acosh\000log2\000log\000log10\000ata"
        "nh\000atan2\000ipow\000dpowi\000cos\000sin\000tan\000y0\000y1\000yn\000m"
        "od\000cotan\000ABNORMAL TERMINATION\015\012",
    0.59738597,
    -0.11459156,
    0.01803268,
    8.0,
    0.001,
    1.04,
    0.25,
    0.06666666666666667,
    0.5,
    "Domain error\000Argument singularity\000Overflow range error\000Underflo"
        "w range error\000Total loss of significance\000Partial loss of significa"
        "nce\000 in \000\000\000__bgnthd",
    NFS4PI(NFS4D(0x593493)),
    NFS4PI(NFS4D(0x593ad5)),
    NFS4PI(NFS4D(0x59417f)),
    NFS4PI(NFS4D(0x594a1e)),
    NFS4PI(NFS4D(0x59515c)),
    NFS4PI(NFS4D(0x5977ac)),
    NFS4PI(NFS4D(0x597d8b)),
    NFS4PI(NFS4D(0x59854c)),
    NFS4PI(NFS4D(0x598d18)),
    NFS4PI(NFS4D(0x59a22d)),
    NFS4PI(NFS4D(0x59a3de)),
    {0},
    NFS4PI(NFS4D(0x5ab720)),
    {0},
    NFS4PI(NFS4D(0x5ab740)),
    {0},
    NFS4PI(NFS4D(0x5ab721)),
    "\002\003\000\001\000\000\000\000\314\377\377\377 \000\000\000\001",
    NFS4PI(NFS4D(0x5ab752)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x55a46eUL)),
    "\001",
    NFS4PI(NFS4D(0x5bd184)),
    NFS4PI(NFS4D(0x59b940)),
    NFS4PI(NFS4D(0x59ba34)),
    NFS4PI(NFS4D(0x59e51b)),
    NFS4PI(NFS4D(0x59e58f)),
    NFS4PI(NFS4D(0x59e6a7)),
    NFS4PI(NFS4D(0x59e6e0)),
    NFS4PI(NFS4D(0x59e759)),
    NFS4PI(NFS4D(0x59e905)),
    NFS4PI(NFS4D(0x59ea20)),
    NFS4PI(NFS4D(0x59ec69)),
    NFS4PI(NFS4D(0x59edde)),
    NFS4PI(NFS4D(0x59f8b2)),
    NFS4PI(NFS4D(0x5a990a)),
    {0},
    NFS4PI(NFS4D(0x5ab908)),
    {0},
    NFS4PI(NFS4D(0x5ab914)),
    {0},
    NFS4PI(NFS4D(0x5ab920)),
    {0},
    NFS4PI(NFS4D(0x5ab92c)),
    {0},
    NFS4PI(NFS4D(0x5ab9c8)),
    {0},
    NFS4PI(NFS4D(0x5ab938)),
    {0},
    NFS4PI(NFS4D(0x5ab944)),
    {0},
    NFS4PI(NFS4D(0x5ab950)),
    {0},
    NFS4PI(NFS4D(0x5ab95c)),
    {0},
    NFS4PI(NFS4D(0x5ab968)),
    {0},
    NFS4PI(NFS4D(0x5ab9d4)),
    {0},
    NFS4PI(NFS4D(0x5aba00)),
    {0},
    NFS4PI(NFS4D(0x5ab8e8)),
    {0},
    NFS4PI(NFS4D(0x5aba00)),
    {0},
    NFS4PI(NFS4D(0x5ab974)),
    {0},
    NFS4PI(NFS4D(0x5ab980)),
    {0},
    NFS4PI(NFS4D(0x5ab98c)),
    {0},
    NFS4PI(((void *)0x5728adUL)),
    "\324\377\377\377",
    NFS4PI(NFS4D(0x5ab740)),
    NFS4PI(((void *)0x5728adUL)),
    "\274\377\377\377",
    NFS4PI(NFS4D(0x5ab998)),
    {0},
    NFS4PI(NFS4D(0x5ab9a4)),
    {0},
    NFS4PI(NFS4D(0x5aba10)),
    NFS4PI(((void *)0x55a375UL)),
    "\360\376\377\377",
    NFS4PI(NFS4D(0x5aba10)),
    {0},
    NFS4PI(NFS4D(0x5ab9b0)),
    {0},
    NFS4PI(NFS4D(0x5ab8f8)),
    {0},
    NFS4PI(NFS4D(0x5aba20)),
    {0},
    NFS4PI(NFS4D(0x5ab9bc)),
    {0},
    NFS4PI(NFS4D(0x5ab740)),
    NFS4PI(((void *)0x5728b2UL)),
    "\354\377\377\377",
    NFS4PI(((void *)0x572853UL)),
    "\354\377\377\377",
    NFS4PI(NFS4D(0x5ab740)),
    NFS4PI(((void *)0x572833UL)),
    "\024\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\007\000"
        "\000\001\020",
    NFS4PI(((void *)0x55a1ceUL)),
    "\007\000\000\000\024",
    NFS4PI(((void *)0x55a1ceUL)),
    "\004\000\000\000\001\000\000\000\000\000\000\000\004\000\000\000\001\000"
        "\000\000\000\000\000\000\004\376\377\377\001\000\000\000\000\000\000\000"
        "\004\000\000\000\001\000\000\000\000\000\000\000\004\000\000\000\001\000"
        "\000\000\000\000\000\000\004\000\000\000\001\000\000\000\000\000\000\000"
        "\004\000\000\000\001\000\000\000\000\000\000\000\004\000\000\000\001\000"
        "\000\000\000\000\000\000\004\000\000\000\001\000\000\000\000\000\000\000"
        "\004\000\000\000\001\000\000\000\000\000\000\000\004\000\000\000\001\000"
        "\000\000\000\000\000\000\004\000\000\000\001\000\000\000\000\000\000\000"
        "\004\000\000\000\001\000\000\000\000\000\000\000\004\000\000\000\001\000"
        "\000\000\000\000\000\000\004\000\000\000\001\000\000\000\000\000\000\000"
        "\004\000\000\000\001\000\000\000\000\000\000\000\014\000\000\000\354\377"
        "\377\377",
    NFS4PI(((void *)0x572802UL)),
    "\014\000\000\000\354\377\377\377",
    NFS4PI(((void *)0x572802UL)),
    NFS4PI(NFS4D(0x5abb30)),
    NFS4PI(((void *)0x55a1ceUL)),
    NFS4PI(((void *)0x55a24dUL)),
    {0},
    NFS4PI(NFS4D(0x5abb10)),
    NFS4PI(((void *)0x55a375UL)),
    NFS4PI(((void *)0x55a3fcUL)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\000\000\000\000\000\000"
        "\000\000\001\000\000\000\003\000\000\000\000\000\000\000\000\000\000\000"
        "\001\000\000\000\011\000\000\000\000\000\000\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x5aba72)),
    {0},
    NFS4PI(NFS4D(0x5aba70)),
    {0},
    NFS4PI(NFS4D(0x5aba50)),
    "\000\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a130UL)),
    NFS4PI(((void *)0x55a17fUL)),
    NFS4PI(((void *)0x55a1ceUL)),
    "h",
    NFS4PI(NFS4D(0x5c595d)),
    "\000\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a295UL)),
    NFS4PI(((void *)0x55a31dUL)),
    NFS4PI(((void *)0x55a375UL)),
    "h",
    NFS4PI(NFS4D(0x5c5948)),
    "\000\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x5728adUL)),
    "\030",
    NFS4PI(NFS4D(0x5c5933)),
    "\000\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x5728b2UL)),
    "\024",
    NFS4PI(NFS4D(0x5c591f)),
    "\000\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x572853UL)),
    "\024",
    NFS4PI(NFS4D(0x5c590b)),
    "\000\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x572833UL)),
    "\020",
    NFS4PI(NFS4D(0x5c58fc)),
    "\000\000\000\000\000\000\000\000\010\000\000\000d",
    NFS4PI(NFS4D(0x5c5944)),
    "\000\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x5c5959)),
    "\000\000\000\000\010\000\000\000d",
    NFS4PI(NFS4D(0x5c5959)),
    "\377\377\377\377\001\002\004\010\020 @\200",
    NFS4PI(((void *)0x572833UL)),
    "\024",
    NFS4PI(((void *)0x572853UL)),
    "\330\377\377\377",
    NFS4PI(NFS4D(0x5ab740)),
    NFS4PI(((void *)0x572853UL)),
    "\354\377\377\377",
    NFS4PI(((void *)0x572853UL)),
    "\354\377\377\377\000\000\037\000;\000Z\000x\000\227\000\265\000\324\000"
        "\363\000\021\0010\001N\001m\001\000\000\037\000<\000[\000y\000\230\000"
        "\266\000\325\000\364\000\022\0011\001O\001n\001",
    NFS4PI(((void *)0x57f821UL)),
    "\024\000\000\000\000\000\000\000\000\001\002",
    NFS4PI(((void *)0x55a46eUL)),
    NFS4PI(((void *)0x57f821UL)),
    "\020",
    NFS4PI(NFS4D(0x5c7e18)),
    "\000\000\000\000\000\000\360\177",
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    {0, 1, 2, 3, 4, 4, 5, 6},
    0.0,
    -1.0,
    {0.0},
    {0, 2144523782, 2136525318, 2147154471, 2146707483, 2146742858, 2147450751},
    {-10893, -8563691, -1632, -4621820, -2962858, -6923428, -515, -8323076},
    NFS4PI(NFS4D(0x5912b7)),
    "\000\000\000\000\002",
    2,
    {2, 16777215, 4},
    NFS4PI(NFS4D(0x5912bb)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\002\000\000\000\000\377"
        "\000\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x5912c2)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\005\000\000\000\177\177"
        "\177\000\001\000\000\000\005",
    NFS4PI(NFS4D(0x5912c9)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\005\000\000\000\000\000"
        "\000\000\003",
    NFS4PI(NFS4D(0x5912cf)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\377\000"
        "\000\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x5912d6)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\004\000\000\000\000\000"
        "\377\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x5912dc)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\002\000\000\000\000\377"
        "\377\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x5912e3)),
    "\001\000\000\000\001\000\000\000\002\000\000\000\004",
    NFS4PI(NFS4D(0x5912ea)),
    "\001\000\000\000\002\000\000\000\002\000\000\000\002",
    NFS4PI(NFS4D(0x5912f1)),
    "\001\000\000\000\002\000\000\000\002\000\000\000\001",
    NFS4PI(NFS4D(0x5912f9)),
    "\001\000\000\000\001\000\000\000\002\000\000\000\002\000\000\000\377",
    NFS4PI(NFS4D(0x5912fe)),
    "\001\000\000\000\002\000\000\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x591304)),
    "\001\000\000\000\001\000\000\000\002\000\000\000\004",
    NFS4PI(NFS4D(0x59130c)),
    "\001\000\000\000\001\000\000\000\002\000\000\000\002",
    NFS4PI(NFS4D(0x591312)),
    "\001\000\000\000\001\000\000\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x591319)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\002\000\000\000\377\377"
        "\377\000\007\000\000\000\006",
    NFS4PI(NFS4D(0x591321)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\003\000\000\000\000\000"
        "\177\000\000\000\000\000\006",
    NFS4PI(NFS4D(0x591329)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\005\000\000\000\177\177"
        "\177\000\001\000\000\000\005",
    NFS4PI(NFS4D(0x591330)),
    "\000\000\000\000\002\000\000\000\000\000\000\000\002\000\000\000\000\377"
        "\377\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x591337)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\002\000\000\000\377\377"
        "\377\000\004",
    NFS4PI(NFS4D(0x59133b)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\005\000\000\000\177\000"
        "\000\000\003\000\000\000\002",
    NFS4PI(NFS4D(0x591343)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\001\000\000\000\000\000"
        "\377\000\002",
    NFS4PI(NFS4D(0x59134b)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\003\000\000\000\000\177"
        "\000\000\000\000\000\000\002",
    NFS4PI(NFS4D(0x591352)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\002\000\000\000\377\377"
        "\377\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x59135a)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\002\000\000\000\000\377"
        "\000\000\001",
    NFS4PI(NFS4D(0x591361)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\002\000\000\000\377\000"
        "\000\000\003\000\000\000\002",
    NFS4PI(NFS4D(0x591369)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\002\000\000\000\377\000"
        "\177\000\002",
    NFS4PI(NFS4D(0x59136d)),
    "\000\000\000\000\002\000\000\000\000\000\000\000\005\000\000\000\000\000"
        "\000\000\000\000\000\000\002",
    NFS4PI(NFS4D(0x591375)),
    "\000\000\000\000\002\000\000\000\002\000\000\000\002\000\000\000\177\177"
        "\177\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x59137c)),
    "\000\000\000\000\002\000\000\000\001\000\000\000\005\000\000\000\000\000"
        "\000\000\000\000\000\000\002",
    NFS4PI(NFS4D(0x591383)),
    "\000\000\000\000\002\000\000\000\000\000\000\000\002\000\000\000\000\377"
        "\377\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x59138b)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\005\000\000\000\000\377"
        "\377\000\004\000\000\000\003",
    NFS4PI(NFS4D(0x591390)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\002\000\000\000\177\000"
        "\000\000\001\000\000\000\003",
    NFS4PI(NFS4D(0x591398)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\003\000\000\000\000\000"
        "\177\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x5913a0)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\005",
    NFS4PI(NFS4D(0x5913a8)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\377\377"
        "\377\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x5913ae)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\002\000\000\000\177\177"
        "\177\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x5913b3)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\005\000\000\000\000\000"
        "\377\000\003",
    NFS4PI(NFS4D(0x5913b9)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\002\000\000\000\000\377"
        "\377\000\002",
    NFS4PI(NFS4D(0x5913bf)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\002\000\000\000\177\177"
        "\177\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x5913c7)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\003\000\000\000\177\000"
        "\000\000\002\000\000\000\002",
    NFS4PI(NFS4D(0x5913ce)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\002\000\000\000\377\000"
        "\177\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x5913d4)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\002",
    NFS4PI(NFS4D(0x5913dc)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\377\377"
        "\377\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x5913e4)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\004\000\000\000\177\177"
        "\177\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x5913ec)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\377\000"
        "\177\000\003",
    NFS4PI(NFS4D(0x5913f3)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\004\000\000\000\000\000"
        "\000\000\001",
    NFS4PI(NFS4D(0x5913f9)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\000\177"
        "\000\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x591400)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\002\000\000\000\000\377"
        "\000\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x591407)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\001\000\000\000\000\377"
        "\377\000\002",
    NFS4PI(NFS4D(0x59140d)),
    "\000\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\000\177"
        "\000\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x591414)),
    "\000\000\000\000\001\000\000\000\002\000\000\000\002\000\000\000\000\000"
        "\177\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x59141b)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\002\000\000\000\000\000"
        "\000\000\002\000\000\000\002",
    NFS4PI(NFS4D(0x591423)),
    "\000\000\000\000\000\000\000\000\002\000\000\000\002\000\000\000\377\377"
        "\377\000\005\000\000\000\005",
    NFS4PI(NFS4D(0x59142a)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\004\000\000\000\177\177"
        "\177\000\001\000\000\000\004",
    NFS4PI(NFS4D(0x591432)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\002\000\000\000\377\000"
        "\177\000\003",
    NFS4PI(NFS4D(0x591438)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\004\000\000\000\000\377"
        "\377\000\003\000\000\000\003",
    NFS4PI(NFS4D(0x59143f)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\002\000\000\000\000\377"
        "\000\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x591445)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\004\000\000\000\377",
    NFS4PI(NFS4D(0x59144d)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\002\000\000\000\000\000"
        "\377\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x591455)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\004\000\000\000\000\000"
        "\000\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x59145c)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\377\000"
        "\177\000\003\000\000\000\003",
    NFS4PI(NFS4D(0x591464)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\005\000\000\000\177\177"
        "\177\000\002\000\000\000\001",
    NFS4PI(NFS4D(0x59146c)),
    "\000\000\000\000\000\000\000\000\002\000\000\000\002\000\000\000\000\377"
        "\377\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x591473)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\377\000"
        "\000\000\000\000\000\000\003",
    NFS4PI(NFS4D(0x59147a)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\004\000\000\000\000\000"
        "\377\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x591480)),
    "\000\000\000\000\000\000\000\000\002\000\000\000\005\000\000\000\000\000"
        "\000\000\003",
    NFS4PI(NFS4D(0x591486)),
    "\000\000\000\000\000\000\000\000\001\000\000\000\002\000\000\000\000\177"
        "\000\000\002\000\000\000\003",
    NFS4PI(NFS4D(0x59148b)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\003\000\000\000\177\000"
        "\000\000\002",
    NFS4PI(NFS4D(0x591490)),
    "\000\000\000\000\000\000\000\000\002\000\000\000\002\000\000\000\000\000"
        "\177\000\000\000\000\000\004",
    NFS4PI(NFS4D(0x591494)),
    "\000\000\000\000\000\000\000\000\002\000\000\000\003\000\000\000\377\377"
        "\377\000\003\000\000\000\003",
    NFS4PI(NFS4D(0x59149c)),
    "\001\000\000\000\000\000\000\000\000\000\000\000\002",
    "\232\231\231\276\000\000\240B\000\000\000\000\000\000\026C\000\000\200"
        "\276\000\000\264B\315\314L=\000\000\014C\315\314L\276\000\000\310B\315"
        "\314\314=\000\000\002C\232\231\031\276\000\000\334B\232\231\031>\000\000"
        "\360B\315\314\314\275\000\000\360B\315\314L>\000\000\310B\315\314L\275"
        "\000\000\002C\000\000\200>\000\000\264B\000\000\000\000\000\000\014C\232"
        "\231\231>\000\000\240B",
    {16, 1, 17, 1, 18, 1, 20, 99, 0, 99, 28, 97, 62, 1, 60, 1, 61, 1, 63, 1, 89, 7, 36, 99, 8, 99, 34, 1, 44, 97, 127, 1, 126, 1, 72, 1, 73, 1, 74, 1, 75, 1, 76, 1, 77, 1, 78, 1, 79, 1, 64, 1, 65, 1, 66, 1, 67, 1, 68, 1, 69, 1, 70, 1, 71, 1, 80, 2, 82, 1, 16, 98, 17, 2, 18, 1, 0, 98, 16, 99, 0, 99, 32, 4, 36, 4, 40, 4, 48, 4, 44, 3, 44, 4, -1, 2, 29, 1, 30, 2, 52, 4, 57, 1, 57, 1, 57, 1, 55, 2, 57, 1, 58, 1, 59, 1, 73, 2, 51, 2, 75, 1, 53, 2, 26, 2, 49, 1, 50, 1, 60, 1, 61, 1, 62, 1, 63, 1, 76, 4, 58, 2, 64, 3, 80, 4, 105, 1, -1, 1, 109, 97, 96, 1, 97, 1, 0, 97, 3, 97, 32, 1, 34, 5, 36, 3, 40, 1, 48, 2, 52, 1, 54, 1, 64, 1, 68, 9, 80, 3, 88, 3, 96, 1, 97, 1, 98, 1, 99, 1, 100, 1, 101, 1, 102, 1, 103, 1, 104, 1, 105, 1, 27, 5, 78, 1, 60, 1, 59, 1, 56, 2},
    {16, 1, 19, 1, 18, 1, 20, 99, 0, 99, 28, 97, 62, 1, 60, 1, 61, 1, 63, 1, 89, 7, 36, 99, 8, 99, 34, 1, 44, 97, 127, 1, 126, 1, 16, 1, 17, 1, 18, 1, 19, 1, 20, 1, 21, 1, 22, 1, 23, 1, 16, 1, 17, 1, 18, 1, 19, 1, 20, 1, 21, 1, 22, 1, 23, 1, 8, 8, 54, 4, 16, 98, 17, 1, 18, 1, 0, 98, 0, 99, 0, 99, 32, 6, 38, 4, 48, 10, 48, 4, 64, 8, 64, 8, 42, 4, 72, 5, 58, 6, 52, 4, 57, 1, 57, 1, 57, 1, 80, 2, 82, 1, 83, 1, 84, 1, 73, 2, 88, 3, 75, 1, 91, 3, 106, 2, 85, 3, 94, 2, 96, 1, 97, 1, 98, 1, 100, 1, 76, 4, 58, 2, 64, 3, 80, 4, -1, 1, -1, 1, 109, 97, 96, 1, 97, 1, 0, 97, 3, 97, 32, 1, 34, 5, 36, 3, 40, 1, 48, 2, 52, 1, 54, 1, 64, 1, 68, 9, 80, 3, -1, 3, 96, 1, 97, 1, 98, 1, 99, 1, 100, 1, 101, 1, 102, 1, 103, 1, 104, 1, 105, 1, 27, 5, 78, 1, 60, 1, 59, 1, 56, 2, -1, 0, 77, 3, 24, 1, 25, 1, 26, 1, 27, 1, 28, 1, 29, 1, 30, 1, 31, 1, 42, 1, 20, 1, 66, 1, 112, 3, 21, 2, 19, 1, 32, 1, 65, 1, 96, 1, 97, 1, 98, 1, 99, 1, 100, 1, 101, 1, 102, 1, 103, 1, 104, 1, 105, 1, 85, 2, 82, 2, 81, 1, 23, 1, 125, 1, 124, 1, 115, 1, 116, 1, 108, 2, 110, 1},
    {217, 223, 316, 324, 332, 353, 355, 371},
    {20, 46, 31, 37, 38, 45, 25, 51},
    {20, 25, 31, 37, 38, 45, 46, 51},
    0x1U,
    2,
    NFS4PIA({(char *)NFS4D(0x591db0),
        (char *)NFS4D(0x591db3),
        (char *)NFS4D(0x591db6),
        (char *)NFS4D(0x591db9),
        (char *)NFS4D(0x591dbc),
        (char *)NFS4D(0x591dbf),
        (char *)NFS4D(0x591dc2),
        (char *)NFS4D(0x591dc5),
        (char *)NFS4D(0x591dc8),
        (char *)NFS4D(0x591dcb),
        (char *)NFS4D(0x591dce),
        (char *)NFS4D(0x591dd1)}),
    NFS4PIA({(char *)NFS4D(0x591dd4),
        (char *)NFS4D(0x591dd6),
        (char *)NFS4D(0x591dd8),
        (char *)NFS4D(0x591dda),
        (char *)NFS4D(0x591ddc),
        (char *)NFS4D(0x591dde),
        (char *)NFS4D(0x591de0)}),
    NFS4PIA({(char *)NFS4D(0x591de2),
        (char *)NFS4D(0x591de4),
        (char *)NFS4D(0x591de6),
        (char *)NFS4D(0x591de8),
        (char *)NFS4D(0x591dea),
        (char *)NFS4D(0x591dec),
        (char *)NFS4D(0x591dee)}),
    {-0.6000000238418579, -0.20000000298023224, 0.30000001192092896, 1.2000000476837158},
    "\000\000\000\000\000\000\310B",
    1,
    1,
    "\000\000\024\000\000\000\000\000 \0000\000@\000@\000n\000\202\000\001"
        "\000\021\000!\0001\000A\000A\000\271\000\274\000\002\000\022\000\042\000"
        "2\000B\000B\000\354\000\004\001\003\000\023\000#\0003\000C\000C\0001\001"
        ">\001\004\000\004\000$\0004\000D\000D\000h\002j\002\006\000\006\000&\000"
        "6\000F\000F\000x\002~\002\007\000\027\000'\0007\000G\000G\000\177\002"
        "\220\002\010\000\030\000(\0008\000H\000H\000\221\002\226\002\007\000\027"
        "\000'\0007\000G\000G\000&\003G\003\011\000\031\000)\0009\000I\000I\000"
        "\277\003\317\003\012\000\032\000*\000:\000J\000J\000\336\003\001\004\013"
        "\000\013\000+\000;\000K\000K\000%\0042\004\000\000\000\000 \0000\000@"
        "\000@",
    "-\0008\000\000\000\000\000 \0000\000@\000@\000F\000L\000\000\000\000\000"
        " \0000\000@\000@\000\274\000\277\000\001\000\021\000!\0001\000A\000A\000"
        "\372\000\004\001\002\000\022\000\042\0002\000B\000B\0000\001T\001\003"
        "\000\023\000#\0003\000C\000C\000\340\001\343\001\004\000\024\000$\0004"
        "\000D\000D\000L\002X\002\005\000\025\000%\0005\000E\000E\000\224\002\232"
        "\002\006\000\006\000&\0006\000F\000F\000\262\002\273\002\002\000\022\000"
        "\042\0002\000B\000B\000\351\002\007\003\012\000\032\000*\000:\000J\000J"
        "\000\032\003O\003\007\000\027\000'\0007\000G\000G\000W\003\216\003\010"
        "\000\030\000(\0008\000H\000H\000\217\003\266\003\011\000\031\000)\0009"
        "\000I\000I",
    "\004\000\010\000\000\000\000\000 \0000\000@\000@\000#\000@\000\001\000"
        "\001\000!\0001\000A\000A\000A\000\202\000\012\000\032\000*\000:\000J\000"
        "J\000\240\000^\001\003\000\023\000#\0003\000C\000C\000n\001\304\001\004"
        "\000\024\000$\0004\000D\000D\0009\002<\002\005\000\025\000%\0005\000E"
        "\000E\000\251\002\252\002\006\000\026\000&\0006\000F\000F\000\307\002"
        "\347\002\007\000\027\000'\0007\000G\000G\000k\003y\003\010\000\010\000("
        "\0008\000H\000H\000z\003\235\003\011\000\031\000)\0009\000I\000I\000*"
        "\004-\004\006\000\026\000&\0006\000F\000F",
    "\001\000\002\000\000\000\000\000 \0000\000@\000@\000^\000`\000\001\000"
        "\001\000!\0001\000A\000A\000\242\000\243\000\002\000\002\000\042\0002"
        "\000B\000B\000\252\000,\001\003\000\023\000#\0003\000C\000C\0001\0015"
        "\001\004\000\004\000$\0004\000D\000D\000\321\001\332\001\005\000\025\000"
        "%\0005\000E\000E\000\077\002Q\002\006\000\026\000&\0006\000F\000F\000"
        "\265\002\305\002\007\000\027\000'\0007\000G\000G",
    " \000J\000\000\000\020\000 \0000\000@\000@\000t\000\236\000\001\000\021"
        "\000!\0001\000A\000A\000\371\000-\001\002\000\034\000\042\0002\000B\000B"
        "\000J\001N\001\001\000\021\000!\0001\000A\000A\000\134\001\252\001\003"
        "\000\003\000#\0003\000C\000C\000\003\002\030\002\004\000\004\000$\0004"
        "\000D\000D\000\031\002\032\002\005\000\025\000%\0005\000E\000E\000\034"
        "\002A\002\004\000\004\000$\0004\000D\000D\000s\002\320\002\006\000\026"
        "\000&\0006\000F\000F\000\377\002\021\003\007\000\027\000'\0007\000G\000G",
    "\021\000-\000\000\000\020\000 \0000\000@\000@\000v\000x\000\001\000\001"
        "\000!\0001\000A\000A\000\011\001\023\001\002\000\022\000\042\0002\000B"
        "\000B\000J\001\216\001\003\000\023\000#\0003\000C\000C\000:\002s\002\004"
        "\000\024\000$\0004\000D\000D\000}\002\221\002\005\000\005\000%\0005\000E"
        "\000E\000\301\002\346\002\006\000\026\000&\0006\000F\000F\000\370\002"
        "\375\002\007\000\027\000'\0007\000G\000G\0002\0035\003\010\000\030\000("
        "\0008\000H\000H\000\254\003\371\003\011\000\031\000)\0009\000I\000I",
    "\032\000\233\000\011\000\031\000)\0009\000I\000I\000\234\000\245\000\000"
        "\000\020\000 \0000\000@\000@\000\246\000\335\000\011\000\031\000)\0009"
        "\000I\000I\000\336\000\004\001\002\000\022\000\042\0002\000B\000B\000"
        "\010\001\022\001\003\000\023\000#\0003\000C\000C\000m\001\240\001\004"
        "\000\024\000$\0004\000D\000D\000!\002'\002\005\000\005\000%\0005\000E"
        "\000E\000\225\002\226\002\006\000\026\000&\0006\000F\000F\000\247\002"
        "\301\002\007\000\027\000'\0007\000G\000G\000e\003m\003\001\000\001\000!"
        "\0001\000A\000A\000\222\003\241\003\010\000\030\000(\0008\000H\000H",
    "\253\000\340\000C\000C\000C\000C\000c\000c\000\012\001\022\001B\000B\000"
        "B\000B\000b\000b\000B\001U\001@\000@\000@\000@\000`\000`\000\231\001\242"
        "\001H\000H\000h\000h\000\377\377\377\377\325\001\353\001A\000A\000A\000A"
        "\000a\000a\000\354\001+\002E\000e\000E\000e\000\377\377\377\377,\002>"
        "\002A\000A\000A\000A\000a\000a\000Z\002f\002F\000F\000f\000f\000\377\377"
        "\377\377n\002t\002G\000G\000g\000g\000\377\377\377\377\233\002\274\002I"
        "\000I\000i\000i\000\377\377\377\377l\003\217\003D\000D\000D\000D\000d"
        "\000d",
    "\253\000\340\000C\000C\000C\000C\000c\000c\000\012\001\022\001B\000B\000"
        "B\000B\000b\000b\000,\001P\001K\000K\000k\000k\000\377\377\377\377a\001m"
        "\001L\000L\000l\000l\000\377\377\377\377\177\001\213\001M\000M\000m\000m"
        "\000\377\377\377\377\220\001\226\001N\000N\000n\000n\000\377\377\377\377"
        "\327\001\375\001O\000O\000O\000O\000o\000o\000S\002a\002P\000P\000P\000P"
        "\000p\000p\000\027\003U\003Q\000Q\000Q\000Q\000q\000q\000\375\003%\004G"
        "\000G\000g\000g\000\377\377\377\377W\004t\004I\000I\000i\000i\000\377"
        "\377\377\377\035\005K\005D\000D\000D\000D\000d\000d",
    "\000\000\007\000C\000c\000C\000c\000\377\377\377\377\010\000\020\000B"
        "\000b\000B\000b\000\377\377\377\377\021\000\031\000G\000g\000G\000g\000"
        "\377\377\377\377\032\000d\000I\000I\000i\000i\000\377\377\377\377e\000{"
        "\000J\000j\000J\000j\000\377\377\377\377|\000\237\000I\000I\000i\000i"
        "\000\377\377\377\377\240\000\251\000D\000d\000D\000d\000\377\377\377\377"
        "\252\000\262\000K\000K\000k\000k\000\377\377\377\377\322\000:\001L\000L"
        "\000l\000l\000\377\377\377\377j\001\275\001M\000M\000m\000m\000\377\377"
        "\377\377\276\001\303\001E\000E\000e\000e\000\377\377\377\377'\002/\002Z"
        "\000Z\000z\000z\000\377\377\377\377`\002\201\002O\000O\000o\000o\000\377"
        "\377\377\377\261\002\265\002P\000P\000p\000p\000\377\377\377\377\344\002"
        "\015\003A\000A\000a\000a\000\377\377\377\377U\003\260\003Q\000Q\000q\000"
        "q\000\377\377\377\377\311\003\324\003@\000@\000@\000@\000`\000`\000%\004"
        "*\004R\000R\000r\000r\000\377\377\377\377O\004\324\004N\000N\000n\000n"
        "\000\377\377\377\377\323\004\332\004S\000S\000s\000s\000\377\377\377\377"
        ">\005F\005T\000T\000t\000t\000\377\377\377\377\206\005\221\005F\000F\000"
        "f\000f\000\377\377\377\377",
    "\000\000\007\000C\000c\000C\000c\000\377\377\377\377\010\000\020\000B"
        "\000b\000B\000b\000\377\377\377\377\021\000\031\000G\000g\000G\000g\000"
        "\377\377\377\377\032\000d\000I\000I\000i\000i\000\377\377\377\377e\000{"
        "\000J\000j\000J\000j\000\377\377\377\377|\000\237\000I\000I\000i\000i"
        "\000\377\377\377\377\240\000\251\000D\000d\000D\000d\000\377\377\377\377"
        "\252\000\262\000K\000K\000k\000k\000\377\377\377\377\322\000:\001L\000L"
        "\000l\000l\000\377\377\377\377j\001\275\001M\000M\000m\000m\000\377\377"
        "\377\377\276\001\303\001E\000E\000e\000e\000\377\377\377\377\345\001\275"
        "\002X\000X\000x\000x\000\377\377\377\377\276\002\210\003Y\000y\000Y\000y"
        "\000\377\377\377\377\211\003\220\003Z\000Z\000z\000z\000\377\377\377\377"
        "\307\003 \004W\000W\000w\000w\000\377\377\377\377!\004:\004[\000[\000{"
        "\000{\000\377\377\377\377;\004\317\005\134\000\134\000|\000|\000\377\377"
        "\377\377\320\005\027\006T\000T\000t\000t\000\377\377\377\377W\006c\006F"
        "\000F\000f\000f\000\377\377\377\377",
    "\000\000\001\000N\000N\000n\000n\000\377\377\377\377&\000B\000@\000@\000"
        "`\000`\000\377\377\377\377C\000x\000H\000H\000h\000h\000\377\377\377\377"
        "y\000\203\000I\000I\000i\000i\000\377\377\377\377\355\000R\001C\000C\000"
        "c\000c\000\377\377\377\377W\001w\001K\000K\000k\000k\000\377\377\377\377"
        "\304\001\371\001A\000A\000a\000a\000\377\377\377\377\216\002\271\002B"
        "\000B\000b\000b\000\377\377\377\377\335\002\364\002D\000D\000d\000d\000"
        "\377\377\377\377\004\003v\003L\000L\000l\000l\000\377\377\377\377\241"
        "\003*\004F\000F\000f\000f\000\377\377\377\377\202\004\245\004M\000M\000m"
        "\000m\000\377\377\377\377\246\004\305\004G\000G\000g\000g\000\377\377"
        "\377\377\010\005\036\005O\000O\000o\000o\000\377\377\377\377*\005,\005N"
        "\000N\000n\000n\000\377\377\377\377",
    "\000\000\001\000N\000N\000n\000n\000\377\377\377\377&\000B\000@\000@\000"
        "`\000`\000\377\377\377\377C\000x\000H\000H\000h\000h\000\377\377\377\377"
        "y\000\203\000I\000I\000i\000i\000\377\377\377\377\265\000\340\000R\000R"
        "\000r\000r\000\377\377\377\377\377\000\034\001S\000S\000s\000s\000\377"
        "\377\377\377<\001i\001T\000T\000t\000t\000\377\377\377\377\302\001\362"
        "\001U\000U\000u\000u\000\377\377\377\3770\002\322\002V\000V\000v\000v"
        "\000\377\377\377\377\352\002X\003Q\000Q\000q\000q\000\377\377\377\377Y"
        "\003\210\003W\000W\000w\000w\000\377\377\377\377\211\003\336\003Q\000Q"
        "\000q\000q\000\377\377\377\377\337\003\357\003X\000X\000x\000x\000\377"
        "\377\377\377\016\004\236\004F\000F\000f\000f\000\377\377\377\377\360\004"
        "\022\005M\000M\000m\000m\000\377\377\377\377\023\005/\005G\000G\000g\000"
        "g\000\377\377\377\377v\005\212\005O\000O\000o\000o\000\377\377\377\377"
        "\230\005\231\005N\000N\000n\000n\000\377\377\377\377",
    "\000\000*\000A\000A\000A\000A\000a\000a\000O\002\213\002D\000D\000D\000D"
        "\000d\000d\000\214\002\241\002C\000c\000C\000c\000\377\377\377\377\242"
        "\002\254\002E\000e\000E\000e\000\377\377\377\377\255\002\367\002C\000c"
        "\000C\000c\000\377\377\377\377\370\002\014\003F\000f\000F\000f\000\377"
        "\377\377\377\015\0032\003C\000c\000C\000c\000\377\377\377\3773\003F\003G"
        "\000g\000G\000g\000\377\377\377\377G\003y\003C\000c\000C\000c\000\377"
        "\377\377\3773\003F\003@\000a\000@\000a\000\377\377\377\377\217\003\260"
        "\003C\000c\000C\000c\000\377\377\377\377\261\003\336\003H\000H\000h\000h"
        "\000\377\377\377\377\032\004-\004I\000I\000i\000i\000\377\377\377\377"
        "\221\004\354\004J\000J\000J\000J\000j\000j\000*\005r\005B\000B\000b\000b"
        "\000\377\377\377\377",
    "\000\000*\000A\000A\000A\000A\000a\000a\000O\002\213\002D\000D\000D\000D"
        "\000d\000d\000\214\002\241\002C\000c\000C\000c\000\377\377\377\377\242"
        "\002\254\002E\000e\000E\000e\000\377\377\377\377\255\002\011\003C\000c"
        "\000C\000c\000\377\377\377\377\012\003$\003M\000m\000M\000m\000\377\377"
        "\377\377%\003\254\003C\000c\000C\000c\000\377\377\377\3779\004s\004N\000"
        "N\000N\000N\000n\000n\000\272\004\375\004O\000O\000o\000o\000\377\377"
        "\377\377\006\005\224\005P\000P\000p\000p\000\377\377\377\377\267\005\310"
        "\005Q\000Q\000Q\000Q\000q\000q\000\017\006`\006B\000B\000b\000b\000\377"
        "\377\377\377",
    "\000\000M\000A\000A\000a\000a\000\377\377\377\377v\000\262\000B\000B\000"
        "b\000b\000\377\377\377\377\316\000\325\000H\000H\000h\000h\000\377\377"
        "\377\377\326\000\337\000C\000C\000c\000c\000\377\377\377\377\340\000\021"
        "\001J\000j\000J\000j\000\377\377\377\377\022\001,\001C\000C\000c\000c"
        "\000\377\377\377\377^\001\177\001L\000L\000l\000l\000\377\377\377\377"
        "\226\001\243\001K\000K\000k\000k\000\377\377\377\377\244\001\255\001D"
        "\000d\000D\000d\000\377\377\377\377\256\001\274\001K\000K\000k\000k\000"
        "\377\377\377\377\275\001\300\001F\000f\000F\000f\000\377\377\377\377\301"
        "\001\305\001R\000r\000R\000r\000\377\377\377\377\306\001\323\001K\000K"
        "\000k\000k\000\377\377\377\377\324\001\331\001G\000g\000G\000g\000\377"
        "\377\377\377\332\001\346\001K\000K\000k\000k\000\377\377\377\377\347\001"
        "\353\001T\000t\000T\000t\000\377\377\377\377\354\001\373\001K\000K\000k"
        "\000k\000\377\377\377\377\374\001k\002I\000I\000i\000i\000\377\377\377"
        "\377\262\002\345\002M\000M\000m\000m\000\377\377\377\377\006\003)\003S"
        "\000S\000s\000s\000\377\377\377\377>\003F\003N\000N\000n\000n\000\377"
        "\377\377\377d\003\177\003O\000O\000o\000o\000\377\377\377\377\237\003"
        "\300\003P\000P\000p\000p\000\377\377\377\377\316\003`\004Q\000Q\000q\000"
        "q\000\377\377\377\377a\004\304\004@\000@\000`\000`\000\377\377\377\377"
        "\305\004\315\004A\000A\000a\000a\000\377\377\377\377",
    " ",
    " ",
    0x20U,
    1,
    -1,
    NFS4PIA({((void *)racesnd_ambient_track_00),
        ((void *)racesnd_ambient_track_01),
        ((void *)racesnd_ambient_track_02),
        ((void *)racesnd_ambient_track_03),
        ((void *)racesnd_ambient_track_04),
        ((void *)racesnd_ambient_track_05),
        ((void *)racesnd_ambient_track_06),
        ((void *)racesnd_ambient_track_07),
        ((void *)racesnd_ambient_track_08),
        ((void *)racesnd_ambient_track_09),
        ((void *)racesnd_ambient_track_10),
        ((void *)racesnd_ambient_track_11),
        ((void *)racesnd_ambient_track_12),
        ((void *)racesnd_ambient_track_13),
        ((void *)racesnd_ambient_track_14),
        ((void *)racesnd_ambient_track_15),
        ((void *)racesnd_ambient_track_16),
        ((void *)racesnd_ambient_track_17),
        ((void *)racesnd_ambient_track_18)}),
    "\026\003\000\000+\003\000\000\077\003\000\000\077\003\000\000\020\000"
        "\000\000\000\000\000\000\177\000\000\000\000\000\000\000\000\000\000\000"
        "\017\000\000\000\036\000\000\000\020\000\000\000\000\000\000\000\177\000"
        "\000\000\011\001\000\000\030\001\000\000(\001\000\0006\001\000\000\020"
        "\000\000\000\001\000\000\000\177\000\000\000\311\001\000\000\335\001\000"
        "\000\350\001\000\000\374\001\000\000\020\000\000\000\377\377\377\377\177"
        "\000\000\000\377\377\377\377\230\003\000\000\242\003\000\000\267\003\000"
        "\000\267\003\000\000\020\000\000\000\000\000\000\000\177\000\000\000\000"
        "\000\000\000\000\000\000\000\017\000\000\000\024\000\000\000\020\000\000"
        "\000\000\000\000\000\177\000\000\000\024\000\000\000\031\000\000\000#"
        "\000\000\000(\000\000\000\020\000\000\000\001\000\000\000\177\000\000"
        "\000m\001\000\000s\001\000\000}\001\000\000\201\001\000\000\020\000\000"
        "\000\000\000\000\000\177\000\000\000N\002\000\000Y\002\000\000]\002\000"
        "\000g\002\000\000\020\000\000\000\001\000\000\000\177\000\000\000\337"
        "\002\000\000\351\002\000\000\365\002\000\000\377\002\000\000\020\000\000"
        "\000\377\377\377\377\177\000\000\000k\003\000\000r\003\000\000}\003\000"
        "\000\177\003\000\000\020\000\000\000\001\000\000\000\177\000\000\000\377"
        "\377\377\377K\003\000\000`\003\000\000o\003\000\000o\003\000\000\020\000"
        "\000\000\377\377\377\377\177\000\000\000\000\000\000\000\000\000\000\000"
        "\016\000\000\000\031\000\000\000\020\000\000\000\377\377\377\377\177\000"
        "\000\000(\000\000\0001\000\000\000\077\000\000\000I\000\000\000\020\000"
        "\000\000\000\000\000\000\177\000\000\000r\001\000\000\203\001\000\000"
        "\226\001\000\000\244\001\000\000\020\000\000\000\377\377\377\377\177\000"
        "\000\0005\002\000\000B\002\000\000V\002\000\000b\002\000\000\020\000\000"
        "\000\001\000\000\000\177\000\000\000\363\002\000\000\373\002\000\000\016"
        "\003\000\000\026\003\000\000\020\000\000\000\377\377\377\377\177\000\000"
        "\000\377\377\377\377\274\002\000\000\306\002\000\000\344\002\000\000\356"
        "\002\000\000\000\000\000\000\000\000\000\000\177\000\000\000\352\001\000"
        "\000\357\001\000\000g\002\000\000l\002\000\000\001\000\000\000\000\000"
        "\000\000Z\000\000\000\377\377\377\377\000\000\000\000\012\000\000\000Z"
        "\000\000\000d\000\000\000\000\000\000\000\000\000\000\000\177\000\000"
        "\000\134\003\000\000f\003\000\000\242\003\000\000\252\003\000\000\000"
        "\000\000\000\000\000\000\000\177\000\000\000,\001\000\0001\001\000\000"
        "\275\001\000\000\302\001\000\000\001\000\000\000\000\000\000\000\177\000"
        "\000\0000\002\000\000:\002\000\000I\002\000\000X\002\000\000\002\000\000"
        "\000\000\000\000\000\177\000\000\000\377\377\377\377\021\003\000\000\033"
        "\003\000\000W\003\000\000a\003\000\000\000\000\000\000\000\000\000\000Z"
        "\000\000\000\246\000\000\000\252\000\000\000\315\000\000\000\322\000\000"
        "\000\003\000\000\000\000\000\000\000\177\000\000\000P\000\000\000S\000"
        "\000\000s\000\000\000u\000\000\000\005\000\000\000\000\000\000\000\177"
        "\000\000\000\217\000\000\000\222\000\000\000\224\000\000\000\230\000\000"
        "\0003\000\000\000\377\377\377\377\177\000\000\000v\000\000\000y\000\000"
        "\000|\000\000\000\177\000\000\0003\000\000\000\377\377\377\377\177\000"
        "\000\000F\000\000\000I\000\000\000K\000\000\000N\000\000\0003\000\000"
        "\000\377\377\377\377\177\000\000\000\233\000\000\000\235\000\000\000\242"
        "\000\000\000\245\000\000\0008\000\000\000\000\000\000\000\177\000\000"
        "\000\377\377\377\377\243\002\000\000\252\002\000\000\274\002\000\000\301"
        "\002\000\000\013\000\000\000\377\377\377\377\177\000\000\000\177\002\000"
        "\000\203\002\000\000\211\002\000\000\215\002\000\000\014\000\000\000\001"
        "\000\000\000\177\000\000\000\377\377\377\377\012\000\000\000\024\000\000"
        "\000\334\000\000\000\346\000\000\000 \000\000\000\000\000\000\000\177"
        "\000\000\000\220\001\000\000\232\001\000\000v\002\000\000\200\002\000"
        "\000 \000\000\000\000\000\000\000\177\000\000\000q\001\000\000v\001\000"
        "\000|\001\000\000\201\001\000\0003\000\000\000\377\377\377\377\177\000"
        "\000\000b\001\000\000h\001\000\000l\001\000\000r\001\000\0004\000\000"
        "\000\377\377\377\377\177\000\000\000\377\377\377\377\025\004\000\000\032"
        "\004\000\0002\004\000\0002\004\000\000\011\000\000\000\377\377\377\377"
        "\177\000\000\000\000\000\000\000\000\000\000\000\025\000\000\000\036\000"
        "\000\000\011\000\000\000\377\377\377\377\177\000\000\000>\003\000\000H"
        "\003\000\000\266\003\000\000\273\003\000\0000\000\000\000\377\377\377"
        "\377\177\000\000\000\312\003\000\000\316\003\000\000\362\003\000\000\006"
        "\004\000\0000\000\000\000\377\377\377\377\177\000\000\000J\001\000\000O"
        "\001\000\000:\002\000\000D\002\000\000\027\000\000\000\000\000\000\000"
        "\177\000\000\000g\002\000\000j\002\000\000y\002\000\000y\002\000\000\002"
        "\000\000\000\001\000\000\000\177\000\000\000z\002\000\000z\002\000\000}"
        "\002\000\000\201\002\000\000\002\000\000\000\000\000\000\000\177\000\000"
        "\000\212\002\000\000\220\002\000\000\226\002\000\000\226\002\000\000\002"
        "\000\000\000\000\000\000\000\177\000\000\000\227\002\000\000\227\002\000"
        "\000\242\002\000\000\247\002\000\000\002\000\000\000\001\000\000\000\177"
        "\000\000\000\250\002\000\000\262\002\000\000%\003\000\000/\003\000\000"
        "\030\000\000\000\000\000\000\000\177\000\000\000\010\004\000\000\014\004"
        "\000\000\022\004\000\000\024\004\000\000F\000\000\000\001\000\000\000"
        "\177\000\000\000\377\377\377\377A\000\000\000K\000\000\000L\000\000\000V"
        "\000\000\000\010\000\000\000\001\000\000\000\177\000\000\000A\000\000"
        "\000K\000\000\000L\000\000\000V\000\000\000\011\000\000\000\001\000\000"
        "\000\177\000\000\000\241\000\000\000\253\000\000\000\262\000\000\000\274"
        "\000\000\000\001\000\000\000\000\000\000\000\177\000\000\000\303\000\000"
        "\000\315\000\000\000\337\000\000\000\351\000\000\000\001\000\000\000\000"
        "\000\000\000\177\000\000\000F\002\000\000Z\002\000\000`\002\000\000t\002"
        "\000\000\001\000\000\000\001\000\000\000\177\000\000\000l\002\000\000"
        "\217\002\000\000\334\002\000\000\370\002\000\000\002\000\000\000\377\377"
        "\377\377\177\000\000\000\377\377\377\377\316\004\000\000\330\004\000\000"
        "<\005\000\000B\005\000\000\000\000\000\000\001\000\000\000\177\000\000"
        "\000B\005\000\000H\005\000\000Z\005\000\000d\005\000\000\000\000\000\000"
        "\001\000\000\000\177\000\000\000\377\377\377\377\310\000\000\000\342\000"
        "\000\000\036\001\000\0006\001\000\000\007\000\000\000\001\000\000\000"
        "\177\000\000\000\260\004\000\000\302\004\000\000\315\004\000\000\315\004"
        "\000\000\004\000\000\000\001\000\000\000\177\000\000\000\000\000\000\000"
        "\000\000\000\000F\000\000\000Z\000\000\000\004\000\000\000\001\000\000"
        "\000\177\000\000\000t\000\000\000~\000\000\000\261\000\000\000\276\000"
        "\000\000\004\000\000\000\001\000\000\000\177\000\000\000\377\377\377\377"
        "\031\000\000\000-\000\000\000A\000\000\000K\000\000\000\003\000\000\000"
        "\001\000\000\000\177\000\000\000J\001\000\000V\001\000\000t\001\000\000~"
        "\001\000\000\004\000\000\000\001\000\000\000\177\000\000\000\216\003\000"
        "\000\242\003\000\000*\004\000\000>\004\000\000\011\000\000\000\377\377"
        "\377\377\177\000\000\000\377\377\377\377\000\000\000\000\012\000\000\000"
        "\206\001\000\000\220\001\000\000\013\000\000\000\000\000\000\000\177\000"
        "\000\000\232\001\000\000\251\001\000\000\275\001\000\000\314\001\000\000"
        "\001\000\000\000\001\000\000\000\177\000\000\000\013\004\000\000\032\004"
        "\000\000.\004\000\000=\004\000\000\004\000\000\000\000\000\000\000\177"
        "\000\000\000x\005\000\000\202\005\000\000\276\005\000\000\310\005\000"
        "\000\013\000\000\000\000\000\000\000\177\000\000\000\377\377\377\3771"
        "\001\000\0006\001\000\000J\001\000\000O\001\000\000\014\000\000\000\001"
        "\000\000\000\177\000\000\000%\004\000\000H\004\000\000\225\004\000\000"
        "\261\004\000\000\001\000\000\000\377\377\377\377\177\000\000\000\377\377"
        "\377\377\023\006\000\000\042\006\000\000=\006\000\000T\006\000\000\000"
        "\000\000\000\001\000\000\000\177\000\000\000\377\377\377\377\031\000\000"
        "\000-\000\000\000A\000\000\000K\000\000\000\003\000\000\000\001\000\000"
        "\000\177\000\000\000V\002\000\000`\002\000\000\276\002\000\000\313\002"
        "\000\000\013\000\000\000\000\000\000\000\177\000\000\000\337\002\000\000"
        "\360\002\000\000\331\003\000\000\350\003\000\000\020\000\000\000\001\000"
        "\000\000\177\000\000\000\374\003\000\000\015\004\000\000\230\004\000\000"
        "\246\004\000\000\011\000\000\000\377\377\377\377\177\000\000\000\377\377"
        "\377\377",
    NFS4PIA({(int *)NFS4D(0x5adf28),
        (int *)NFS4D(0x5ae0dc),
        (int *)NFS4D(0x5ae150),
        (int *)NFS4D(0x5adf64),
        (int *)NFS4D(0x5adfd8),
        (int *)NFS4D(0x5ae0a0)}),
    {0},
    NFS4PI(NFS4D(0x5add40)),
    NFS4PI(NFS4D(0x5ade7c)),
    NFS4PI(NFS4D(0x5addb4)),
    NFS4PI(NFS4D(0x5ae288)),
    NFS4PI(NFS4D(0x5ae334)),
    NFS4PI(NFS4D(0x5ae3e4)),
    NFS4PI(NFS4D(0x5ae43c)),
    NFS4PI(NFS4D(0x5ae4b0)),
    NFS4PI(NFS4D(0x5ae4ec)),
    NFS4PI(NFS4D(0x5ae50c)),
    {0},
    NFS4PI(NFS4D(0x5ae370)),
    -1,
    -1026257,
    756110,
    {-56072903},
    NFS4PI(NFS4D(0x5cef84)),
    "\000\000\000\000P\000\377\377\000\000\000\000\000\000\377\377\377\377"
        "\000\000\000\000Q\000\377\377\000\000\000\000\000\000\377\377\377\377d"
        "\000\340\377@\000V\001\134\001\270\001\275\001\374\377\377\377d\000 \000"
        "C\000V\001\134\001\270\001\275\001\374\377\277\377\000\000\000\000T\000"
        "\377\377\000\000\000\000\000\000\377\377\377\377\000\000\000\000U\000"
        "\377\377\000\000\000\000\000\000\377\377\377\377d\000\340\377@\000\356"
        "\002\370\002^\003f\003\374\377\377\377d\000 \000C\000\356\002\370\002^"
        "\003f\003\374\377\277\377\000\000\000\000V\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000W\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000R\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000P\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000Q\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000R\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000S\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000T\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000U\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000V\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000W\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000X\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000Y\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000Z\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000[\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377d\000\000\000\022\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377d\000\000\000\022\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377d\000\000\000\022\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377d\000\000\000\022\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000`\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377,\001\000\000\037\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\372\000\340\377\006\000\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000\377\377\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000\377\377\377\377\000\000\000\000"
        "\000\000\377\377\377\377\000\000\000\000\377\377\377\377\000\000\000\000"
        "\000\000\377\377\377\377d\000\000\000P\000\377\377\000\000\000\000\000"
        "\000\377\377\377\377d\000\000\000Q\000\377\377\000\000\000\000\000\000"
        "\377\377\377\377\372\000\000\000\006\000\377\377\000\000\000\000\000\000"
        "\377\377\377\377d\000\000\000R\000\377\377\000\000\000\000\000\000\377"
        "\377\377\377\372\000\000\000\003\000\377\377\000\000\000\000\000\000\377"
        "\377\377\377\220\001\000\000\006\000\377\377\000\000\000\000\000\000\377"
        "\377\377\377\372\000\000\000\001\000\260\000\264\000~\007z\007\000\000"
        "\002\000\310\000\000\000\001\000<\000@\000\260\007\254\007\000\000\002"
        "\000\364\001\000\000\006\000\377\377\204\003\000\012\034#\376\377\371"
        "\377\257\000\000\000\015\000\377\377\000\000\000\000\000\000\377\377\377"
        "\377d\000\000\000\000\000\377\377\200\000\000\000\000\000\375\377\000"
        "\000d\000\000\000\000\000\377\377\200\000\000\000\000\000\375\377",
    {0},
    NFS4PI(NFS4D(0x5ae5e4)),
    {0},
    NFS4PI(NFS4D(0x5ae6aa)),
    {0},
    {0},
    NFS4PI(NFS4D(0x5ae7dc)),
    {0},
    NFS4PI(NFS4D(0x5ae890)),
    {0},
    NFS4PI(NFS4D(0x5ae7ee)),
    NFS4PI(NFS4D(0x5ae8c6)),
    NFS4PI(NFS4D(0x5ae8ea)),
    NFS4PI(NFS4D(0x5ae836)),
    "\000\000\000\0007@P@FK@7<F@@@@@",
    99,
    64,
    {75, 75, 75, 75, 75, 75, 75, 75, 75, 75, 75, 63, 63, 75, 75, 75, 45, 75, 75},
    {70, 100, 100, 105, 85, 90, 65, 90, 80, 70, 70, 70, 65, 80, 70, 70, 85, 70, 80, 70, 90, 90, 50, 75, 100, 100, 70, 70, 70, 70, 70, 95, 70, 70, 70, 70, 85, 80, 90, 70, 70, 80, 70, 70, 70, 70, 70, 70, 70, 70},
    {70, 50, 80, 100, 75, 65, 70, 60, 80, 70, 70, 70, 60, 50, 60, 70, 90, 70, 40, 65, 75, 70, 50, 65, 70, 85, 70, 70, 70, 70, 70, 60, 65, 70, 70, 40, 80, 60, 50, 70, 70, 60, 60, 70, 70, 70, 70, 70, 70, 70},
    {0, 1, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 22, 3, 3, 3, 3, 2, 2, 2, 2, 3, 1, 1, 1, 1, 2, 3, 3, 3, 3, 3, 5, 5},
    4,
    1,
    "\001",
    1,
    1,
    127,
    127,
    {1, 168231680, 370348045, 522001176, 656745249, 774712105, 892547632, 976828214, 1061043516, 1145258561, 1212630597, 1280002633, 1347374669, 1414746705, 1465275732, 1515804760, 1566333787, 1616862814, 1650614624, 1701078115, 1734829669, 1785292904, 1818979178, 1852665196, 1886351214, 1920037232, 1953723250, 1987409268, 2004318070, 2038003832, 2071624314, 2105310331, 2138996093, 127, 0, 504171791, 4601640, 504631053, 4601640, 571280655, 4601640, 505285901, 4601640, 571280653, 4601640},
    NFS4PIA({(unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec98),
        (unsigned char *)NFS4D(0x5aec90),
        (unsigned char *)NFS4D(0x5aecb0),
        (unsigned char *)NFS4D(0x5aec90),
        (unsigned char *)NFS4D(0x5aeca0),
        (unsigned char *)NFS4D(0x5aec90),
        (unsigned char *)NFS4D(0x5aecb0),
        (unsigned char *)NFS4D(0x5aec90),
        (unsigned char *)NFS4D(0x5aeca0),
        (unsigned char *)NFS4D(0x5aeca8)}),
    {0},
    "\014\017\012\015\020\016\013\000\000\000\000\001\002\003\000\001\002\003"
        "\010",
    "\014\017\012\015\020\016\013\021\021\021\000\001\002\003\004\005\006\007"
        "\010",
    NFS4PIA({(char *)NFS4D(0x59254d),
        (char *)NFS4D(0x592551),
        (char *)NFS4D(0x592555),
        (char *)NFS4D(0x592559),
        (char *)NFS4D(0x59255d),
        (char *)NFS4D(0x592561),
        (char *)NFS4D(0x592565)}),
    {0xf0U, 0xf0U, 0xf0U, 0xf0U, 0xf0U, 0xf0U},
    {0x78U, 0x78U, 0x78U, 0x78U, 0x78U, 0x78U},
    "\000\003\007\012\015\020\023\026\030\033\035\037!#%')+-.0235679:<=>\077A"
        "BCDEFGHIJKLMNOPQRSTTUVWXXYZ[[\134]^^_``abbcddeefgghhijjkkllmmnnooppqqrrs"
        "sttuuvvwwwxxyyzzz{{||}}}~\177\177",
    "\376\377\377\377\017\000\000\000\014\000\000\000\004\000\000\000\000\000"
        "\000\000\000\000\200\077\000\000\200\077\000\000\200\077\000\000\000@"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\220\276\000\000"
        "\000\000\000\000\000\000\000\000\200\077\000\000\000\000\012\327#<\000"
        "\000\000\000\000\000\000\000\377\377\377\377\377\377\000\177\000\000\000"
        "\000\001\000\000\000\001\000\000\000\000\000\310B",
    NFS4PI(NFS4D(0x87f610)),
    {0},
    "\377\377\377\377\001\000\000\0000\000\000\000\010\000\000\000\000\000"
        "\000\000\000\000\200\077\000\000@@\000\000\000\000\000\000\000\077\000"
        "\000\000\000\000\000\000\000\000\000\000\000\315\314\314=\012\327#<\000"
        "\000\000\000H\341z\077\000\000\000\000\000\000\000\077\000\000\300\077"
        "\315\314L>\377\377\377\177@@@\177\000\000\000\000\200\000\000\000\000"
        "\000\000\000\000\000\026C",
    NFS4PI(NFS4D(0x87f634)),
    {0},
    {0.0, -0.3125},
    10.0,
    20.0,
    1.0,
    0.10000000149011612,
    1.0,
    1,
    {1, 0, 600, 2, 2, 500, 3, 4, 400, 0, 0, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 0, 0, 1065353216, 1065353216, 0, 1065353216, 0, 0, 1065353216, 0, 0, 1065353216, 0, 0, 1065353216, 0, 1065353216, 1065353216, 1065353216, 0, 0, 0, 0, 1065353216, 1065353216, 1065353216, 0, 0, 0, 1065353216, 1065353216, 1065353216, 1065353216, 0, 0, 1065353216, 1065353216, 1065353216, 1065353216, 0, 0, 0, 1065353216, 1065353216, 1065353216, 0, 0, 0, 0, 1065353216, 0, 1065353216, 1065353216, 1065353216, 1065353216, 0, 0, 0, 1065353216, 1065353216, 1065353216, 0, 0, 0, 0, 1065353216, 1065353216, 0, 0, 0, 0, 1065353216, 1065353216, 1065353216, 0, 0, 0, 1065353216, 1065353216, 1065353216, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 0, 0, 1065353216, 0, 0, 1065353216, 0, 0, 1065353216, 0, 1065353216, 1065353216, 0, 0, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 1065353216, 0, 1065353216, 0, 0, 1006632960, 1006632960, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1073676288, 1006632960, 1073676288, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1006632960, 1006632960, 1006632960, 1073676288, 1065222144, 1073676288, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1065222144, 1006632960, 1065222144, 1073676288, 1006632960, 1073676288, 1006632960, 1006632960, 1006632960, 1006632960, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1082097664, 1006632960, 1082097664, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1065222144, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1006632960, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1006632960, 1006632960, 1006632960, 1082097664, 1065222144, 1082097664, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1006632960, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1006632960, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1065222144, 1006632960, 1065222144, 1082097664, 1006632960, 1082097664, 1006632960, 1006632960},
    "\000\000\000\000\000\000\000\000\244p}\077\000\000\000\000\244p}\077\244"
        "p}\077\000\000\000\000\244p}\077\244p}\077\000\000\000\000\244p}\077\244"
        "p}\077\000\000\000\000\244p}\077\000\000\000\000\000\000\000\000\244p}"
        "\077\244p}\077\000\000\000\000\244p}\077\000\000\000\000\000\000\000\000"
        "\244p}\077\000\000\000\000\000\000\000\000\244p}\077\000\000\000\000\000"
        "\000\000\000\244p}\077\000\000\000\000\244p}\077\244p}\077\244p}\077\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\244p}\077"
        "\244p}\077\244p}\077\000\000\000\000\000\000\000\000\000\000\000\000\244"
        "p}\077\244p}\077\244p}\077\244p}\077\000\000\000\000\000\000\000\000\244"
        "p}\077\244p}\077\244p}\077\244p}\077\000\000\000\000\000\000\000\000\000"
        "\000\000\000\244p}\077\244p}\077\244p}\077\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\244p}\077\000\000\000\000\244p}\077"
        "\244p}\077\244p}\077\244p}\077\000\000\000\000\000\000\000\000\000\000"
        "\000\000\244p}\077\244p}\077\244p}\077\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\244p}\077\244p}\077\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\244p}\077\244p}\077\244p}"
        "\077\000\000\000\000\000\000\000\000\000\000\000\000\244p}\077\244p}\077"
        "\244p}\077\244p}\077\000\000\000\000\244p}\077\244p}\077\000\000\000\000"
        "\244p}\077\000\000\000\000\000\000\000\000\244p}\077\000\000\000\000\000"
        "\000\000\000\244p}\077\000\000\000\000\000\000\000\000\244p}\077\000\000"
        "\000\000\244p}\077\244p}\077\000\000\000\000\000\000\000\000\244p}\077"
        "\000\000\000\000\244p}\077\244p}\077\000\000\000\000\244p}\077\244p}\077"
        "\000\000\000\000\244p}\077\244p}\077\000\000\000\000\244p}\077\000\000"
        "\000\000\000\000\000\000\000\000\000<\000\000\000<\000\000\377\077\000"
        "\000\000<\000\000\377\077\000\000~\077\000\000\000<\000\000~\077\000\000"
        "\377\077\000\000\000<\000\000\377\077\000\000~\077\000\000\000<\000\000~"
        "\077\000\000\000<\000\000\000<\000\000\377\077\000\000~\077\000\000\000<"
        "\000\000~\077\000\000\000<\000\000\000<\000\000\377\077\000\000\000<\000"
        "\000\000<\000\000~\077\000\000\000<\000\000\000<\000\000\377\077\000\000"
        "\000<\000\000\377\077\000\000~\077\000\000\377\077\000\000\000<\000\000"
        "\000<\000\000\000<\000\000\000<\000\000~\077\000\000\377\077\000\000~"
        "\077\000\000\000<\000\000\000<\000\000\000<\000\000~\077\000\000\377\077"
        "\000\000~\077\000\000\377\077\000\000\000<\000\000\000<\000\000~\077\000"
        "\000\377\077\000\000~\077\000\000\377\077\000\000\000<\000\000\000<\000"
        "\000\000<\000\000\377\077\000\000~\077\000\000\377\077\000\000\000<\000"
        "\000\000<\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000~"
        "\077\000\000\377\077\000\000~\077\000\000\377\077\000\000\000<\000\000"
        "\000<\000\000\000<\000\000\377\077\000\000~\077\000\000\377\077\000\000"
        "\000<\000\000\000<\000\000\000<\000\000\000<\000\000~\077\000\000\377"
        "\077\000\000\000<\000\000\000<\000\000\000<\000\000\000<\000\000~\077"
        "\000\000\377\077\000\000~\077\000\000\000<\000\000\000<\000\000\000<\000"
        "\000~\077\000\000\377\077\000\000~\077\000\000\377\077\000\000\000<\000"
        "\000\377\077\000\000~\077\000\000\000<\000\000~\077\000\000\000<\000\000"
        "\000<\000\000\377\077\000\000\000<\000\000\000<\000\000~\077\000\000\000"
        "<\000\000\000<\000\000\377\077\000\000\000<\000\000\377\077\000\000~\077"
        "\000\000\000<\000\000\000<\000\000\377\077\000\000\000<\000\000\377\077"
        "\000\000~\077\000\000\000<\000\000~\077\000\000\377\077\000\000\000<\000"
        "\000\377\077\000\000~\077\000\000\000<\000\000~\077\000\000\000<\000\000"
        "\000<\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000~\077"
        "\000\000\377\077\000\000\000<\000\000\377\077\000\000~\077\000\000\000<"
        "\000\000~\077\000\000\377\077\000\000\000<\000\000\377\077\000\000\000<"
        "\000\000\000<\000\000~\077\000\000\377\077\000\000\000<\000\000\377\077"
        "\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000\000<\000"
        "\000\377\077\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000"
        "~\077\000\000\377\077\000\000~\077\000\000\000<\000\000\000<\000\000\000"
        "<\000\000\000<\000\000\377\077\000\000~\077\000\000\377\077\000\000\000<"
        "\000\000\000<\000\000\000<\000\000\377\077\000\000~\077\000\000\377\077"
        "\000\000~\077\000\000\000<\000\000\000<\000\000\377\077\000\000~\077\000"
        "\000\377\077\000\000~\077\000\000\000<\000\000\000<\000\000\000<\000\000"
        "~\077\000\000\377\077\000\000~\077\000\000\000<\000\000\000<\000\000\000"
        "<\000\000\000<\000\000\377\077\000\000\000<\000\000\377\077\000\000~\077"
        "\000\000\377\077\000\000~\077\000\000\000<\000\000\000<\000\000\000<\000"
        "\000~\077\000\000\377\077\000\000~\077\000\000\000<\000\000\000<\000\000"
        "\000<\000\000\000<\000\000\377\077\000\000~\077\000\000\000<\000\000\000"
        "<\000\000\000<\000\000\000<\000\000\377\077\000\000~\077\000\000\377\077"
        "\000\000\000<\000\000\000<\000\000\000<\000\000\377\077\000\000~\077\000"
        "\000\377\077\000\000~\077\000\000\000<\000\000~\077\000\000\377\077\000"
        "\000\000<\000\000\377\077\000\000\000<\000\000\000<\000\000~\077\000\000"
        "\000<\000\000\000<\000\000\377\077\000\000\000<\000\000\000<\000\000~"
        "\077\000\000\000<\000\000~\077\000\000\377\077\000\000\000<\000\000\000<"
        "\000\000~\077\000\000\000<\000\000~\077\000\000\377\077\000\000\000<\000"
        "\000\377\077\000\000~\077\000\000\000<\000\000~\077\000\000\377\077\000"
        "\000\000<\000\000\377\077\000\000\000<\000\000\000<\000\000\000<\000\000"
        "\000<\000\200\177@\000\000\000<\000\200\177@\000\000~\077\000\000\000<"
        "\000\000~\077\000\200\177@\000\000\000<\000\200\177@\000\000~\077\000"
        "\000\000<\000\000~\077\000\000\000<\000\000\000<\000\200\177@\000\000~"
        "\077\000\000\000<\000\000~\077\000\000\000<\000\000\000<\000\200\177@"
        "\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000\000<\000"
        "\200\177@\000\000\000<\000\200\177@\000\000~\077\000\200\177@\000\000"
        "\000<\000\000\000<\000\000\000<\000\000\000<\000\000~\077\000\200\177@"
        "\000\000~\077\000\000\000<\000\000\000<\000\000\000<\000\000~\077\000"
        "\200\177@\000\000~\077\000\200\177@\000\000\000<\000\000\000<\000\000~"
        "\077\000\200\177@\000\000~\077\000\200\177@\000\000\000<\000\000\000<"
        "\000\000\000<\000\200\177@\000\000~\077\000\200\177@\000\000\000<\000"
        "\000\000<\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000~"
        "\077\000\200\177@\000\000~\077\000\200\177@\000\000\000<\000\000\000<"
        "\000\000\000<\000\200\177@\000\000~\077\000\200\177@\000\000\000<\000"
        "\000\000<\000\000\000<\000\000\000<\000\000~\077\000\200\177@\000\000"
        "\000<\000\000\000<\000\000\000<\000\000\000<\000\000~\077\000\200\177@"
        "\000\000~\077\000\000\000<\000\000\000<\000\000\000<\000\000~\077\000"
        "\200\177@\000\000~\077\000\200\177@\000\000\000<\000\200\177@\000\000~"
        "\077\000\000\000<\000\000~\077\000\000\000<\000\000\000<\000\200\177@"
        "\000\000\000<\000\000\000<\000\000~\077\000\000\000<\000\000\000<\000"
        "\200\177@\000\000\000<\000\200\177@\000\000~\077\000\000\000<\000\000"
        "\000<\000\200\177@\000\000\000<\000\200\177@\000\000~\077\000\000\000<"
        "\000\000~\077\000\200\177@\000\000\000<\000\200\177@\000\000~\077\000"
        "\000\000<\000\000~\077\000\000\000<\000\000\000<\000\000\000<\000\000"
        "\000<\000\000~\077\000\000\000<\000\000~\077\000\200\177@\000\000\000<"
        "\000\200\177@\000\000~\077\000\000\000<\000\000~\077\000\200\177@\000"
        "\000\000<\000\200\177@\000\000\000<\000\000\000<\000\000~\077\000\200"
        "\177@\000\000\000<\000\200\177@\000\000\000<\000\000\000<\000\000~\077"
        "\000\000\000<\000\000\000<\000\200\177@\000\000\000<\000\000\000<\000"
        "\000~\077\000\000\000<\000\000~\077\000\200\177@\000\000~\077\000\000"
        "\000<\000\000\000<\000\000\000<\000\000\000<\000\200\177@\000\000~\077"
        "\000\200\177@\000\000\000<\000\000\000<\000\000\000<\000\200\177@\000"
        "\000~\077\000\200\177@\000\000~\077\000\000\000<\000\000\000<\000\200"
        "\177@\000\000~\077\000\200\177@\000\000~\077\000\000\000<\000\000\000<"
        "\000\000\000<\000\000~\077\000\200\177@\000\000~\077\000\000\000<\000"
        "\000\000<\000\000\000<\000\000\000<\000\200\177@\000\000\000<\000\200"
        "\177@\000\000~\077\000\200\177@\000\000~\077\000\000\000<\000\000\000<"
        "\000\000\000<\000\000~\077\000\200\177@\000\000~\077\000\000\000<\000"
        "\000\000<\000\000\000<\000\000\000<\000\200\177@\000\000~\077\000\000"
        "\000<\000\000\000<\000\000\000<\000\000\000<\000\200\177@\000\000~\077"
        "\000\200\177@\000\000\000<\000\000\000<\000\000\000<\000\200\177@\000"
        "\000~\077\000\200\177@\000\000~\077\000\000\000<\000\000~\077\000\200"
        "\177@\000\000\000<\000\200\177@\000\000\000<\000\000\000<\000\000~\077"
        "\000\000\000<\000\000\000<\000\200\177@\000\000\000<\000\000\000<\000"
        "\000~\077\000\000\000<\000\000~\077\000\200\177@\000\000\000<\000\000"
        "\000<\000\000~\077\000\000\000<\000\000~\077\000\200\177@\000\000\000<"
        "\000\200\177@\000\000~\077\000\000\000<\000\000~\077\000\200\177@\000"
        "\000\000<\000\200\177@\000\000\000<\000\000\000<",
    NFS4PI((char *)NFS4D(0x5aef6c)),
    {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0},
    {49152, 26869, 19660},
    {65536, 36044, 26214},
    NFS4PIA({NFS4D(0x65f810),
        NFS4D(0x65f9a0)}),
    {1, 2, 3, 4, 7, 1, 1, 8, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 25, 27, 28, 29, 30, 25, 25},
    {4.0, 10.0, 20.0, 40.0, 60.0, 80.0, 112.0, 140.0},
    {0.0, 1.0},
    {4.0, 10.0, 20.0, 40.0, 60.0, 80.0, 112.0, 140.0},
    {-140.0, -112.0, -80.0, -60.0, -40.0, -20.0, -10.0, -4.0},
    {64, 32, 16, 8, 6, 4, 3, 2},
    {2, 3, 4, 6, 8, 16, 32, 64},
    1,
    {-1},
    "cars",
    "car2",
    {0x0U, 0xff2f2f7fU},
    {1.5, 0.30000001192092896, 1.4500000476837158, 1.4500000476837158},
    {0.25, 0.125, 0.17499999701976776, -1.0},
    NFS4PI(((void *)carshow_pattern_chase_dot)),
    "\005",
    NFS4PI(((void *)carshow_pattern_mirror_chase)),
    "\003",
    NFS4PI(((void *)carshow_pattern_mirror_chase_dim)),
    "\003",
    NFS4PI(((void *)carshow_pattern_fade_down)),
    "\003",
    NFS4PI(((void *)carshow_pattern_sweep)),
    "\005",
    NFS4PI(((void *)carshow_pattern_mirror_chase)),
    "\004",
    NFS4PI(((void *)carshow_pattern_fade_up_blend)),
    "\003",
    NFS4PI(((void *)carshow_pattern_mirror_chase_dim)),
    "\003",
    NFS4PI(((void *)carshow_pattern_color_wipe)),
    "\002",
    NFS4PI(((void *)carshow_pattern_pulse_blend)),
    "\004",
    NFS4PI(((void *)carshow_pattern_rotate_pair)),
    "\005",
    NFS4PI(((void *)carshow_pattern_fade_up)),
    "\003",
    0x3dcccccdU,
    "\001\000\000\000\001\000\000\000@\000\000\000\000\000\000\000\000\000"
        "\360A\000\000\200@\000\000`@\000\000\010A\315\314L>\315\314L=\315\314"
        "\314<\000\000\300<\000\000\240\276\232\231\031>\000\000\200\077fff\077"
        "\000\000\000\000333\077\000\000\000\277\000\000\000\077\377\377\377\200"
        "\000\000\000 \000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\264B",
    NFS4PI(NFS4D(0x87f5f8)),
    "\012\000\000\000`\000\000\000\001\000\000\000\012\327\243=\232\231\031>"
        "\377\377\377\177",
    NFS4PI(NFS4D(0x87f6b8)),
    "<",
    {0, 3, 3, 2, 3, 2, 0, 2},
    {8, 8, 8, 18, 8, 19, 18, 18},
    {5, 6, 6, 6, 5, 5, 5},
    {0.0, 1.0},
    {0.0, 1.0},
    11,
    "CDB",
    "DAM\000\001\000\010\000\010\000\000\000\001\000\000\000\005\000\000\000"
        "\007\000\000\000\002\000\000\000\004\000\000\000Players\000Car\000\000"
        "\000\000\000Unlocked\000\000\000\000\000\000\000\000Trophy\000\000Tiers"
        "\000\000\000TierDef\000CircDef",
    {1, 2, 2, 2, 2, 1, 1},
    {40, 168, 12, 8880, 172, 108, 336},
    NFS4PIA({(int *)NFS4D(0x5b06bc),
        (int *)NFS4D(0x5b06c0),
        (int *)NFS4D(0x5b06c4),
        (int *)NFS4D(0x5b06cc),
        (int *)NFS4D(0x5b06c8),
        (int *)NFS4D(0x5b06d0),
        (int *)NFS4D(0x5b06d4)}),
    NFS4PIA({NFS4D(0x679650),
        NFS4D(0x679654),
        NFS4D(0x67965c),
        NFS4D(0x679660),
        NFS4D(0x679658),
        NFS4D(0x679664),
        NFS4D(0x679668)}),
    {514, 515, 516, 517, 518, 519, 520},
    {322, 339, 334},
    NFS4PIA({NFS4D(0x679678),
        NFS4D(0x6796a0),
        NFS4D(0x679748),
        NFS4D(0x679754),
        NFS4D(0x67ba04),
        NFS4D(0x67bab0),
        NFS4D(0x67bb1c)}),
    NFS4PIA({NFS4D(0x5b06d8),
        NFS4D(0x5b06e0),
        NFS4D(0x5b06e8),
        NFS4D(0x5b0700),
        NFS4D(0x5b06f8),
        NFS4D(0x5b0708),
        NFS4D(0x5b0710)}),
    {41, 42},
    -1,
    "\377\377\377\377\004\000\000\000#\000\000\000\037\000\000\000\020\000"
        "\000\000\022\000\000\000\002\000\000\000\377",
    NFS4PI(((void *)exc_dead_filter_453988)),
    "\377",
    NFS4PI(((void *)exc_dead_filter_453d79)),
    NFS4PIA({(float *)NFS4D(0x67f060),
        (float *)NFS4D(0x67f084),
        (float *)NFS4D(0x67f0a8)}),
    NFS4PIA({(float *)NFS4D(0x67f0cc),
        (float *)NFS4D(0x67f0f0),
        (float *)NFS4D(0x67f114)}),
    NFS4PIA({(float *)NFS4D(0x67f138),
        (float *)NFS4D(0x67f158),
        (float *)NFS4D(0x67f178)}),
    0.75,
    0.25,
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\004\000"
        "\000\000\005\000\000\000\006\000\000\000\007\000\000\000\010\000\000\000"
        "\011\000\000\000\012\000\000\000\013\000\000\000\014\000\000\000\015\000"
        "\000\000\016\000\000\000\017\000\000\000\020\000\000\000\021\000\000\000"
        "\022\000\000\000\023\000\000\000\024\000\000\000\025\000\000\000\026\000"
        "\000\000\027\000\000\000\030\000\000\000\031\000\000\000\032\000\000\000"
        "\033\000\000\000\034\000\000\000\035\000\000\000\036\000\000\000\037\000"
        "\000\000 \000\000\000!\000\000\000\042\000\000\000#\000\000\000$\000\000"
        "\000%\000\000\000&\000\000\000'\000\000\000(\000\000\000)\000\000\000*"
        "\000\000\000+\000\000\000,\000\000\000-\000\000\000.\000\000\000/\000"
        "\000\0000\000\000\0001\000\000\0002\000\000\0003\000\000\0004\000\000"
        "\0005\000\000\0006\000\000\0007\000\000\0008\000\000\0009\000\000\000:"
        "\000\000\000;\000\000\000<\000\000\000=\000\000\000>\000\000\000\077\000"
        "\000\000@\000\000\000A\000\000\000B\000\000\000C\000\000\000D\000\000"
        "\000E",
    1.0,
    1.0,
    320.0,
    {240.0, 2.0, 65536.0, 1.0, 1.52587890625e-05, 12.0},
    1.0,
    1.7999999523162842,
    0.9580000042915344,
    22.0,
    1.0,
    1.0,
    {0x1U, 0x2U, 0x4U, 0x8U},
    {104, 82, 19, 3, 95, 99, 104, 8, 16, 11, 25, 7, 93, 97, 104, 8, 8, 9, 9, 5, 100, 99, 94, 8, 93, 94, 94, 8, 30, 34, 100, 2, 5, 20, 6, 1, 118, 23, 11, 0, 84, 86, 68, 9, 0, 33, 29, 1, 88, 90, 68, 9, 111, 110, 83, 9, 20, 20, 20, 5, 108, 103, 81, 9, 24, 25, 25, 5, 26, 56, 95, 2, 121, 115, 160, 7, 101, 95, 46, 9, 21, 46, 30, 1, 4, 50, 25, 1, 23, 23, 68, 2, 19, 21, 21, 5, 1, 56, 40, 1, 32, 29, 31, 5, 0, 27, 26, 1, 20, 23, 24, 5, 24, 24, 28, 5, 193, 180, 173, 4, 27, 30, 33, 5, 28, 33, 50, 2, 9, 34, 30, 1, 33, 60, 25, 1, 31, 35, 37, 5, 21, 31, 31, 5, 0, 0, 0, 5, 0, 0, 40, 2, 0, 0, 80, 2, 0, 0, 120, 2, 0, 0, 160, 2, 0, 0, 200, 2, 0, 0, 240, 2, 0, 40, 0, 1, 0, 40, 40, 2, 0, 40, 80, 2, 0, 40, 120, 2, 0, 40, 160, 2, 0, 40, 200, 2, 0, 40, 240, 2, 0, 80, 0, 1, 0, 80, 40, 1, 0, 80, 80, 2, 0, 80, 120, 2, 0, 80, 160, 2, 0, 80, 200, 2, 0, 80, 240, 2, 0, 120, 0, 1, 0, 120, 40, 1, 0, 120, 80, 1, 0, 120, 120, 2, 0, 120, 160, 2, 0, 120, 200, 2, 0, 120, 240, 2, 0, 160, 0, 1, 0, 160, 40, 1, 0, 160, 80, 1, 0, 160, 120, 1, 0, 160, 160, 2, 0, 160, 200, 2, 0, 160, 240, 2, 0, 200, 0, 1, 0, 200, 40, 1, 0, 200, 80, 1, 0, 200, 120, 1, 0, 200, 160, 1, 0, 200, 200, 2, 0, 200, 240, 2, 0, 240, 0, 1, 0, 240, 40, 1, 0, 240, 80, 1, 0, 240, 120, 1, 0, 240, 160, 1, 0, 240, 200, 1, 0, 240, 240, 2, 40, 0, 0, 0, 40, 0, 40, 7, 40, 0, 80, 7, 40, 0, 120, 2, 40, 0, 160, 2, 40, 0, 200, 2, 40, 0, 240, 2, 40, 40, 0, 9, 40, 40, 40, 8, 40, 40, 80, 7, 40, 40, 120, 2, 40, 40, 160, 2, 40, 40, 200, 2, 40, 40, 240, 2, 40, 80, 0, 1, 40, 80, 40, 1, 40, 80, 80, 2, 40, 80, 120, 2, 40, 80, 160, 2, 40, 80, 200, 2, 40, 80, 240, 2, 40, 120, 0, 1, 40, 120, 40, 1, 40, 120, 80, 1, 40, 120, 120, 2, 40, 120, 160, 2, 40, 120, 200, 2, 40, 120, 240, 2, 40, 160, 0, 1, 40, 160, 40, 1, 40, 160, 80, 1, 40, 160, 120, 1, 40, 160, 160, 2, 40, 160, 200, 2, 40, 160, 240, 2, 40, 200, 0, 1, 40, 200, 40, 1, 40, 200, 80, 1, 40, 200, 120, 1, 40, 200, 160, 1, 40, 200, 200, 2, 40, 200, 240, 2, 40, 240, 0, 1, 40, 240, 40, 1, 40, 240, 80, 1, 40, 240, 120, 1, 40, 240, 160, 1, 40, 240, 200, 1, 40, 240, 240, 2, 80, 0, 0, 0, 80, 0, 40, 7, 80, 0, 80, 7, 80, 0, 120, 7, 80, 0, 160, 7, 80, 0, 200, 7, 80, 0, 240, 2, 80, 40, 0, 9, 80, 40, 40, 0, 80, 40, 80, 7, 80, 40, 120, 7, 80, 40, 160, 2, 80, 40, 200, 2, 80, 40, 240, 2, 80, 80, 0, 3, 80, 80, 40, 9, 80, 80, 80, 8, 80, 80, 120, 8, 80, 80, 160, 7, 80, 80, 200, 2, 80, 80, 240, 2, 80, 120, 0, 1, 80, 120, 40, 1, 80, 120, 80, 1, 80, 120, 120, 8, 80, 120, 160, 8, 80, 120, 200, 2, 80, 120, 240, 2, 80, 160, 0, 1, 80, 160, 40, 1, 80, 160, 80, 1, 80, 160, 120, 1, 80, 160, 160, 1, 80, 160, 200, 2, 80, 160, 240, 2, 80, 200, 0, 1, 80, 200, 40, 1, 80, 200, 80, 1, 80, 200, 120, 1, 80, 200, 160, 1, 80, 200, 200, 1, 80, 200, 240, 2, 80, 240, 0, 1, 80, 240, 40, 1, 80, 240, 80, 1, 80, 240, 120, 1, 80, 240, 160, 1, 80, 240, 200, 1, 80, 240, 240, 2, 120, 0, 0, 0, 120, 0, 40, 0, 120, 0, 80, 7, 120, 0, 120, 7, 120, 0, 160, 7, 120, 0, 200, 7, 120, 0, 240, 7, 120, 40, 0, 9, 120, 40, 40, 0, 120, 40, 80, 7, 120, 40, 120, 7, 120, 40, 160, 7, 120, 40, 200, 7, 120, 40, 240, 7, 120, 80, 0, 6, 120, 80, 40, 6, 120, 80, 80, 0, 120, 80, 120, 7, 120, 80, 160, 7, 120, 80, 200, 7, 120, 80, 240, 7, 120, 120, 0, 3, 120, 120, 40, 3, 120, 120, 80, 8, 120, 120, 120, 8, 120, 120, 160, 8, 120, 120, 200, 7, 120, 120, 240, 7, 120, 160, 0, 3, 120, 160, 40, 3, 120, 160, 80, 3, 120, 160, 120, 1, 120, 160, 160, 8, 120, 160, 200, 7, 120, 160, 240, 2, 120, 200, 0, 1, 120, 200, 40, 1, 120, 200, 80, 1, 120, 200, 120, 1, 120, 200, 160, 1, 120, 200, 200, 2, 120, 200, 240, 2, 120, 240, 0, 1, 120, 240, 40, 1, 120, 240, 80, 1, 120, 240, 120, 1, 120, 240, 160, 1, 120, 240, 200, 1, 120, 240, 240, 2, 160, 0, 0, 0, 160, 0, 40, 0, 160, 0, 80, 0, 160, 0, 120, 7, 160, 0, 160, 7, 160, 0, 200, 7, 160, 0, 240, 7, 160, 40, 0, 9, 160, 40, 40, 0, 160, 40, 80, 0, 160, 40, 120, 7, 160, 40, 160, 7, 160, 40, 200, 7, 160, 40, 240, 7, 160, 80, 0, 6, 160, 80, 40, 6, 160, 80, 80, 0, 160, 80, 120, 7, 160, 80, 160, 7, 160, 80, 200, 7, 160, 80, 240, 7, 160, 120, 0, 3, 160, 120, 40, 3, 160, 120, 80, 9, 160, 120, 120, 0, 160, 120, 160, 7, 160, 120, 200, 7, 160, 120, 240, 7, 160, 160, 0, 3, 160, 160, 40, 3, 160, 160, 80, 3, 160, 160, 120, 3, 160, 160, 160, 4, 160, 160, 200, 8, 160, 160, 240, 7, 160, 200, 0, 3, 160, 200, 40, 3, 160, 200, 80, 3, 160, 200, 120, 3, 160, 200, 160, 1, 160, 200, 200, 8, 160, 200, 240, 2, 160, 240, 0, 1, 160, 240, 40, 1, 160, 240, 80, 1, 160, 240, 120, 1, 160, 240, 160, 1, 160, 240, 200, 1, 160, 240, 240, 2, 200, 0, 0, 0, 200, 0, 40, 0, 200, 0, 80, 0, 200, 0, 120, 0, 200, 0, 160, 7, 200, 0, 200, 7, 200, 0, 240, 7, 200, 40, 0, 9, 200, 40, 40, 0, 200, 40, 80, 0, 200, 40, 120, 7, 200, 40, 160, 7, 200, 40, 200, 7, 200, 40, 240, 7, 200, 80, 0, 9, 200, 80, 40, 9, 200, 80, 80, 0, 200, 80, 120, 0, 200, 80, 160, 7, 200, 80, 200, 7, 200, 80, 240, 7, 200, 120, 0, 6, 200, 120, 40, 6, 200, 120, 80, 6, 200, 120, 120, 0, 200, 120, 160, 7, 200, 120, 200, 7, 200, 120, 240, 7, 200, 160, 0, 3, 200, 160, 40, 3, 200, 160, 80, 3, 200, 160, 120, 6, 200, 160, 160, 8, 200, 160, 200, 7, 200, 160, 240, 7, 200, 200, 0, 3, 200, 200, 40, 3, 200, 200, 80, 3, 200, 200, 120, 3, 200, 200, 160, 4, 200, 200, 200, 4, 200, 200, 240, 8, 200, 240, 0, 3, 200, 240, 40, 3, 200, 240, 80, 3, 200, 240, 120, 3, 200, 240, 160, 11, 200, 240, 200, 4, 200, 240, 240, 4, 240, 0, 0, 0, 240, 0, 40, 0, 240, 0, 80, 0, 240, 0, 120, 0, 240, 0, 160, 7, 240, 0, 200, 7, 240, 0, 240, 7, 240, 40, 0, 0, 240, 40, 40, 0, 240, 40, 80, 0, 240, 40, 120, 0, 240, 40, 160, 7, 240, 40, 200, 7, 240, 40, 240, 7, 240, 80, 0, 6, 240, 80, 40, 6, 240, 80, 80, 0, 240, 80, 120, 0, 240, 80, 160, 7, 240, 80, 200, 7, 240, 80, 240, 7, 240, 120, 0, 6, 240, 120, 40, 6, 240, 120, 80, 6, 240, 120, 120, 0, 240, 120, 160, 7, 240, 120, 200, 7, 240, 120, 240, 7, 240, 160, 0, 6, 240, 160, 40, 6, 240, 160, 80, 6, 240, 160, 120, 6, 240, 160, 160, 11, 240, 160, 200, 7, 240, 160, 240, 7, 240, 200, 0, 3, 240, 200, 40, 3, 240, 200, 80, 3, 240, 200, 120, 3, 240, 200, 160, 8, 240, 200, 200, 4, 240, 200, 240, 4, 240, 240, 0, 3, 240, 240, 40, 3, 240, 240, 80, 3, 240, 240, 120, 3, 240, 240, 160, 3, 240, 240, 200, 4, 240, 240, 240, 4},
    7.0,
    7.800000190734863,
    0.0,
    0.699999988079071,
    0.004999999888241291,
    0.03999999910593033,
    {0.0010000000474974513, 0.5},
    0.949999988079071,
    0.6399999856948853,
    0.3199999928474426,
    0.09000000357627869,
    0.05000000074505806,
    0.009999999776482582,
    0.0,
    1.0,
    0.0,
    0,
    NFS4PI(NFS4D(0x593c61)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c67)),
    NFS4PI(NFS4D(0x68bfa0)),
    {0},
    NFS4PI(NFS4D(0x593c6d)),
    {0},
    NFS4PI(((void *)crtier_set_tier_name_text)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c71)),
    {0},
    NFS4PI(((void *)crtier_refresh_tier_screen)),
    NFS4PI(((void *)crtier_sync_selection_and_refresh)),
    {0},
    NFS4PI(NFS4D(0x593c75)),
    {0},
    NFS4PI(((void *)crtier_fill_event_list)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c79)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c7d)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c81)),
    {0},
    NFS4PI(((void *)crtier_stub_return0)),
    NFS4PI(((void *)crtier_select_current_event)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c85)),
    {0},
    NFS4PI(((void *)crtier_fill_event_list)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c89)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c8d)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c91)),
    {0},
    NFS4PI(((void *)crtier_fill_prize_lists)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c95)),
    {0},
    0,
    NFS4PI(NFS4D(0x593c99)),
    {0},
    NFS4PI(NFS4D(0x593c9d)),
    {0},
    NFS4PI(NFS4D(0x593ca1)),
    {0},
    NFS4PI(NFS4D(0x593ca5)),
    {0},
    0,
    NFS4PI(NFS4D(0x593ca9)),
    {0},
    NFS4PI(NFS4D(0x593cad)),
    NFS4PI(NFS4D(0x681f68)),
    {0},
    NFS4PI(NFS4D(0x593cb1)),
    NFS4PI(NFS4D(0x681fe8)),
    {0},
    NFS4PI(NFS4D(0x593cb5)),
    NFS4PI(NFS4D(0x681ee8)),
    {0},
    NFS4PI(NFS4D(0x593cb9)),
    NFS4PI(NFS4D(0x682068)),
    {0},
    NFS4PI(NFS4D(0x593cbd)),
    NFS4PI(NFS4D(0x6820b8)),
    {0},
    0,
    NFS4PI(NFS4D(0x593cc1)),
    {0},
    0,
    NFS4PI(NFS4D(0x593cc4)),
    {0},
    NFS4PI(((void *)crtier_show_abandon_confirm)),
    {0},
    0,
    NFS4PI(NFS4D(0x593cc8)),
    {0},
    NFS4PI(((void *)crtier_show_enter_tier_prompt)),
    {0},
    {6, 7, 5},
    {0},
    NFS4PI(NFS4D(0x593d94)),
    NFS4PI(NFS4D(0x5b3200)),
    {0},
    NFS4PI(NFS4D(0x593d9a)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x593da0)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x593da4)),
    {0},
    NFS4PI(NFS4D(0x593da8)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x593dac)),
    {0},
    NFS4PI(NFS4D(0x593db0)),
    {0},
    NFS4PI(((void *)cr_garag_show_sell_prompt)),
    {0},
    NFS4PI(NFS4D(0x593db4)),
    NFS4PI(NFS4D(0x6821a0)),
    {0},
    NFS4PI(NFS4D(0x593db8)),
    NFS4PI(NFS4D(0x6821e0)),
    {0},
    {0},
    NFS4PI(NFS4D(0x593e5f)),
    NFS4PI(NFS4D(0x5b3200)),
    {0},
    NFS4PI(NFS4D(0x593e65)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    0,
    NFS4PI(NFS4D(0x593e6b)),
    {0},
    0,
    NFS4PI(NFS4D(0x593e6f)),
    {0},
    NFS4PI(NFS4D(0x593e73)),
    NFS4PI(NFS4D(0x682318)),
    {0},
    NFS4PI(NFS4D(0x593e77)),
    {0},
    NFS4PI(((void *)fe_show_network_dialog)),
    {0},
    0,
    NFS4PI(NFS4D(0x593e7b)),
    {0},
    0,
    NFS4PI(NFS4D(0x593e7f)),
    {0},
    NFS4PI(((void *)crbuy_check_has_cars)),
    {0},
    NFS4PI(NFS4D(0x593e83)),
    {0},
    NFS4PI(NFS4D(0x593e8a)),
    {0},
    NFS4PIA({0}),
    NFS4PIA({0}),
    {376, 698},
    {1},
    {0},
    NFS4PI(NFS4D(0x593ea7)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    NFS4PI(NFS4D(0x593ead)),
    NFS4PI(NFS4D(0x68bfa0)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x593eb3)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x593eb7)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x593ebb)),
    {0},
    NFS4PI(((void *)crcirc_update_standings_view)),
    {0},
    0,
    NFS4PI(NFS4D(0x593f45)),
    {0},
    0,
    NFS4PI(NFS4D(0x593f48)),
    {0},
    NFS4PI(NFS4D(0x593f4d)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f52)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f57)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f5c)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f61)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f66)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f6b)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f70)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f75)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f7a)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    NFS4PI(NFS4D(0x593f7f)),
    {0},
    NFS4PI(((void *)crtsel_on_tier_chosen)),
    {0},
    NFS4PI(((void *)crtsel_update_tier_locks)),
    {0},
    {50.0, 10.0, 400.0, 630.0},
    NFS4PI((char *)NFS4D(0x593f84)),
    NFS4PI((char *)NFS4D(0x593f87)),
    NFS4PI((char *)NFS4D(0x593f8a)),
    {0},
    "\332\331\333\343\334\347\347\352",
    {234, 235, 236},
    {1, 1, 1},
    {0},
    NFS4PI(NFS4D(0x593fc8)),
    NFS4PI(NFS4D(0x5b3200)),
    {0},
    NFS4PI(NFS4D(0x593fce)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fd4)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fd8)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fdc)),
    {0},
    NFS4PI(((void *)crupg_show_buy_prompt)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fe0)),
    {0},
    NFS4PI(((void *)crupg_update_stat_bars)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fe4)),
    {0},
    NFS4PI(((void *)crupg_update_stat_bars)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fe8)),
    NFS4PI(NFS4D(0x682b28)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fec)),
    NFS4PI(NFS4D(0x682728)),
    {0},
    0,
    NFS4PI(NFS4D(0x593ff0)),
    {0},
    0,
    NFS4PI(NFS4D(0x593ff5)),
    {0},
    0,
    NFS4PI(NFS4D(0x593ffa)),
    {0},
    0,
    NFS4PI(NFS4D(0x593fff)),
    {0},
    0,
    NFS4PI(NFS4D(0x594004)),
    {0},
    0,
    NFS4PI(NFS4D(0x594009)),
    {0},
    0,
    NFS4PI(NFS4D(0x594015)),
    {0},
    0,
    NFS4PI(NFS4D(0x594019)),
    {0},
    {1, 2, 3},
    NFS4PIA({((void *)ctrlin_stub_return0),
        ((void *)ctrlin_get_axis_value),
        ((void *)ctrlin_joy_button_down),
        ((void *)ctrlin_joy_pov_matches),
        ((void *)ctrlin_key_down),
        ((void *)ctrlin_binding_active)}),
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    2097152,
    0x1fU,
    0x3e0U,
    0x7c00U,
    0x5U,
    {0xaU, 0x1ce7U, 0x2U},
    NFS4PIA({NFS4D(0x5c95d0),
        NFS4D(0x5c95e0),
        NFS4D(0x5c95f0),
        NFS4D(0x5c9600),
        NFS4D(0x5c9610),
        NFS4D(0x5c9620),
        NFS4D(0x5c9630),
        NFS4D(0x5c9640),
        NFS4D(0x5c9650),
        NFS4D(0x5c9650),
        NFS4D(0x5c9660),
        NFS4D(0x5c9670),
        NFS4D(0x5c9680)}),
    {0x0U, 0x4U, 0x8U, 0xcU, 0x10U, 0x14U, 0x18U, 0x1cU},
    {0x0U, 0x4U, 0x8U, 0xcU, 0x10U, 0x14U, 0x18U, 0x1cU},
    0xf874af01U,
    0x1U,
    0,
    NFS4PI(NFS4D(0x594255)),
    {0},
    NFS4PI(((void *)audioopt_audio_cycle_slot_a)),
    {0},
    NFS4PI(NFS4D(0x594262)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_fix_slot_a)),
    {0},
    0,
    NFS4PI(NFS4D(0x59426f)),
    {0},
    NFS4PI(((void *)audioopt_audio_cycle_slot_b)),
    {0},
    NFS4PI(NFS4D(0x59427c)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_fix_slot_b)),
    {0},
    0,
    NFS4PI(NFS4D(0x594289)),
    {0},
    NFS4PI(((void *)audioopt_audio_cycle_slot_c)),
    {0},
    NFS4PI(NFS4D(0x594293)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_fix_slot_c)),
    {0},
    NFS4PI(NFS4D(0x59429d)),
    {0},
    NFS4PI(((void *)audioopt_audio_restore_slots)),
    {0},
    {0},
    NFS4PI(NFS4D(0x5943d6)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_get_slider_cf0)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_set_slider_cf0)),
    NFS4PI(((void *)audioopt_audio_cb_slider_focus_cf0)),
    {0},
    NFS4PI(NFS4D(0x5943e5)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_get_slider_cfc)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_set_slider_cfc)),
    NFS4PI(((void *)audioopt_audio_cb_slider_focus_cfc)),
    {0},
    NFS4PI(NFS4D(0x5943f4)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_get_slider_d00)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_set_slider_d00)),
    NFS4PI(((void *)audioopt_audio_cb_slider_focus_d00)),
    NFS4PI(0),
    NFS4PI(NFS4D(0x594401)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_get_slider_d04)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_set_slider_a)),
    NFS4PI(((void *)audioopt_audio_cb_slider_focus_d04)),
    {0},
    NFS4PI(NFS4D(0x594413)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_get_slider_d08)),
    {0},
    NFS4PI(((void *)audioopt_audio_cb_set_slider_b)),
    NFS4PI(((void *)audioopt_audio_cb_slider_focus_d08)),
    {0},
    NFS4PI(NFS4D(0x594425)),
    {0},
    NFS4PI(((void *)audioopt_audio_restore_settings)),
    {0},
    {49152, 16383, 621, 622},
    {57344, 0, 8192, 24576, 40960},
    {278, 276, 277, 279, 280},
    {0},
    {23, 19, 31, 30, 17, 16, 18},
    NFS4PI(NFS4D(0x594580)),
    NFS4PI(NFS4D(0x594588)),
    NFS4PI(NFS4D(0x59458f)),
    NFS4PI(NFS4D(0x594596)),
    NFS4PI(NFS4D(0x59459c)),
    NFS4PI(NFS4D(0x5945a3)),
    NFS4PI(NFS4D(0x5945ab)),
    NFS4PI(NFS4D(0x5945af)),
    NFS4PI(NFS4D(0x5945b8)),
    NFS4PI(NFS4D(0x5945bc)),
    NFS4PI(NFS4D(0x5945c3)),
    NFS4PI(NFS4D(0x5945c8)),
    NFS4PI(NFS4D(0x5945ce)),
    NFS4PI(NFS4D(0x5945d3)),
    NFS4PI(NFS4D(0x5945dc)),
    NFS4PI(NFS4D(0x5945e5)),
    NFS4PI(NFS4D(0x5945eb)),
    NFS4PI(NFS4D(0x5945ef)),
    NFS4PI(NFS4D(0x5945f7)),
    NFS4PI(NFS4D(0x5945ff)),
    NFS4PI(NFS4D(0x59460c)),
    NFS4PI(NFS4D(0x594623)),
    NFS4PI(NFS4D(0x594634)),
    {0},
    {1},
    {0xff1a7c6bU},
    {0xff1a7c6bU},
    1,
    1,
    1,
    1,
    0,
    {0},
    0xff1a7c6bU,
    0x0U,
    0x0U,
    0x0U,
    0x0U,
    {0x0U},
    1,
    NFS4PI(NFS4D(0x594643)),
    NFS4PI(NFS4D(0x594648)),
    NFS4PI(NFS4D(0x59464d)),
    NFS4PI(NFS4D(0x594652)),
    NFS4PI(NFS4D(0x594657)),
    NFS4PI(NFS4D(0x59465c)),
    NFS4PI(NFS4D(0x594661)),
    {0},
    "Blarg",
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x5946b7)),
    {0},
    NFS4PI(NFS4D(0x5946bf)),
    NFS4PI(NFS4D(0x68bfa0)),
    {0},
    NFS4PI(NFS4D(0x5946c5)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    NFS4PI(NFS4D(0x5946cb)),
    {0},
    NFS4PI(((void *)career_select_event_slot)),
    {0},
    NFS4PI(NFS4D(0x5946cf)),
    {0},
    NFS4PI(((void *)career_parse_circuit_name)),
    {0},
    NFS4PI(NFS4D(0x5946d8)),
    {0},
    NFS4PI(((void *)career_parse_circuit_name)),
    {0},
    NFS4PI(NFS4D(0x5946e1)),
    {0},
    NFS4PI(((void *)career_parse_circuit_name)),
    {0},
    NFS4PI(NFS4D(0x5946ea)),
    {0},
    NFS4PI(((void *)career_parse_circuit_name)),
    {0},
    NFS4PI(NFS4D(0x5946f3)),
    {0},
    NFS4PI(((void *)career_parse_circuit_name)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x5946fc)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x594700)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x594704)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x594708)),
    {0},
    NFS4PIA({NFS4D(0x5947d6),
        NFS4D(0x5947d8),
        NFS4D(0x5947da),
        NFS4D(0x5947dc),
        NFS4D(0x5947de),
        NFS4D(0x5947e0),
        NFS4D(0x5947e2),
        NFS4D(0x5947e4)}),
    20,
    {1},
    {0xff1a7c6bU},
    NFS4PI(NFS4D(0x68c814)),
    {0x0U},
    NFS4PI(NFS4D(0x7c4d40)),
    NFS4PI(NFS4D(0x68c818)),
    "\001",
    {1, 1, 1, 1, 1, 1, 1, 780, 783, 329, 337, 330, 327, 336, 328},
    {0, 5, 2, 1},
    {0, 3, 2, 2, 2, 1, 1, 1},
    {0, 0, 0, 1, 2, 0, 1, 2},
    250,
    NFS4PI((int *)NFS4D(0x594b06)),
    "\077\007",
    NFS4PI(NFS4D(0x594b0b)),
    NFS4PI(NFS4D(0x594b1b)),
    "B\007",
    NFS4PI(NFS4D(0x594b20)),
    NFS4PI(NFS4D(0x594b40)),
    "E\007",
    NFS4PI(NFS4D(0x594b45)),
    NFS4PI(NFS4D(0x594b57)),
    "I\007",
    NFS4PI(NFS4D(0x594b5c)),
    NFS4PI(NFS4D(0x594b78)),
    "L\007",
    NFS4PI(NFS4D(0x594b7d)),
    NFS4PI(NFS4D(0x594b88)),
    "R\007",
    NFS4PI(NFS4D(0x594b8d)),
    NFS4PI(NFS4D(0x594b98)),
    "S\007",
    NFS4PI(NFS4D(0x594b9d)),
    NFS4PI(NFS4D(0x594ba8)),
    "T\007",
    NFS4PI(NFS4D(0x594bad)),
    NFS4PI(NFS4D(0x594bb8)),
    "U\007",
    NFS4PI(NFS4D(0x594bbd)),
    NFS4PI(NFS4D(0x594bc8)),
    "V\007",
    NFS4PI(NFS4D(0x594bcd)),
    NFS4PI(NFS4D(0x594bd8)),
    "W\007",
    NFS4PI(NFS4D(0x594bdd)),
    NFS4PI(NFS4D(0x594be8)),
    "X\007",
    NFS4PI(NFS4D(0x594bed)),
    NFS4PI(NFS4D(0x594bf8)),
    "Y\007",
    NFS4PI(NFS4D(0x594bfd)),
    NFS4PI(NFS4D(0x594c08)),
    "Z\007",
    NFS4PI(NFS4D(0x594c0d)),
    NFS4PI(NFS4D(0x594c18)),
    "[\007",
    NFS4PI(NFS4D(0x594c1d)),
    NFS4PI(NFS4D(0x594c28)),
    "\134\007",
    NFS4PI(NFS4D(0x594c2d)),
    NFS4PI(NFS4D(0x594c38)),
    "j\007",
    NFS4PI(NFS4D(0x594c3d)),
    NFS4PI(NFS4D(0x594c44)),
    "k\007",
    NFS4PI(NFS4D(0x594c49)),
    NFS4PI(NFS4D(0x594c50)),
    "l\007",
    NFS4PI(NFS4D(0x594c55)),
    NFS4PI(NFS4D(0x594c5c)),
    "m\007",
    NFS4PI(NFS4D(0x594c61)),
    NFS4PI(NFS4D(0x594c68)),
    "n\007",
    NFS4PI(NFS4D(0x594c6d)),
    NFS4PI(NFS4D(0x594c74)),
    "o\007",
    NFS4PI(NFS4D(0x594c79)),
    NFS4PI(NFS4D(0x594c80)),
    "p\007",
    NFS4PI(NFS4D(0x594c85)),
    NFS4PI(NFS4D(0x594c8c)),
    "q\007",
    NFS4PI(NFS4D(0x594c91)),
    NFS4PI(NFS4D(0x594c98)),
    "r\007",
    NFS4PI(NFS4D(0x594c9d)),
    NFS4PI(NFS4D(0x594ca4)),
    "t\007",
    NFS4PI(NFS4D(0x594ca9)),
    NFS4PI(NFS4D(0x594cb0)),
    "u\007",
    NFS4PI(NFS4D(0x594cb5)),
    NFS4PI(NFS4D(0x594cbc)),
    "v\007",
    NFS4PI(NFS4D(0x594cc1)),
    NFS4PI(NFS4D(0x594cc8)),
    "w\007",
    NFS4PI(NFS4D(0x594ccd)),
    NFS4PI(NFS4D(0x594cd4)),
    "x\007",
    NFS4PI(NFS4D(0x594cd9)),
    NFS4PI(NFS4D(0x594ce0)),
    "y\007",
    NFS4PI(NFS4D(0x594ce5)),
    NFS4PI(NFS4D(0x594cec)),
    "z\007",
    NFS4PI(NFS4D(0x594cf1)),
    NFS4PI(NFS4D(0x594cf8)),
    "|\007",
    NFS4PI(NFS4D(0x594cfd)),
    NFS4PI(NFS4D(0x594d04)),
    "\177\007",
    NFS4PI(NFS4D(0x594d09)),
    NFS4PI(NFS4D(0x594d10)),
    "\204\007",
    NFS4PI(NFS4D(0x594d15)),
    NFS4PI(NFS4D(0x594d1c)),
    "\211\007",
    NFS4PI(NFS4D(0x594d21)),
    NFS4PI(NFS4D(0x594d2e)),
    "\212\007",
    NFS4PI(NFS4D(0x594d33)),
    NFS4PI(NFS4D(0x594d40)),
    "\214\007",
    NFS4PI(NFS4D(0x594d45)),
    NFS4PI(NFS4D(0x594d52)),
    "\217\007",
    NFS4PI(NFS4D(0x594d57)),
    NFS4PI(NFS4D(0x594d76)),
    "\220\007",
    NFS4PI(NFS4D(0x594d7b)),
    NFS4PI(NFS4D(0x594d9a)),
    "\233\007",
    NFS4PI(NFS4D(0x594d9f)),
    NFS4PI(NFS4D(0x594dac)),
    "\275\007",
    NFS4PI(NFS4D(0x594db1)),
    NFS4PI(NFS4D(0x594dc6)),
    "\303\007",
    NFS4PI(NFS4D(0x594dcb)),
    NFS4PI(NFS4D(0x594dde)),
    "\311\007",
    NFS4PI(NFS4D(0x594de3)),
    NFS4PI(NFS4D(0x594dec)),
    "\314\007",
    NFS4PI(NFS4D(0x594df1)),
    NFS4PI(NFS4D(0x594e04)),
    "\317\007",
    NFS4PI(NFS4D(0x594e09)),
    NFS4PI(NFS4D(0x594e19)),
    "\322\007",
    NFS4PI(NFS4D(0x594e1e)),
    NFS4PI(NFS4D(0x594e31)),
    "\323\007",
    NFS4PI(NFS4D(0x594e36)),
    NFS4PI(NFS4D(0x594e49)),
    "\324\007",
    NFS4PI(NFS4D(0x594e4e)),
    NFS4PI(NFS4D(0x594e61)),
    "\327\007",
    NFS4PI(NFS4D(0x594e66)),
    NFS4PI(NFS4D(0x594e7b)),
    "(\010",
    NFS4PI(NFS4D(0x594e80)),
    NFS4PI(NFS4D(0x594e96)),
    "\332\007",
    NFS4PI(NFS4D(0x594e9b)),
    NFS4PI(NFS4D(0x594eae)),
    "\335\007",
    NFS4PI(NFS4D(0x594eb3)),
    NFS4PI(NFS4D(0x594ec3)),
    "\342\007",
    NFS4PI(NFS4D(0x594ec8)),
    NFS4PI(NFS4D(0x594ede)),
    ".\010",
    NFS4PI(NFS4D(0x594ee3)),
    NFS4PI(NFS4D(0x594ef2)),
    "1\010",
    NFS4PI(NFS4D(0x594ef7)),
    NFS4PI(NFS4D(0x594eff)),
    "4\010",
    NFS4PI(NFS4D(0x594f04)),
    NFS4PI(NFS4D(0x594f16)),
    "5\010",
    NFS4PI(NFS4D(0x594f1b)),
    NFS4PI(NFS4D(0x594f2d)),
    "P\010",
    NFS4PI(NFS4D(0x594f32)),
    NFS4PI(NFS4D(0x594f40)),
    "S\010",
    NFS4PI(NFS4D(0x594f45)),
    NFS4PI(NFS4D(0x594f52)),
    ":\007",
    NFS4PI(NFS4D(0x594f57)),
    NFS4PI(NFS4D(0x594f6a)),
    ";\007",
    NFS4PI(NFS4D(0x594f6f)),
    {0},
    NFS4PIA({(int *)NFS4D(0x594f82),
        (int *)NFS4D(0x594f87),
        (int *)NFS4D(0x594f8c),
        (int *)NFS4D(0x594f91),
        (int *)NFS4D(0x594f96),
        (int *)NFS4D(0x594f9b),
        (int *)NFS4D(0x594fa0),
        (int *)NFS4D(0x594fa5),
        (int *)NFS4D(0x594faa),
        (int *)NFS4D(0x594faf),
        (int *)NFS4D(0x594fb4),
        (int *)NFS4D(0x594fb9)}),
    NFS4PIA({(int *)NFS4D(0x594fbe),
        (int *)NFS4D(0x594fc3),
        (int *)NFS4D(0x594fc8),
        (int *)NFS4D(0x594fcd),
        (int *)NFS4D(0x594fd2),
        (int *)NFS4D(0x594fd7),
        (int *)NFS4D(0x594fdc),
        (int *)NFS4D(0x594fe1),
        (int *)NFS4D(0x594fe6),
        (int *)NFS4D(0x594feb),
        (int *)NFS4D(0x594ff0),
        (int *)NFS4D(0x594ff5),
        (int *)NFS4D(0x594ffa),
        (int *)NFS4D(0x594fff),
        (int *)NFS4D(0x595004),
        (int *)NFS4D(0x595009),
        (int *)NFS4D(0x59500e),
        (int *)NFS4D(0x595013),
        (int *)NFS4D(0x595018),
        (int *)NFS4D(0x59501d),
        (int *)NFS4D(0x595022),
        (int *)NFS4D(0x595027),
        (int *)NFS4D(0x59502c)}),
    NFS4PIA({(int *)NFS4D(0x595031),
        (int *)NFS4D(0x595036),
        (int *)NFS4D(0x59503b),
        (int *)NFS4D(0x595040),
        (int *)NFS4D(0x595045),
        (int *)NFS4D(0x59504a),
        (int *)NFS4D(0x59504f)}),
    NFS4PIA({(int *)NFS4D(0x595054),
        (int *)NFS4D(0x595059),
        (int *)NFS4D(0x59505e),
        (int *)NFS4D(0x595063),
        (int *)NFS4D(0x595068),
        (int *)NFS4D(0x59506d),
        (int *)NFS4D(0x595072),
        (int *)NFS4D(0x595077),
        (int *)NFS4D(0x59507c),
        (int *)NFS4D(0x595081),
        (int *)NFS4D(0x595086)}),
    NFS4PIA({(int *)NFS4D(0x59508b),
        (int *)NFS4D(0x595090),
        (int *)NFS4D(0x595095),
        (int *)NFS4D(0x59509a),
        (int *)NFS4D(0x59509f)}),
    "\240\000\000\000\240\000\000\000\036\000\000\000\010",
    NFS4PI(NFS4D(0x5950a4)),
    "\204\000\000\000\204\000\000\000(\000\000\000\010",
    NFS4PI(NFS4D(0x5950c6)),
    "p\000\000\000p\000\000\0002\000\000\000\010",
    NFS4PI(NFS4D(0x5950dc)),
    "P\000\000\000P\000\000\000<\000\000\000\010",
    NFS4PI(NFS4D(0x5950ee)),
    "H\000\000\000H\000\000\000F\000\000\000\010",
    NFS4PI(NFS4D(0x595103)),
    "<\000\000\000<\000\000\000P\000\000\000\010",
    NFS4PI(NFS4D(0x595119)),
    "0\000\000\0000\000\000\000\310\000\000\000\017'",
    NFS4PI(NFS4D(0x595135)),
    NFS4PIA({(char *)NFS4D(0x595164),
        (char *)((void *)grid_test_bind_instance),
        (char *)((void *)grid_cb_return_zero_c),
        (char *)((void *)grid_cb_return_zero_b),
        (char *)((void *)grid_cb_return_zero_d),
        (char *)((void *)grid_test_set_flag_on_entries)}),
    "!",
    NFS4PI(NFS4D(0x59516d)),
    NFS4PI(((void *)career_set_handler_table)),
    {0},
    NFS4PI(((void *)career_enter_event_results)),
    NFS4PI(((void *)career_stub_ret0_a)),
    NFS4PI(((void *)career_stub_ret0_b)),
    " ",
    NFS4PI(NFS4D(0x595174)),
    NFS4PI(((void *)crtsel_bind_widget_table)),
    {0},
    NFS4PI(((void *)crtsel_init_screen)),
    NFS4PI(((void *)crtsel_cleanup_screen)),
    NFS4PI(((void *)crtsel_update_final_button)),
    "!",
    NFS4PI(NFS4D(0x59517d)),
    NFS4PI(((void *)crupg_bind_widget_table)),
    {0},
    NFS4PI(((void *)crupg_init_screen)),
    NFS4PI(((void *)crupg_select_current_car)),
    NFS4PI(((void *)crupg_set_title)),
    "\200",
    NFS4PI(NFS4D(0x595186)),
    NFS4PI(((void *)crcirc_bind_widget_table)),
    {0},
    NFS4PI(((void *)crcirc_init_screen)),
    NFS4PI(((void *)crcirc_stub_return0)),
    NFS4PI(((void *)crcirc_stub_return0_b)),
    " ",
    NFS4PI(NFS4D(0x59518f)),
    NFS4PI(((void *)crtier_bind_widget_table)),
    {0},
    NFS4PI(((void *)crtier_init_screen)),
    NFS4PI(((void *)crtier_stop_sound_free_banks)),
    NFS4PI(((void *)crtier_update_toggle_button_text)),
    " ",
    NFS4PI(NFS4D(0x595197)),
    NFS4PI(((void *)cr_garag_bind_widget_table)),
    {0},
    NFS4PI(((void *)cr_garag_init_screen)),
    NFS4PI(((void *)cr_garag_select_current_car)),
    NFS4PI(((void *)cr_garag_set_title_and_refresh)),
    "\200",
    NFS4PI(NFS4D(0x5951a0)),
    NFS4PI(((void *)crbuy_bind_widget_table)),
    {0},
    NFS4PI(((void *)crbuy_init_screen)),
    NFS4PI(((void *)crbuy_sync_selected_car)),
    NFS4PI(((void *)crbuy_refresh_car_info)),
    " ",
    NFS4PI(NFS4D(0x5951a8)),
    {0},
    NFS4PI(((void *)ui_enable_entries_by_state)),
    "\000\000\000\000\000\000\000\000!",
    NFS4PI(NFS4D(0x5951b0)),
    NFS4PI(((void *)setupscr_set_screen_data_a)),
    {0},
    NFS4PI(((void *)setupscr_update_screen_a)),
    NFS4PI(((void *)setupscr_stub_return_0_a)),
    NFS4PI(((void *)setupscr_pre_update_a)),
    " ",
    NFS4PI(NFS4D(0x5951b5)),
    {0},
    NFS4PI(((void *)cartune_init_screen)),
    NFS4PI(((void *)cartune_reset_mode)),
    "\000\000\000\000 ",
    NFS4PI(NFS4D(0x5951be)),
    {0},
    NFS4PI(((void *)carsel_init_p1)),
    NFS4PI(((void *)carsel_sync_car_p1)),
    NFS4PI(((void *)carsel_update_color_p1)),
    "\020",
    NFS4PI(NFS4D(0x5951c3)),
    {0},
    NFS4PI(((void *)carsel_init_p2)),
    NFS4PI(((void *)carsel_sync_car_p2)),
    NFS4PI(((void *)carsel_update_color_p2)),
    "\020",
    NFS4PI(NFS4D(0x5951c8)),
    NFS4PI(((void *)pres3d_cb_return_0)),
    {0},
    NFS4PI(((void *)pres3d_init_screen)),
    NFS4PI(((void *)pres3d_finish_speech)),
    NFS4PI(((void *)pres3d_cb_return_0_b)),
    "\023",
    NFS4PI(NFS4D(0x5951d0)),
    NFS4PI(((void *)fe_repair_set_object_data)),
    {0},
    NFS4PI(((void *)fe_repair_screen_reinit)),
    NFS4PI(((void *)fe_repair_free_3d_state)),
    NFS4PI(((void *)fe_repair_update_animations)),
    "\200",
    NFS4PI(NFS4D(0x5951d8)),
    {0},
    NFS4PI(((void *)fe_repair_screen_init)),
    NFS4PI(((void *)fe_repair_free_3d_state)),
    NFS4PI(((void *)fe_repair_update_animations)),
    "\200",
    NFS4PI(NFS4D(0x5951e0)),
    {0},
    NFS4PI(((void *)carsel_init_opponent_p2)),
    NFS4PI(((void *)carsel_set_opponent_car)),
    NFS4PI(((void *)carsel_init_opponent_p1)),
    " ",
    NFS4PI(NFS4D(0x5951e9)),
    NFS4PI(((void *)trksel_set_screen_data)),
    {0},
    NFS4PI(((void *)trksel_screen_init)),
    NFS4PI(((void *)trksel_reset_description_state)),
    NFS4PI(((void *)trksel_update_description_speech)),
    "!",
    NFS4PI(NFS4D(0x5951f2)),
    {0},
    NFS4PI(((void *)pause_screen_init)),
    NFS4PI(((void *)pause_stub_return_0_496060)),
    NFS4PI(((void *)pause_screen_init_save_replay)),
    {0},
    NFS4PI(NFS4D(0x5951f8)),
    {0},
    NFS4PI(((void *)pause_stub_return_0_4964b0)),
    NFS4PI(((void *)pause_stub_return_0_4964d0)),
    "\000\000\000\000 ",
    NFS4PI(NFS4D(0x595200)),
    {0},
    NFS4PI(((void *)hudopt_p1_screen_init)),
    NFS4PI(((void *)hudopt_p1_apply)),
    {0},
    NFS4PI(NFS4D(0x595208)),
    {0},
    NFS4PI(((void *)hudopt_p2_screen_init)),
    NFS4PI(((void *)hudopt_p2_apply)),
    {0},
    NFS4PI(NFS4D(0x595210)),
    NFS4PI(((void *)audioopt_audio_set_item_table_b)),
    {0},
    NFS4PI(((void *)audioopt_audio_screen_enter)),
    NFS4PI(((void *)audioopt_audio_screen_exit)),
    NFS4PI(((void *)audioopt_audio_screen_update)),
    {0},
    NFS4PI(NFS4D(0x595218)),
    {0},
    NFS4PI(((void *)pause_screen_init_flagged_entry)),
    NFS4PI(((void *)pause_stub_return_0_4960c0)),
    {0},
    NFS4PI(NFS4D(0x595221)),
    NFS4PI(((void *)camopt_nop_ret0_b)),
    {0},
    NFS4PI(((void *)camopt_camopt_screen_init)),
    NFS4PI(((void *)camopt_camopt_on_menu_select)),
    NFS4PI(((void *)camopt_camopt_ensure_default)),
    {0},
    NFS4PI(NFS4D(0x59522a)),
    {0},
    NFS4PI(((void *)pause_screen_init_flagged_entry)),
    NFS4PI(((void *)pause_stub_return_0_4960c0)),
    {0},
    NFS4PI(NFS4D(0x595232)),
    {0},
    NFS4PI(((void *)pause_controls_screen_init)),
    NFS4PI(((void *)pause_controls_screen_exit)),
    NFS4PI(((void *)ctrlcfg_update_ok_button)),
    {0},
    NFS4PI(NFS4D(0x59523a)),
    {0},
    NFS4PI(((void *)pause_graphics_screen_init)),
    NFS4PI(((void *)pause_graphics_cancel_cb)),
    NFS4PI(((void *)pause_update_proj_tex_entry)),
    {0},
    NFS4PI(NFS4D(0x595242)),
    {0},
    NFS4PI(((void *)hudopt_screen_init)),
    NFS4PI(((void *)hudopt_cancel_handler)),
    NFS4PI(((void *)hudopt_layout_images)),
    "!",
    NFS4PI(NFS4D(0x595246)),
    {0},
    NFS4PI(((void *)fewid_set_assist_entries_flags)),
    "\000\000\000\000\000\000\000\000 ",
    NFS4PI(NFS4D(0x59524c)),
    NFS4PI(((void *)netmenu_stub_ret0_a)),
    {0},
    NFS4PI(((void *)netmenu_setup_screen_init)),
    NFS4PI(((void *)netmenu_stub_ret0_b)),
    NFS4PI(((void *)netmenu_setup_screen_update)),
    " ",
    NFS4PI(NFS4D(0x595255)),
    NFS4PI(((void *)setupscr_set_screen_data_b)),
    {0},
    NFS4PI(((void *)setupscr_update_screen_b)),
    NFS4PI(((void *)setupscr_stub_return_0_b)),
    NFS4PI(((void *)setupscr_pre_update_b)),
    " ",
    NFS4PI(NFS4D(0x59525e)),
    NFS4PI(((void *)netmenu_stub_ret0_c)),
    {0},
    NFS4PI(((void *)netmenu_connection_screen_init)),
    NFS4PI(((void *)netmenu_detect_connection_type)),
    NFS4PI(((void *)netmenu_stub_ret0_d)),
    " ",
    NFS4PI(NFS4D(0x595266)),
    {0},
    NFS4PI(((void *)logon_screen_init)),
    NFS4PI(((void *)logon_stub_return_0_b)),
    NFS4PI(((void *)logon_stub_return_0_a)),
    " ",
    NFS4PI(NFS4D(0x59526e)),
    {0},
    NFS4PI(((void *)persona_screen_init)),
    NFS4PI(((void *)persona_screen_free)),
    NFS4PI(((void *)persona_screen_update)),
    " ",
    NFS4PI(NFS4D(0x595277)),
    {0},
    NFS4PI(((void *)lobby_screen_setup)),
    NFS4PI(((void *)lobby_screen_free_buffer)),
    NFS4PI(((void *)lobby_list_update_buttons)),
    " ",
    NFS4PI(NFS4D(0x595280)),
    {0},
    NFS4PI(((void *)lobby_screen_init)),
    NFS4PI(((void *)lobby_screen_free)),
    NFS4PI(((void *)lobby_screen_update)),
    " ",
    NFS4PI(NFS4D(0x595289)),
    {0},
    NFS4PI(((void *)room_screen_init)),
    NFS4PI(((void *)room_noop_ret0)),
    NFS4PI(((void *)room_screen_update)),
    " ",
    NFS4PI(NFS4D(0x595291)),
    NFS4PI(((void *)netmenu_stub_ret0_e)),
    {0},
    NFS4PI(((void *)netmenu_join_screen_init)),
    NFS4PI(((void *)netmenu_stub_ret0_f)),
    NFS4PI(((void *)netmenu_join_screen_update)),
    " ",
    NFS4PI(NFS4D(0x595295)),
    {0},
    NFS4PI(((void *)ui_save_screen_init)),
    NFS4PI(((void *)ui_return_zero)),
    NFS4PI(((void *)ui_save_screen_update)),
    "!",
    NFS4PI(NFS4D(0x59529e)),
    NFS4PI(((void *)fe_set_object_data_table)),
    {0},
    NFS4PI(((void *)fe_screen_init_reset_idle)),
    {0},
    NFS4PI(((void *)fe_screen_update_idle_demo)),
    "!",
    NFS4PI(NFS4D(0x5952a4)),
    NFS4PI(((void *)fe_set_entry_draw_data)),
    {0},
    NFS4PI(((void *)fe_showcase_screen_init)),
    NFS4PI(((void *)fe_showcase_screen_exit)),
    NFS4PI(((void *)fe_showcase_screen_update)),
    "\023",
    NFS4PI(NFS4D(0x5952ad)),
    {0},
    NFS4PI(((void *)fe_slides_screen_init)),
    NFS4PI(((void *)fe_screen_noop_a)),
    NFS4PI(((void *)fe_scroll_cutouts_update)),
    "\023",
    NFS4PI(NFS4D(0x5952b4)),
    {0},
    NFS4PI(((void *)fe_zoom_slider_init)),
    NFS4PI(((void *)fe_screen_noop_d)),
    NFS4PI(((void *)fe_screen_noop_c)),
    "\023",
    NFS4PI(NFS4D(0x5952bd)),
    {0},
    NFS4PI(((void *)fe_compare2_screen_init)),
    {0},
    NFS4PI(((void *)fe_compare2_screen_update)),
    "\021",
    NFS4PI(NFS4D(0x5952c5)),
    {0},
    NFS4PI(((void *)fe_compare_screen_init)),
    NFS4PI(((void *)fe_screen_noop_b)),
    NFS4PI(((void *)fe_compare_screen_update)),
    "\021",
    NFS4PI(NFS4D(0x5952ce)),
    NFS4PI(((void *)camopt_nop_ret0_b)),
    {0},
    NFS4PI(((void *)camopt_camopt_screen_init)),
    NFS4PI(((void *)camopt_camopt_on_menu_select)),
    NFS4PI(((void *)camopt_camopt_ensure_default)),
    "\001",
    NFS4PI(NFS4D(0x5952d5)),
    {0},
    NFS4PI(((void *)ui_credits_screen_init)),
    NFS4PI(((void *)ui_allow_arrow_keys_cb)),
    NFS4PI(((void *)ui_credits_update_photo)),
    "A",
    NFS4PI(NFS4D(0x5952dd)),
    {0},
    NFS4PI(((void *)results_screen_init)),
    NFS4PI(((void *)results_call_00526630)),
    NFS4PI(((void *)results_screen_update_cb)),
    {0},
    NFS4PI(NFS4D(0x5952e6)),
    {0},
    NFS4PI(((void *)ctrlcfg_screen_enter)),
    NFS4PI(((void *)ctrlcfg_screen_exit)),
    NFS4PI(((void *)ctrlcfg_update_ok_button)),
    "\001",
    NFS4PI(NFS4D(0x5952ef)),
    NFS4PI(((void *)gfxopt_set_default_focus_a)),
    {0},
    NFS4PI(((void *)gfxopt_snapshot_settings)),
    NFS4PI(((void *)gfxopt_refresh_selected_size)),
    NFS4PI(((void *)gfxopt_return_zero_a)),
    "\001",
    NFS4PI(NFS4D(0x5952f8)),
    NFS4PI(((void *)gfxopt_set_default_focus_b)),
    {0},
    NFS4PI(((void *)gfxopt_screen_init)),
    NFS4PI(((void *)gfxopt_return_zero_b)),
    NFS4PI(((void *)gfxopt_update_option_buttons)),
    "\001",
    NFS4PI(NFS4D(0x595300)),
    {0},
    NFS4PI(((void *)results_records_screen_init)),
    NFS4PI(((void *)results_save_records_cb)),
    NFS4PI(((void *)results_update_delete_button)),
    {0},
    NFS4PI(NFS4D(0x595308)),
    {0},
    NFS4PI(((void *)ui_joy_screen_init)),
    NFS4PI(((void *)ui_joy_screen_restore_saved)),
    "\000\000\000\000\001",
    NFS4PI(NFS4D(0x595311)),
    {0},
    NFS4PI(((void *)ui_joy_screen_init)),
    NFS4PI(((void *)ui_joy_screen_restore_saved)),
    {0},
    NFS4PI(NFS4D(0x595319)),
    NFS4PI(((void *)audioopt_audio_set_item_table_a)),
    {0},
    NFS4PI(((void *)audioopt_audio_store_slots)),
    NFS4PI(((void *)audioopt_audio_cb_dedupe_slots)),
    "\000\000\000\000\001",
    NFS4PI(NFS4D(0x595321)),
    NFS4PI(((void *)audioopt_nop_ret0_a)),
    {0},
    NFS4PI(((void *)audioopt_screen_layout_funtxt_a)),
    NFS4PI(((void *)audioopt_nop_ret0_c)),
    "\000\000\000\000\001",
    NFS4PI(NFS4D(0x595329)),
    NFS4PI(((void *)audioopt_nop_ret0_d)),
    {0},
    NFS4PI(((void *)audioopt_screen_layout_funtxt_b)),
    "\000\000\000\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x595332)),
    NFS4PI(((void *)audioopt_audio_set_item_table_b)),
    {0},
    NFS4PI(((void *)audioopt_audio_screen_enter)),
    NFS4PI(((void *)audioopt_audio_screen_exit)),
    NFS4PI(((void *)audioopt_audio_screen_update)),
    "!",
    NFS4PI(NFS4D(0x595338)),
    NFS4PI(((void *)fesliders_set_default_focus)),
    {0},
    NFS4PI(((void *)fesliders_screen_init)),
    NFS4PI(((void *)fesliders_apply_master)),
    "\000\000\000\000\001",
    NFS4PI(NFS4D(0x59533e)),
    NFS4PI(((void *)fesliders_set_default_focus)),
    {0},
    NFS4PI(((void *)fesliders_screen_init)),
    NFS4PI(((void *)fesliders_apply_master)),
    {0},
    NFS4PI(NFS4D(0x595346)),
    {0},
    NFS4PI(((void *)evdesc_screen_init)),
    NFS4PI(((void *)evdesc_screen_exit)),
    NFS4PI(((void *)evdesc_start_intro_speech)),
    "\003",
    NFS4PI(NFS4D(0x59534e)),
    {0},
    NFS4PI(((void *)fe_glam_screen_init)),
    NFS4PI(((void *)fe_glam_screen_exit)),
    "\000\000\000\000C",
    NFS4PI(NFS4D(0x595357)),
    NFS4PI(((void *)evpanel_init_screen)),
    {0},
    NFS4PI(((void *)evpanel_reinit_screen)),
    NFS4PI(((void *)evpanel_cb_return_0)),
    NFS4PI(((void *)evpanel_update_texts)),
    {0},
    NFS4PI(NFS4D(0x59535f)),
    NFS4PI(((void *)chatpnl_clear_input)),
    NFS4PI(((void *)chatpnl_return_zero)),
    NFS4PI(((void *)chatpnl_init_screen)),
    NFS4PI(((void *)chatpnl_exit_screen)),
    NFS4PI(((void *)chatpnl_update)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\031\003\030\003"
        "\274\001\000\000\303\001\304\001\000\000\373\002\374\002\000\000\031\003"
        "\030\003\000\000\033\003\032\003\000\000\030\003\031\003\000\000\031\003"
        "\000\000\374\002\373\002\000\000\026\003\025\003\000\000\220\003\230\003"
        "\237\003\000\000D\003E\003\000\000C\003B\003\000\000@\001S\001A\001\000"
        "\0000\0071\0072\007\000\000Q\012S\012W\012\000\000\030\003\031\003",
    1,
    {1, 0, 793, 792, 0, 780, 781, 782, 783, 784, 481},
    1,
    1,
    1,
    {1, 1, 0, 772, 773, 774, 775, 0, 754, 754, 754, 0, 753, 752, 751, 0, 753, 751, 793, 0, 753, 751, 793, 0, 750, 749, 748, 747, 0, 745, 746},
    1,
    {1, 0, 742, 744, 0, 793, 792, 741, 0, 793, 792, 741, 0, 793, 793, 793},
    1,
    1,
    {1, 0, 760, 661, 660, 665, 663, 662, 664},
    {0, 2, 1, 6, 4, 3, 5, 652, 653, 654, 655, 656, 657, 658, 659},
    1,
    1,
    {1, 1, 1, 1, 1, 1, 0, 320, 339, 321, 0, 965, 966, 0, 793, 267, 268, 266, 0, 793, 640, 641, 642, 643, 264, 0, 793, 638, 639, 264, 0, 793, 263, 262, 261, 260, 0, 258, 257, 0, 793, 633, 634, 635, 636, 637, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 628, 629, 630, 631, 632, 0, 708, 709, 0, 710},
    {711, 712},
    {713, 714, 715},
    {716, 717},
    {718, 719, 720, 727, 722, 723, 724, 728, 726, 0, 672},
    {673, 0, 707, 706},
    {674, 675, 676, 677, 678, 679, 680, 681, 682, 683, 684, 685, 686, 687, 688, 689, 690, 691, 692, 693, 694, 695, 696, 697, 0, 1010, 1011, 1012, 1013, 1014, 1017, 1019, 1020, 0, 793, 792, 0, 666, 667, 0, 668, 669},
    {671, 0, 459, 460, 461, 462, 463},
    {1, 1, 1, 1, 1},
    {528, 528, 528, 529, 529, 530, 530, 530, 530, 530, 528, 528, 528, 529, 529, 529, 530, 530, 530, 0, 294, 293, 297, 298, 295, 296, 297, 299, 297, 300, 297, 297, 297, 298, 297, 297, 297, 298, 297},
    {301, 302, 303, 304, 305, 306, 307},
    {308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319},
    {1, 1, 1},
    {1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1},
    {1, 0, 997, 998, 999, 1000, 1001, 0, 756, 757, 0, 937, 938, 939, 940, 0, 942, 941, 943, 944, 945, 946, 0, 976, 840, 841, 842, 843, 844, 845, 846, 847, 848, 0, 1156, 1157, 1158, 1159},
    "\004\004\005\004\010\004\010\004\000\000\010\000\011\000\000\000\030\003"
        "\300\001\301\001\031\003",
    NFS4PIA({NFS4D(0x595367),
        NFS4D(0x5c33d2),
        NFS4D(0x5c33cc)}),
    {0},
    NFS4PI(NFS4D(0x8af088)),
    NFS4PI(NFS4D(0x595374)),
    NFS4PI(NFS4D(0x5b3870)),
    NFS4PI(NFS4D(0x5b3860)),
    {0},
    NFS4PI(NFS4D(0x68c810)),
    NFS4PI(NFS4D(0x595381)),
    NFS4PI(NFS4D(0x68ab10)),
    NFS4PI(NFS4D(0x68bba8)),
    NFS4PI(NFS4D(0x68bc74)),
    NFS4PI(NFS4D(0x68ab08)),
    NFS4PI(NFS4D(0x595387)),
    NFS4PI(NFS4D(0x5b46b2)),
    NFS4PI(NFS4D(0x5b46be)),
    {0},
    NFS4PI(NFS4D(0x68ab04)),
    NFS4PI(NFS4D(0x595390)),
    NFS4PI(NFS4D(0x5b26dc)),
    NFS4PI(NFS4D(0x5b26f2)),
    {0},
    NFS4PI(NFS4D(0x7266bc)),
    NFS4PI(NFS4D(0x595398)),
    NFS4PI(NFS4D(0x5b2964)),
    NFS4PI(NFS4D(0x5b296c)),
    {0},
    NFS4PI(NFS4D(0x682520)),
    NFS4PI(NFS4D(0x5953a0)),
    NFS4PI(NFS4D(0x5b471a)),
    NFS4PI(NFS4D(0x5b4742)),
    {0},
    NFS4PI(NFS4D(0x7c4ce4)),
    NFS4PI(NFS4D(0x5953a7)),
    NFS4PI(NFS4D(0x5b46f2)),
    {0},
    NFS4PI(NFS4D(0x7c4ce4)),
    NFS4PI(NFS4D(0x5953b0)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4cfc)),
    NFS4PI(NFS4D(0x5953b8)),
    NFS4PI(NFS4D(0x5b44d6)),
    {0},
    NFS4PI(NFS4D(0x7c4ce8)),
    NFS4PI(NFS4D(0x5953bd)),
    NFS4PI(NFS4D(0x5b453e)),
    NFS4PI(NFS4D(0x5b4544)),
    {0},
    NFS4PI(NFS4D(0x7c4cf0)),
    NFS4PI(NFS4D(0x5953c7)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4cf4)),
    NFS4PI(NFS4D(0x5953d0)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4cf8)),
    NFS4PI(NFS4D(0x5953d6)),
    NFS4PI(NFS4D(0x679390)),
    NFS4PI(NFS4D(0x6793f6)),
    NFS4PI(NFS4D(0x67945c)),
    NFS4PI(NFS4D(0x68ab00)),
    NFS4PI(NFS4D(0x5953dc)),
    NFS4PI(NFS4D(0x5b44de)),
    NFS4PI(NFS4D(0x5b44e4)),
    {0},
    NFS4PI(NFS4D(0x7266c0)),
    NFS4PI(NFS4D(0x5953e0)),
    NFS4PI(NFS4D(0x5b44ac)),
    {0},
    NFS4PI(NFS4D(0x7c4b48)),
    NFS4PI(NFS4D(0x5953e6)),
    NFS4PI(NFS4D(0x5b44ac)),
    {0},
    NFS4PI(NFS4D(0x7c4b9c)),
    NFS4PI(NFS4D(0x5953ed)),
    NFS4PI(NFS4D(0x689fc0)),
    NFS4PI(NFS4D(0x5b2ea4)),
    NFS4PI(NFS4D(0x5b2f08)),
    NFS4PI(NFS4D(0x7c4b40)),
    NFS4PI(NFS4D(0x5953f2)),
    NFS4PI(NFS4D(0x689fc0)),
    NFS4PI(NFS4D(0x5b2ea4)),
    NFS4PI(NFS4D(0x5b2f08)),
    NFS4PI(NFS4D(0x7c4b94)),
    NFS4PI(NFS4D(0x5953f7)),
    NFS4PI(NFS4D(0x689fc0)),
    NFS4PI(NFS4D(0x5b2ea4)),
    NFS4PI(NFS4D(0x5b2fcc)),
    NFS4PI(NFS4D(0x68bfd4)),
    NFS4PI(NFS4D(0x595404)),
    NFS4PI(NFS4D(0x689fc0)),
    NFS4PI(NFS4D(0x5b2ea4)),
    NFS4PI(NFS4D(0x5b2f08)),
    NFS4PI(NFS4D(0x72b830)),
    NFS4PI(NFS4D(0x595410)),
    NFS4PI(NFS4D(0x689fc0)),
    NFS4PI(NFS4D(0x5b2ea4)),
    NFS4PI(NFS4D(0x5b2f08)),
    NFS4PI(NFS4D(0x72b848)),
    NFS4PI(NFS4D(0x59541c)),
    NFS4PI(NFS4D(0x689fc0)),
    NFS4PI(NFS4D(0x5b2ea4)),
    NFS4PI(NFS4D(0x5b2f08)),
    NFS4PI(NFS4D(0x72b84c)),
    NFS4PI(NFS4D(0x595428)),
    NFS4PI(NFS4D(0x68a022)),
    NFS4PI(NFS4D(0x5b3090)),
    NFS4PI(NFS4D(0x5b30fc)),
    NFS4PI(NFS4D(0x7c4d04)),
    NFS4PI(NFS4D(0x59542f)),
    NFS4PI(NFS4D(0x5b4484)),
    {0},
    NFS4PI(NFS4D(0x7c4b4c)),
    NFS4PI(NFS4D(0x59543b)),
    NFS4PI(NFS4D(0x5b4484)),
    {0},
    NFS4PI(NFS4D(0x7c4ba0)),
    NFS4PI(NFS4D(0x595448)),
    NFS4PI(NFS4D(0x5b44f0)),
    NFS4PI(NFS4D(0x5b44fe)),
    {0},
    NFS4PI(NFS4D(0x7c4bf4)),
    NFS4PI(NFS4D(0x595451)),
    NFS4PI(NFS4D(0x5b44c6)),
    {0},
    NFS4PI(NFS4D(0x7c4c9c)),
    NFS4PI(NFS4D(0x59545b)),
    NFS4PI(NFS4D(0x5b44ce)),
    {0},
    NFS4PI(NFS4D(0x7c4ca4)),
    NFS4PI(NFS4D(0x595462)),
    NFS4PI(NFS4D(0x5b4560)),
    NFS4PI(NFS4D(0x5b4568)),
    {0},
    NFS4PI(NFS4D(0x7266c4)),
    NFS4PI(NFS4D(0x595468)),
    NFS4PI(NFS4D(0x5b47d2)),
    {0},
    NFS4PI(NFS4D(0x7266c0)),
    NFS4PI(NFS4D(0x595478)),
    NFS4PI(NFS4D(0x5b44b2)),
    {0},
    NFS4PI(NFS4D(0x72b834)),
    NFS4PI(NFS4D(0x595482)),
    NFS4PI(NFS4D(0x5b4560)),
    {0},
    NFS4PI(NFS4D(0x7266c4)),
    NFS4PI(NFS4D(0x59548c)),
    NFS4PI(NFS4D(0x5b4560)),
    {0},
    NFS4PI(NFS4D(0x7266c4)),
    NFS4PI(NFS4D(0x595498)),
    NFS4PI(NFS4D(0x5b4560)),
    {0},
    NFS4PI(NFS4D(0x7266c4)),
    NFS4PI(NFS4D(0x5954a2)),
    NFS4PI(NFS4D(0x5b4560)),
    {0},
    NFS4PI(NFS4D(0x7266c4)),
    NFS4PI(NFS4D(0x5954ae)),
    NFS4PI(NFS4D(0x5b45b2)),
    {0},
    NFS4PI(NFS4D(0x7c4d10)),
    NFS4PI(NFS4D(0x5954b1)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4cb4)),
    NFS4PI(NFS4D(0x5954b9)),
    NFS4PI(NFS4D(0x5b4496)),
    {0},
    NFS4PI(NFS4D(0x7c4cb8)),
    NFS4PI(NFS4D(0x5954c3)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4cbc)),
    NFS4PI(NFS4D(0x5954cc)),
    NFS4PI(NFS4D(0x5b4820)),
    {0},
    NFS4PI(NFS4D(0x7c4cc0)),
    NFS4PI(NFS4D(0x5954d9)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4cc4)),
    NFS4PI(NFS4D(0x5954e3)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c4d0c)),
    NFS4PI(NFS4D(0x5954eb)),
    NFS4PI(NFS4D(0x5b458e)),
    NFS4PI(NFS4D(0x5b45a0)),
    {0},
    NFS4PI(NFS4D(0x7c4d00)),
    NFS4PI(NFS4D(0x5954f5)),
    NFS4PI(NFS4D(0x5b47c6)),
    NFS4PI(NFS4D(0x5b47ba)),
    {0},
    NFS4PI(NFS4D(0x7c4d38)),
    NFS4PI(NFS4D(0x595502)),
    NFS4PI(NFS4D(0x7274f8)),
    {0},
    NFS4PI(NFS4D(0x7c3d20)),
    NFS4PI(NFS4D(0x59550a)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d54)),
    NFS4PI(NFS4D(0x595518)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d38)),
    NFS4PI(NFS4D(0x595522)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d34)),
    NFS4PI(NFS4D(0x59552b)),
    NFS4PI(NFS4D(0x5b451c)),
    {0},
    NFS4PI(NFS4D(0x7c3d2c)),
    NFS4PI(NFS4D(0x595535)),
    NFS4PI(NFS4D(0x5b4524)),
    {0},
    NFS4PI(NFS4D(0x7c3d44)),
    NFS4PI(NFS4D(0x59553e)),
    NFS4PI(NFS4D(0x5b452c)),
    {0},
    NFS4PI(NFS4D(0x7c3d40)),
    NFS4PI(NFS4D(0x595547)),
    NFS4PI(NFS4D(0x5b4534)),
    {0},
    NFS4PI(NFS4D(0x7c3d3c)),
    NFS4PI(NFS4D(0x595551)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d48)),
    NFS4PI(NFS4D(0x595559)),
    NFS4PI(NFS4D(0x5b44ba)),
    {0},
    NFS4PI(NFS4D(0x7c3d50)),
    NFS4PI(NFS4D(0x595563)),
    NFS4PI(NFS4D(0x5b44c0)),
    {0},
    NFS4PI(NFS4D(0x7c3d4c)),
    NFS4PI(NFS4D(0x59556b)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d54)),
    NFS4PI(NFS4D(0x595573)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d58)),
    NFS4PI(NFS4D(0x59557c)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d5c)),
    NFS4PI(NFS4D(0x595587)),
    NFS4PI(NFS4D(0x5b447c)),
    {0},
    NFS4PI(NFS4D(0x7c3d30)),
    NFS4PI(NFS4D(0x59558f)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x7c3d64)),
    NFS4PI(NFS4D(0x595599)),
    NFS4PI(NFS4D(0x5b45ba)),
    {0},
    NFS4PI(NFS4D(0x728b10)),
    NFS4PI(NFS4D(0x5955a7)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x728b18)),
    NFS4PI(NFS4D(0x5955b4)),
    NFS4PI(NFS4D(0x5b45ee)),
    {0},
    NFS4PI(NFS4D(0x728b14)),
    NFS4PI(NFS4D(0x5955bf)),
    NFS4PI(NFS4D(0x5b45ca)),
    NFS4PI(NFS4D(0x5b4602)),
    {0},
    NFS4PI(NFS4D(0x728b1c)),
    NFS4PI(NFS4D(0x5955ca)),
    NFS4PI(NFS4D(0x5b45d8)),
    NFS4PI(NFS4D(0x5b4610)),
    {0},
    NFS4PI(NFS4D(0x728b20)),
    NFS4PI(NFS4D(0x5955d3)),
    NFS4PI(NFS4D(0x5b45e2)),
    {0},
    NFS4PI(NFS4D(0x728b28)),
    NFS4PI(NFS4D(0x5955db)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x728b28)),
    NFS4PI(NFS4D(0x5955e5)),
    NFS4PI(NFS4D(0x5b45f4)),
    {0},
    NFS4PI(NFS4D(0x728b34)),
    NFS4PI(NFS4D(0x5955f3)),
    NFS4PI(NFS4D(0x5b45c0)),
    {0},
    NFS4PI(NFS4D(0x728b38)),
    NFS4PI(NFS4D(0x595601)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x728b2c)),
    NFS4PI(NFS4D(0x59560e)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x728b30)),
    NFS4PI(NFS4D(0x59561b)),
    NFS4PI(NFS4D(0x5b4490)),
    {0},
    NFS4PI(NFS4D(0x728b24)),
    NFS4PI(NFS4D(0x595628)),
    NFS4PI(NFS4D(0x5b4626)),
    {0},
    NFS4PI(NFS4D(0x7c3ce0)),
    NFS4PI(NFS4D(0x595634)),
    NFS4PI(NFS4D(0x5b462c)),
    {0},
    NFS4PI(NFS4D(0x7c3ce8)),
    NFS4PI(NFS4D(0x59563e)),
    NFS4PI(NFS4D(0x5b4656)),
    {0},
    NFS4PI(NFS4D(0x7c3cec)),
    NFS4PI(NFS4D(0x59564a)),
    NFS4PI(NFS4D(0x5b469e)),
    {0},
    NFS4PI(NFS4D(0x689dec)),
    NFS4PI(NFS4D(0x595654)),
    NFS4PI(NFS4D(0x5b4650)),
    {0},
    NFS4PI(NFS4D(0x7c3ce4)),
    NFS4PI(NFS4D(0x59565e)),
    NFS4PI(NFS4D(0x5b468c)),
    {0},
    NFS4PI(NFS4D(0x7c3cf4)),
    NFS4PI(NFS4D(0x595668)),
    NFS4PI(NFS4D(0x5b4656)),
    {0},
    NFS4PI(NFS4D(0x7c3cf8)),
    NFS4PI(NFS4D(0x595674)),
    NFS4PI(NFS4D(0x5b46aa)),
    {0},
    NFS4PI(NFS4D(0x7c3d0c)),
    NFS4PI(NFS4D(0x59567e)),
    NFS4PI(NFS4D(0x5b4806)),
    {0},
    NFS4PI(NFS4D(0x7273a4)),
    NFS4PI(NFS4D(0x595684)),
    NFS4PI(NFS4D(0x5b4570)),
    {0},
    NFS4PI(NFS4D(0x7c3c98)),
    NFS4PI(NFS4D(0x59568c)),
    NFS4PI(NFS4D(0x5b4570)),
    {0},
    NFS4PI(NFS4D(0x7c3c9c)),
    NFS4PI(NFS4D(0x595694)),
    NFS4PI(NFS4D(0x5b4570)),
    {0},
    NFS4PI(NFS4D(0x7c3ca0)),
    NFS4PI(NFS4D(0x59569c)),
    NFS4PI(NFS4D(0x5b4570)),
    {0},
    NFS4PI(NFS4D(0x7c3ca4)),
    NFS4PI(NFS4D(0x5956a4)),
    NFS4PI(NFS4D(0x5b471a)),
    NFS4PI(NFS4D(0x5b4742)),
    {0},
    NFS4PI(NFS4D(0x72b40c)),
    NFS4PI(NFS4D(0x5956ab)),
    NFS4PI(NFS4D(0x5b44d6)),
    {0},
    NFS4PI(NFS4D(0x72b410)),
    NFS4PI(NFS4D(0x5956b2)),
    NFS4PI(NFS4D(0x5b8254)),
    {0},
    NFS4PI(NFS4D(0x72af24)),
    NFS4PI(NFS4D(0x5956bc)),
    NFS4PI(NFS4D(0x5b47e2)),
    {0},
    NFS4PI(NFS4D(0x72b818)),
    NFS4PI(NFS4D(0x5956c4)),
    NFS4PI(NFS4D(0x5b47d8)),
    {0},
    NFS4PI(NFS4D(0x72b820)),
    NFS4PI(NFS4D(0x5956cc)),
    NFS4PI(NFS4D(0x5b47f0)),
    {0},
    NFS4PI(NFS4D(0x7c3d10)),
    NFS4PI(NFS4D(0x5956d8)),
    NFS4PI(NFS4D(0x5b47f0)),
    {0},
    NFS4PI(NFS4D(0x7c3d14)),
    NFS4PI(NFS4D(0x5956e3)),
    NFS4PI(NFS4D(0x5b47f0)),
    {0},
    NFS4PI(NFS4D(0x7c3d18)),
    NFS4PI(NFS4D(0x5956f0)),
    NFS4PI(NFS4D(0x68c450)),
    NFS4PI(NFS4D(0x5b37ec)),
    NFS4PI(NFS4D(0x5b380c)),
    NFS4PI(NFS4D(0x72672c)),
    NFS4PI(NFS4D(0x5956fa)),
    NFS4PI(NFS4D(0x5b4810)),
    {0},
    NFS4PI(NFS4D(0x72b830)),
    NFS4PI(NFS4D(0x595702)),
    NFS4PI(NFS4D(0x5be940)),
    NFS4PI(NFS4D(0x5be938)),
    {0},
    NFS4PI(NFS4D(0x59570a)),
    NFS4PI(NFS4D(0x5b481a)),
    {0},
    NFS4PI(NFS4D(0x7c3cc4)),
    NFS4PI(NFS4D(0x595715)),
    NFS4PI(NFS4D(0x5b449c)),
    {0},
    NFS4PI(NFS4D(0x8527c4)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\003\000\000\000\000\000\000\000\301",
    NFS4PI(NFS4D(0x595720)),
    "\004\000\000\000\000\000\000\000H",
    NFS4PI(((void *)fewid_stub_ret_arg_4ab260)),
    {0},
    NFS4PI(((void *)fewid_image_init_flags)),
    {0},
    NFS4PI(((void *)fewid_label_draw)),
    {0},
    NFS4PI(((void *)fewid_label_layout)),
    {0},
    NFS4PI(NFS4D(0x595721)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\005\000\000\000\000\000\000\000\010",
    NFS4PI(((void *)fewid_stub_ret_arg_4ab470)),
    {0},
    NFS4PI(((void *)fewid_image_load)),
    {0},
    NFS4PI(((void *)fewid_image_draw)),
    {0},
    NFS4PI(((void *)fewid_image_layout_50x50)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000*",
    NFS4PI(((void *)career_stub_identity)),
    NFS4PI(((void *)cardb_identity_a)),
    NFS4PI(((void *)cardb_identity_b)),
    NFS4PI(((void *)cardb_identity_c)),
    NFS4PI(((void *)career_stub_ret0_c)),
    NFS4PI(((void *)career_stub_ret0_d)),
    NFS4PI(((void *)career_stub_ret0_e)),
    NFS4PI(((void *)cardb_nop_ret0_c)),
    NFS4PI(((void *)career_stub_ret0_f)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\006\000\000\000\000\000\000\000@",
    NFS4PI(((void *)fewid_stub_ret_arg_4ad3c0)),
    {0},
    NFS4PI(((void *)fewid_button_init)),
    {0},
    NFS4PI(((void *)fewid_button_draw)),
    NFS4PI(((void *)fewid_button_key)),
    NFS4PI(((void *)fewid_button_layout)),
    NFS4PI(((void *)fewid_get_focus_code)),
    NFS4PI(((void *)fewid_button_update)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\026",
    NFS4PI(((void *)fewid_stub_ret_arg_4ae760)),
    {0},
    NFS4PI(((void *)fewid_dropdown_init)),
    {0},
    NFS4PI(((void *)fewid_dropdown_draw)),
    NFS4PI(((void *)fewid_dropdown_key)),
    NFS4PI(((void *)fewid_dropdown_layout)),
    NFS4PI(((void *)fewid_dropdown_edge_scroll)),
    NFS4PI(((void *)fewid_slide_panel_update)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\036",
    NFS4PI(((void *)fewid_snap_pos_if_flag80)),
    {0},
    NFS4PI(((void *)fewid_popuplist_init)),
    {0},
    NFS4PI(((void *)fewid_popuplist_draw)),
    NFS4PI(((void *)fewid_popuplist_key)),
    NFS4PI(((void *)fewid_popuplist_layout)),
    NFS4PI(((void *)fewid_popuplist_edge_scroll)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\037",
    NFS4PI(((void *)font_unused_identity)),
    {0},
    NFS4PI(((void *)font_init_dropdown_list)),
    {0},
    NFS4PI(((void *)font_draw_dropdown_list)),
    NFS4PI(((void *)font_dropdown_handle_key)),
    NFS4PI(((void *)font_layout_menu_buttons)),
    NFS4PI(((void *)font_unused_return_zero)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\007\000"
        "\000\000\000\000\000\000@",
    NFS4PI(((void *)fewid_stub_ret_arg_4af190)),
    {0},
    NFS4PI(((void *)fewid_checkbox_draw)),
    NFS4PI(((void *)fewid_checkbox_key)),
    NFS4PI(((void *)fewid_checkbox_layout)),
    {0},
    NFS4PI(NFS4D(0x595722)),
    "\000\000\000\000\031\000\000\000\000\000\000\000@",
    NFS4PI(((void *)ctrlcfg_stub_identity)),
    {0},
    NFS4PI(((void *)ctrlcfg_screen_init)),
    {0},
    NFS4PI(((void *)ctrlcfg_draw_screen)),
    NFS4PI(((void *)ctrlcfg_screen_input_handler)),
    NFS4PI(((void *)ctrlcfg_init_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\032\000\000\000\000\000"
        "\000\000\020",
    NFS4PI(((void *)fewid_stub_ret_arg_4af2f0)),
    NFS4PI(((void *)fewid_stub_ret_arg_4af3d0)),
    NFS4PI(((void *)fewid_gamelist_init)),
    NFS4PI(((void *)fewid_gamelist_free)),
    NFS4PI(((void *)fewid_gamelist_draw)),
    NFS4PI(((void *)fewid_gamelist_click)),
    NFS4PI(((void *)fewid_gamelist_layout)),
    NFS4PI(((void *)fewid_stub_ret0_4af780)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\034",
    NFS4PI(((void *)standings_return_arg)),
    NFS4PI(((void *)standings_stub_nop)),
    NFS4PI(((void *)standings_init)),
    {0},
    NFS4PI(((void *)standings_draw)),
    NFS4PI(((void *)standings_handle_key)),
    NFS4PI(((void *)standings_layout)),
    NFS4PI(((void *)standings_return_zero_a)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\035\000"
        "\000\000\000\000\000\000\010",
    NFS4PI(((void *)fe_return_arg_b)),
    {0},
    NFS4PI(((void *)fe_load_compare_images)),
    {0},
    NFS4PI(((void *)fe_draw_compare_stat_bars)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000'",
    NFS4PI(((void *)standings_popup_return_arg)),
    NFS4PI(((void *)standings_popup_return_arg2)),
    NFS4PI(((void *)standings_popup_load_images)),
    {0},
    NFS4PI(((void *)standings_popup_draw)),
    NFS4PI(((void *)standings_popup_handle_key)),
    NFS4PI(((void *)standings_popup_layout)),
    NFS4PI(((void *)standings_popup_return_zero2)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000&\000\000\000\000\000"
        "\000\000\030",
    NFS4PI(((void *)fxpart_stub_return_arg_a)),
    NFS4PI(((void *)fxpart_stub_return_arg_b)),
    NFS4PI(((void *)fxpart_clear_all_a)),
    NFS4PI(((void *)fxpart_clear_all_b)),
    NFS4PI(((void *)fxpart_screen_update_draw)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\015\000"
        "\000\000\000\000\000\000\231",
    NFS4PI(((void *)car3d_load_3dobj_archive)),
    NFS4PI(((void *)car3d_free_3dobj_archive)),
    NFS4PI(((void *)car3d_create_light_textures)),
    NFS4PI(((void *)car3d_clear_light_textures)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\014\000\000\000\000\000\000\000\020",
    NFS4PI(((void *)car3d_return_arg)),
    NFS4PI(((void *)car3d_return_arg2)),
    NFS4PI(((void *)car3d_init_widget)),
    NFS4PI(((void *)car3d_close_widget)),
    NFS4PI(((void *)car3d_update)),
    NFS4PI(((void *)car3d_return_zero)),
    NFS4PI(((void *)car3d_update_bounds)),
    NFS4PI(((void *)car3d_get_load_mode)),
    "\000\000\000\000\377\377\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\012",
    NFS4PI(((void *)grid_init_defaults)),
    NFS4PI(((void *)grid_free_cb)),
    NFS4PI(((void *)grid_load_style_images_cb)),
    NFS4PI(((void *)grid_clear_rows_cb)),
    NFS4PI(((void *)grid_draw)),
    NFS4PI(((void *)grid_key_handler)),
    NFS4PI(((void *)grid_update_screen_rect)),
    {0},
    NFS4PI(((void *)grid_cb_return_zero)),
    "\372\000}\000\372\000}\000\005\000\000\000\000\000\000\000\022\000\000"
        "\000\325\3714\377\000\000\000\000\355y8\377\377\377\377\377\370\350\350"
        "\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\010",
    NFS4PI(((void *)listbox_stub_noop_a)),
    NFS4PI(((void *)listbox_stub_noop_b)),
    NFS4PI(((void *)listbox_init)),
    NFS4PI(((void *)listbox_stub_noop_c)),
    NFS4PI(((void *)listbox_draw)),
    NFS4PI(((void *)listbox_input_handler)),
    NFS4PI(((void *)listbox_update_bounds)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\011",
    NFS4PI(((void *)txtlist_init)),
    NFS4PI(((void *)txtlist_free)),
    NFS4PI(((void *)txtlist_stub_ret_arg_4b3000)),
    NFS4PI(((void *)txtlist_stub_ret_arg_4b3020)),
    NFS4PI(((void *)txtlist_draw)),
    NFS4PI(((void *)txtlist_key)),
    NFS4PI(((void *)txtlist_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\013",
    NFS4PI(((void *)scrollbar_clear_callback)),
    NFS4PI(((void *)scrollbar_cb_nop_a)),
    NFS4PI(((void *)scrollbar_init)),
    NFS4PI(((void *)scrollbar_cb_nop_b)),
    NFS4PI(((void *)scrollbar_draw)),
    NFS4PI(((void *)scrollbar_key_handler)),
    NFS4PI(((void *)scrollbar_sync_rects)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\017\000\000\000\000\000\000\000@",
    NFS4PI(((void *)uiedit_int_init)),
    NFS4PI(((void *)uiedit_int_exit)),
    NFS4PI(((void *)uiedit_int_draw)),
    NFS4PI(((void *)uiedit_int_key)),
    NFS4PI(((void *)uiedit_int_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\016\000\000\000\000\000\000\000@",
    NFS4PI(((void *)uiedit_str_init)),
    NFS4PI(((void *)uiedit_str_exit)),
    NFS4PI(((void *)uiedit_str_draw)),
    NFS4PI(((void *)uiedit_str_key)),
    NFS4PI(((void *)uiedit_str_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\020\000\000\000"
        "\000\000\000\000@",
    NFS4PI(((void *)uiedit_byte_init)),
    NFS4PI(((void *)uiedit_byte_exit)),
    NFS4PI(((void *)uiedit_byte_draw)),
    NFS4PI(((void *)uiedit_byte_key)),
    NFS4PI(((void *)uiedit_byte_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\021\000\000\000\000\000"
        "\000\000@",
    NFS4PI(((void *)uiedit_float_init)),
    NFS4PI(((void *)uiedit_float_exit)),
    NFS4PI(((void *)uiedit_float_draw)),
    NFS4PI(((void *)uiedit_float_key)),
    NFS4PI(((void *)uiedit_float_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\022\000\000\000"
        "\000\000\000\000@",
    NFS4PI(((void *)uiedit_scaled_init)),
    NFS4PI(((void *)uiedit_scaled_exit)),
    NFS4PI(((void *)uiedit_scaled_draw)),
    NFS4PI(((void *)uiedit_scaled_key)),
    NFS4PI(((void *)uiedit_scaled_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\023\000\000\000"
        "\000\000\000\000\010",
    NFS4PI(((void *)fewid_caption_box_draw)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\033\000\000\000\000\000\000\000\010",
    NFS4PI(((void *)fewid_stub_ret_arg_4aac20)),
    NFS4PI(((void *)fewid_stub_ret_arg_4aac40)),
    {0},
    NFS4PI(((void *)fewid_stub_ret0_4aabf0)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\024\000\000\000\000\000\000\000@",
    NFS4PI(((void *)slider_snap_position)),
    NFS4PI(((void *)slider_return_arg)),
    NFS4PI(((void *)slider_init)),
    NFS4PI(((void *)slider_stub_nop)),
    NFS4PI(((void *)slider_draw)),
    NFS4PI(((void *)slider_handle_key)),
    NFS4PI(((void *)slider_update_bounds)),
    {0},
    NFS4PI(((void *)slider_update_layout)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\027",
    NFS4PI(((void *)colorsel_return_arg_a)),
    NFS4PI(((void *)colorsel_return_arg_b)),
    NFS4PI(((void *)colorsel_init)),
    {0},
    NFS4PI(((void *)colorsel_draw)),
    NFS4PI(((void *)colorsel_input)),
    NFS4PI(((void *)colorsel_layout)),
    {0},
    NFS4PI(((void *)colorsel_update)),
    {0},
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\030",
    NFS4PI(((void *)colpick_stub_identity)),
    NFS4PI(((void *)colpick_stub_empty)),
    NFS4PI(((void *)colpick_init)),
    {0},
    NFS4PI(((void *)colpick_draw)),
    NFS4PI(((void *)colpick_input_handler)),
    NFS4PI(((void *)colpick_copy_rect_fields)),
    NFS4PI(((void *)colpick_get_cursor_kind)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000 ",
    NFS4PI(((void *)fe_return_arg_d)),
    NFS4PI(((void *)fe_return_arg_c)),
    NFS4PI(((void *)fe_lookup_icon_ids)),
    NFS4PI(((void *)fe_free_buffer_if_set)),
    NFS4PI(((void *)fe_textbox_draw)),
    NFS4PI(((void *)fe_textbox_input)),
    NFS4PI(((void *)fe_textbox_init_scrollbar_rect)),
    {0},
    NFS4PI(NFS4D(0x595723)),
    "\000\000\003\000d\000d\000\003\000\000\000!\000\000\000\000\000\000\000H",
    NFS4PI(((void *)fewid_panel_draw)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\377\377"
        "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\000\000"
        "\003\000\000\000\000\000\000\000\000\000\000\000\042",
    NFS4PI(((void *)carview_stub_ret_arg_4b2670)),
    NFS4PI(((void *)carview_stub_ret_arg_4b2650)),
    NFS4PI(((void *)carview_init)),
    {0},
    NFS4PI(((void *)carview_draw)),
    NFS4PI(((void *)carview_key)),
    NFS4PI(((void *)carview_layout)),
    NFS4PI(((void *)carview_get_state_code)),
    "\000\000\000\000\000\000\000\000$",
    NFS4PI(((void *)vidwall_return_arg_a)),
    NFS4PI(((void *)vidwall_return_arg_b)),
    NFS4PI(((void *)vidwall_init_screen)),
    NFS4PI(((void *)vidwall_close_movies)),
    NFS4PI(((void *)vidwall_update)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000#",
    NFS4PI(((void *)dpad_return_arg_b)),
    NFS4PI(((void *)dpad_return_arg_a)),
    NFS4PI(((void *)dpad_load_images)),
    {0},
    NFS4PI(((void *)dpad_draw)),
    NFS4PI(((void *)dpad_input)),
    NFS4PI(((void *)dpad_layout)),
    NFS4PI(((void *)dpad_get_cursor_mode)),
    "\000\000\000\000\000\000\000\000\002\000\000\000\000\000\000\000\010\000"
        "\000\000@\001\360",
    NFS4PI(((void *)uianim_set_flag1)),
    NFS4PI(((void *)uianim_ret_arg_b)),
    NFS4PI(((void *)uianim_rewind)),
    NFS4PI(((void *)uianim_ret_arg_a)),
    NFS4PI(((void *)uianim_draw)),
    NFS4PI(((void *)uianim_nop_ret0_a)),
    NFS4PI(((void *)uianim_nop_ret0_b)),
    NFS4PI(((void *)uianim_nop_ret0_c)),
    NFS4PI(((void *)uianim_update)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        ")\000\000\000\000\000\000\000\000\000\000\000@\001\360",
    NFS4PI(((void *)barw_set_default_size)),
    NFS4PI(((void *)barw_identity_497420)),
    NFS4PI(((void *)barw_init_widget)),
    NFS4PI(((void *)barw_identity_497400)),
    NFS4PI(((void *)barw_draw_bar)),
    NFS4PI(((void *)barw_stub_return_0_497240)),
    NFS4PI(((void *)barw_stub_return_0_497280)),
    NFS4PI(((void *)barw_hit_test)),
    NFS4PI(((void *)barw_tick_animation)),
    "\232\231\231>333\077n\001\000\000^\000\000\000\015\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000(\000\000\000\000\000\000\000"
        "\000\000\000\000\321\000\222",
    NFS4PI(((void *)menu_panel_init)),
    NFS4PI(((void *)menu_panel_exit)),
    NFS4PI(((void *)menu_panel_refresh)),
    NFS4PI(((void *)menu_panel_cleanup)),
    NFS4PI(((void *)menu_panel_draw)),
    NFS4PI(((void *)menu_panel_key)),
    NFS4PI(((void *)menu_panel_layout)),
    NFS4PI(((void *)menu_stub_return_0)),
    NFS4PI(((void *)menu_panel_update)),
    "\001\000\000\000\000\000\000\000\000\000\000\000R\001\372\000\001\000"
        "\227\000\222\000A\001\360\377\021\000\020",
    3,
    NFS4PI((char *)NFS4D(0x595724)),
    NFS4PI(NFS4D(0x5b5010)),
    "\004",
    NFS4PI(NFS4D(0x59572a)),
    NFS4PI(NFS4D(0x5b506c)),
    "\005",
    NFS4PI(NFS4D(0x59572f)),
    NFS4PI(NFS4D(0x5b50e0)),
    "\006",
    NFS4PI(NFS4D(0x595735)),
    NFS4PI(NFS4D(0x5b51cc)),
    "\026",
    NFS4PI(NFS4D(0x59573c)),
    NFS4PI(NFS4D(0x5b5254)),
    "\036",
    NFS4PI(NFS4D(0x595744)),
    NFS4PI(NFS4D(0x5b52dc)),
    "\037",
    NFS4PI(NFS4D(0x59574d)),
    NFS4PI(NFS4D(0x5b5360)),
    "\032",
    NFS4PI(NFS4D(0x595755)),
    NFS4PI(NFS4D(0x5b54a4)),
    "\007",
    NFS4PI(NFS4D(0x595760)),
    NFS4PI(NFS4D(0x5b53e8)),
    "\014",
    NFS4PI(NFS4D(0x595769)),
    NFS4PI(NFS4D(0x5b57e4)),
    "\015",
    NFS4PI(NFS4D(0x59576f)),
    NFS4PI(NFS4D(0x5b578c)),
    "&",
    NFS4PI(NFS4D(0x59577c)),
    NFS4PI(NFS4D(0x5b5734)),
    "\010",
    NFS4PI(NFS4D(0x595786)),
    NFS4PI(NFS4D(0x5b59e0)),
    "\011",
    NFS4PI(NFS4D(0x59578e)),
    NFS4PI(NFS4D(0x5b5a98)),
    "\013",
    NFS4PI(NFS4D(0x595793)),
    NFS4PI(NFS4D(0x5b5b04)),
    "\016",
    NFS4PI(NFS4D(0x59579d)),
    NFS4PI(NFS4D(0x5b5c40)),
    "\017",
    NFS4PI(NFS4D(0x5957a6)),
    NFS4PI(NFS4D(0x5b5bb4)),
    "\020",
    NFS4PI(NFS4D(0x5957ac)),
    NFS4PI(NFS4D(0x5b5cb0)),
    "\021",
    NFS4PI(NFS4D(0x5957b3)),
    NFS4PI(NFS4D(0x5b5d30)),
    "\022",
    NFS4PI(NFS4D(0x5957bb)),
    NFS4PI(NFS4D(0x5b5dc4)),
    "\023",
    NFS4PI(NFS4D(0x5957c3)),
    NFS4PI(NFS4D(0x5b5e58)),
    "\024",
    NFS4PI(NFS4D(0x5957ce)),
    NFS4PI(NFS4D(0x5b5f10)),
    "\027",
    NFS4PI(NFS4D(0x5957d5)),
    NFS4PI(NFS4D(0x5b5fdc)),
    "\030",
    NFS4PI(NFS4D(0x5957e2)),
    NFS4PI(NFS4D(0x5b6064)),
    "\031",
    NFS4PI(NFS4D(0x5957ed)),
    NFS4PI(NFS4D(0x5b5448)),
    "\033",
    NFS4PI(NFS4D(0x5957f6)),
    NFS4PI(NFS4D(0x5b5eb4)),
    "\034",
    NFS4PI(NFS4D(0x5957fd)),
    NFS4PI(NFS4D(0x5b5538)),
    "'",
    NFS4PI(NFS4D(0x595805)),
    NFS4PI(NFS4D(0x5b5644)),
    "\035",
    NFS4PI(NFS4D(0x59580b)),
    NFS4PI(NFS4D(0x5b55e4)),
    " ",
    NFS4PI(NFS4D(0x595813)),
    NFS4PI(NFS4D(0x5b612c)),
    "!",
    NFS4PI(NFS4D(0x59581a)),
    NFS4PI(NFS4D(0x5b6194)),
    "\042",
    NFS4PI(NFS4D(0x59581f)),
    NFS4PI(NFS4D(0x5b620c)),
    "#",
    NFS4PI(NFS4D(0x59582a)),
    NFS4PI(NFS4D(0x5b62d8)),
    "$",
    NFS4PI(NFS4D(0x595832)),
    NFS4PI(NFS4D(0x5b6268)),
    "(",
    NFS4PI(NFS4D(0x59583a)),
    NFS4PI(NFS4D(0x5b6428)),
    "\012",
    NFS4PI(NFS4D(0x59583f)),
    NFS4PI(NFS4D(0x5b58fc)),
    ")",
    NFS4PI(NFS4D(0x595844)),
    NFS4PI(NFS4D(0x5b63b0)),
    "\002",
    NFS4PI(NFS4D(0x59584c)),
    NFS4PI(NFS4D(0x5b6334)),
    "*",
    NFS4PI(NFS4D(0x595851)),
    NFS4PI(NFS4D(0x5b5148)),
    {0},
    1,
    NFS4PI((char *)NFS4D(0x595859)),
    11,
    NFS4PI(NFS4D(0x68db3c)),
    "\001",
    NFS4PI(NFS4D(0x59585f)),
    "\001",
    NFS4PI(NFS4D(0x68db40)),
    "\001",
    NFS4PI(NFS4D(0x595861)),
    "\001",
    NFS4PI(NFS4D(0x68db42)),
    "\001",
    NFS4PI(NFS4D(0x595863)),
    "\001",
    NFS4PI(NFS4D(0x68db44)),
    "\001",
    NFS4PI(NFS4D(0x59586c)),
    "\005",
    NFS4PI(NFS4D(0x68db48)),
    "\001",
    NFS4PI(NFS4D(0x595871)),
    "\004",
    NFS4PI(NFS4D(0x68db4c)),
    "\001",
    NFS4PI(NFS4D(0x59587a)),
    "\001",
    NFS4PI(NFS4D(0x68db54)),
    "\001",
    NFS4PI(NFS4D(0x595883)),
    "\001",
    NFS4PI(NFS4D(0x68db56)),
    "\001",
    NFS4PI(NFS4D(0x59588c)),
    "\001",
    NFS4PI(NFS4D(0x68db58)),
    "\001",
    NFS4PI(NFS4D(0x59589a)),
    "\001",
    NFS4PI(NFS4D(0x68db58)),
    "\003",
    NFS4PI(NFS4D(0x5958aa)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    ")",
    NFS4PI(NFS4D(0x5958af)),
    "\002",
    NFS4PI(NFS4D(0x68dba4)),
    ")",
    NFS4PI(NFS4D(0x5958b4)),
    "\014",
    NFS4PI(NFS4D(0x68dba0)),
    "\002",
    NFS4PI(NFS4D(0x5958bb)),
    "\006",
    NFS4PI(NFS4D(0x68dbac)),
    "\002",
    NFS4PI(NFS4D(0x5958bf)),
    "\007",
    NFS4PI(NFS4D(0x68db90)),
    "\002",
    NFS4PI(NFS4D(0x5958c8)),
    "\002",
    NFS4PI(NFS4D(0x68db8c)),
    "\002",
    NFS4PI(NFS4D(0x5958d2)),
    "\007",
    NFS4PI(NFS4D(0x68db98)),
    "\004",
    NFS4PI(NFS4D(0x5958db)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\004",
    NFS4PI(NFS4D(0x5958e0)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\004",
    NFS4PI(NFS4D(0x5958e9)),
    "\004",
    NFS4PI(NFS4D(0x68db50)),
    "\004",
    NFS4PI(NFS4D(0x5958f2)),
    "\002",
    NFS4PI(NFS4D(0x68dba0)),
    "\004",
    NFS4PI(NFS4D(0x5958f8)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    "\004",
    NFS4PI(NFS4D(0x5958ff)),
    "\006",
    NFS4PI(NFS4D(0x68dba4)),
    "\004",
    NFS4PI(NFS4D(0x595905)),
    "\001",
    NFS4PI(NFS4D(0x68db96)),
    "\004",
    NFS4PI(NFS4D(0x59590a)),
    "\001",
    NFS4PI(NFS4D(0x68db94)),
    "\005",
    NFS4PI(NFS4D(0x595910)),
    "\004",
    NFS4PI(NFS4D(0x68db8c)),
    "\005",
    NFS4PI(NFS4D(0x595916)),
    "\004",
    NFS4PI(NFS4D(0x68db90)),
    "\005",
    NFS4PI(NFS4D(0x59591f)),
    "\001",
    NFS4PI(NFS4D(0x68db98)),
    "\005",
    NFS4PI(NFS4D(0x595929)),
    "\001",
    NFS4PI(NFS4D(0x68db9a)),
    "\026",
    NFS4PI(NFS4D(0x595935)),
    "\005",
    NFS4PI(NFS4D(0x68db90)),
    "\026",
    NFS4PI(NFS4D(0x59593a)),
    "\001",
    NFS4PI(NFS4D(0x68dbac)),
    "\026",
    NFS4PI(NFS4D(0x595945)),
    "\004",
    NFS4PI(NFS4D(0x68db50)),
    "\026",
    NFS4PI(NFS4D(0x59594e)),
    "\001",
    NFS4PI(NFS4D(0x68db94)),
    "\026",
    NFS4PI(NFS4D(0x595953)),
    "\001",
    NFS4PI(NFS4D(0x68db9a)),
    "\036",
    NFS4PI(NFS4D(0x59595b)),
    "\001",
    NFS4PI(NFS4D(0x68dbac)),
    "\036",
    NFS4PI(NFS4D(0x595966)),
    "\004",
    NFS4PI(NFS4D(0x68db50)),
    "\037",
    NFS4PI(NFS4D(0x59596f)),
    "\001",
    NFS4PI(NFS4D(0x68dbb0)),
    "\037",
    NFS4PI(NFS4D(0x59597a)),
    "\004",
    NFS4PI(NFS4D(0x68db50)),
    "\037",
    NFS4PI(NFS4D(0x595983)),
    "\001",
    NFS4PI(NFS4D(0x68db96)),
    "\006",
    NFS4PI(NFS4D(0x59598e)),
    "\005",
    NFS4PI(NFS4D(0x68db90)),
    "\006",
    NFS4PI(NFS4D(0x595993)),
    "\004",
    NFS4PI(NFS4D(0x68db94)),
    "\006",
    NFS4PI(NFS4D(0x59599c)),
    "\004",
    NFS4PI(NFS4D(0x68db98)),
    "\006",
    NFS4PI(NFS4D(0x5959a7)),
    "\001",
    NFS4PI(NFS4D(0x68dba6)),
    "\006",
    NFS4PI(NFS4D(0x5959ad)),
    "\004",
    NFS4PI(NFS4D(0x68db50)),
    "\006",
    NFS4PI(NFS4D(0x5959b6)),
    {0},
    NFS4PI(NFS4D(0x68dbaa)),
    "\006",
    NFS4PI(NFS4D(0x5959be)),
    "\001",
    NFS4PI(NFS4D(0x68dbac)),
    "\006",
    NFS4PI(NFS4D(0x5959c6)),
    "\001",
    NFS4PI(NFS4D(0x68dbae)),
    "\006",
    NFS4PI(NFS4D(0x5959cc)),
    "\001",
    NFS4PI(NFS4D(0x68dbb0)),
    "\006",
    NFS4PI(NFS4D(0x5959d2)),
    "\001",
    NFS4PI(NFS4D(0x68db9e)),
    "\006",
    NFS4PI(NFS4D(0x5959d7)),
    "\001",
    NFS4PI(NFS4D(0x68dba8)),
    "\007",
    NFS4PI(NFS4D(0x5959dd)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\007",
    NFS4PI(NFS4D(0x5959e2)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\007",
    NFS4PI(NFS4D(0x5959e8)),
    {0},
    NFS4PI(NFS4D(0x68db92)),
    "\014",
    NFS4PI(NFS4D(0x5959f4)),
    "\006",
    NFS4PI(NFS4D(0x68dbd8)),
    "\014",
    NFS4PI(NFS4D(0x595a01)),
    "\006",
    NFS4PI(NFS4D(0x68dbdc)),
    "\014",
    NFS4PI(NFS4D(0x595a0e)),
    "\006",
    NFS4PI(NFS4D(0x68dbe0)),
    "\014",
    NFS4PI(NFS4D(0x595a1b)),
    "\006",
    NFS4PI(NFS4D(0x68dba8)),
    "\014",
    NFS4PI(NFS4D(0x595a28)),
    "\006",
    NFS4PI(NFS4D(0x68dbac)),
    "\014",
    NFS4PI(NFS4D(0x595a35)),
    "\006",
    NFS4PI(NFS4D(0x68dbb0)),
    "\014",
    NFS4PI(NFS4D(0x595a42)),
    "\006",
    NFS4PI(NFS4D(0x68dbb4)),
    "\014",
    NFS4PI(NFS4D(0x595a52)),
    "\006",
    NFS4PI(NFS4D(0x68dbb8)),
    "\014",
    NFS4PI(NFS4D(0x595a62)),
    "\006",
    NFS4PI(NFS4D(0x68dbbc)),
    "\014",
    NFS4PI(NFS4D(0x595a72)),
    "\001",
    NFS4PI(NFS4D(0x68dbfc)),
    "\014",
    NFS4PI(NFS4D(0x595a7d)),
    "\001",
    NFS4PI(NFS4D(0x68dba4)),
    "\014",
    NFS4PI(NFS4D(0x595a86)),
    "\001",
    NFS4PI(NFS4D(0x68dbfe)),
    "\014",
    NFS4PI(NFS4D(0x595a91)),
    "\001",
    NFS4PI(NFS4D(0x68dc00)),
    "\014",
    NFS4PI(NFS4D(0x595a9f)),
    "\001",
    NFS4PI(NFS4D(0x68dc02)),
    "\014",
    NFS4PI(NFS4D(0x595aad)),
    "\007",
    NFS4PI(NFS4D(0x68dc34)),
    "\014",
    NFS4PI(NFS4D(0x595abc)),
    "\001",
    NFS4PI(NFS4D(0x68db8c)),
    "\011",
    NFS4PI(NFS4D(0x595ac6)),
    "\001",
    NFS4PI(NFS4D(0x68db8c)),
    "\011",
    NFS4PI(NFS4D(0x595ac8)),
    "\001",
    NFS4PI(NFS4D(0x68db8e)),
    "\010",
    NFS4PI(NFS4D(0x595ad1)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\010",
    NFS4PI(NFS4D(0x595ad7)),
    "\005",
    NFS4PI(NFS4D(0x68db90)),
    "\010",
    NFS4PI(NFS4D(0x595add)),
    "\005",
    NFS4PI(NFS4D(0x68db94)),
    "\010",
    NFS4PI(NFS4D(0x595ae3)),
    "\005",
    NFS4PI(NFS4D(0x68db98)),
    "\010",
    NFS4PI(NFS4D(0x595ae9)),
    "\005",
    NFS4PI(NFS4D(0x68db9c)),
    "\010",
    NFS4PI(NFS4D(0x595aef)),
    "\005",
    NFS4PI(NFS4D(0x68dba0)),
    "\010",
    NFS4PI(NFS4D(0x595af5)),
    "\005",
    NFS4PI(NFS4D(0x68dba4)),
    "\010",
    NFS4PI(NFS4D(0x595afb)),
    "\005",
    NFS4PI(NFS4D(0x68dba8)),
    "\010",
    NFS4PI(NFS4D(0x595b01)),
    "\005",
    NFS4PI(NFS4D(0x68dbac)),
    "\010",
    NFS4PI(NFS4D(0x595b07)),
    "\005",
    NFS4PI(NFS4D(0x68dbb0)),
    "\010",
    NFS4PI(NFS4D(0x595b0d)),
    "\005",
    NFS4PI(NFS4D(0x68dbb4)),
    "\010",
    NFS4PI(NFS4D(0x595b13)),
    "\001",
    NFS4PI(NFS4D(0x68dbc6)),
    "\010",
    NFS4PI(NFS4D(0x595b15)),
    "\001",
    NFS4PI(NFS4D(0x68dbc8)),
    "\010",
    NFS4PI(NFS4D(0x595b17)),
    "\001",
    NFS4PI(NFS4D(0x68dbc2)),
    "\010",
    NFS4PI(NFS4D(0x595b20)),
    "\001",
    NFS4PI(NFS4D(0x68dbc4)),
    "\010",
    NFS4PI(NFS4D(0x595b25)),
    {0},
    NFS4PI(NFS4D(0x68dbb8)),
    "\010",
    NFS4PI(NFS4D(0x595b29)),
    {0},
    NFS4PI(NFS4D(0x68dbb9)),
    "\010",
    NFS4PI(NFS4D(0x595b2d)),
    {0},
    NFS4PI(NFS4D(0x68dbba)),
    "\010",
    NFS4PI(NFS4D(0x595b31)),
    {0},
    NFS4PI(NFS4D(0x68dbbb)),
    "\010",
    NFS4PI(NFS4D(0x595b35)),
    {0},
    NFS4PI(NFS4D(0x68dbbc)),
    "\010",
    NFS4PI(NFS4D(0x595b39)),
    {0},
    NFS4PI(NFS4D(0x68dbbd)),
    "\010",
    NFS4PI(NFS4D(0x595b3d)),
    {0},
    NFS4PI(NFS4D(0x68dbbe)),
    "\010",
    NFS4PI(NFS4D(0x595b41)),
    {0},
    NFS4PI(NFS4D(0x68dbbf)),
    "\010",
    NFS4PI(NFS4D(0x595b45)),
    {0},
    NFS4PI(NFS4D(0x68dbc0)),
    "\010",
    NFS4PI(NFS4D(0x595b49)),
    {0},
    NFS4PI(NFS4D(0x68dbc1)),
    "\010",
    NFS4PI(NFS4D(0x595b4d)),
    "\004",
    NFS4PI(NFS4D(0x68dbe4)),
    "\013",
    NFS4PI(NFS4D(0x595b56)),
    "\001",
    NFS4PI(NFS4D(0x68db8c)),
    "\013",
    NFS4PI(NFS4D(0x595b58)),
    "\001",
    NFS4PI(NFS4D(0x68db8e)),
    "\016",
    NFS4PI(NFS4D(0x595b5a)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\017",
    NFS4PI(NFS4D(0x595b5f)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\020",
    NFS4PI(NFS4D(0x595b64)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\021",
    NFS4PI(NFS4D(0x595b69)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\022",
    NFS4PI(NFS4D(0x595b6e)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\016",
    NFS4PI(NFS4D(0x595b73)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\017",
    NFS4PI(NFS4D(0x595b7a)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\020",
    NFS4PI(NFS4D(0x595b81)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\021",
    NFS4PI(NFS4D(0x595b88)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\022",
    NFS4PI(NFS4D(0x595b8f)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\017",
    NFS4PI(NFS4D(0x595b96)),
    {0},
    NFS4PI(NFS4D(0x68db92)),
    "\020",
    NFS4PI(NFS4D(0x595b9e)),
    {0},
    NFS4PI(NFS4D(0x68db92)),
    "\021",
    NFS4PI(NFS4D(0x595ba6)),
    {0},
    NFS4PI(NFS4D(0x68db92)),
    "\022",
    NFS4PI(NFS4D(0x595bae)),
    {0},
    NFS4PI(NFS4D(0x68db92)),
    "\017",
    NFS4PI(NFS4D(0x595bb6)),
    "\002",
    NFS4PI(NFS4D(0x68db94)),
    "\020",
    NFS4PI(NFS4D(0x595bba)),
    {0},
    NFS4PI(NFS4D(0x68db93)),
    "\021",
    NFS4PI(NFS4D(0x595bbe)),
    "\006",
    NFS4PI(NFS4D(0x68db94)),
    "\022",
    NFS4PI(NFS4D(0x595bc2)),
    "\002",
    NFS4PI(NFS4D(0x68db94)),
    "\017",
    NFS4PI(NFS4D(0x595bc6)),
    "\002",
    NFS4PI(NFS4D(0x68db98)),
    "\020",
    NFS4PI(NFS4D(0x595bca)),
    {0},
    NFS4PI(NFS4D(0x68db94)),
    "\021",
    NFS4PI(NFS4D(0x595bce)),
    "\006",
    NFS4PI(NFS4D(0x68db98)),
    "\022",
    NFS4PI(NFS4D(0x595bd2)),
    "\002",
    NFS4PI(NFS4D(0x68db98)),
    "\017",
    NFS4PI(NFS4D(0x595bd6)),
    {0},
    NFS4PI(NFS4D(0x68db9c)),
    "\020",
    NFS4PI(NFS4D(0x595bdf)),
    {0},
    NFS4PI(NFS4D(0x68db95)),
    "\021",
    NFS4PI(NFS4D(0x595be8)),
    {0},
    NFS4PI(NFS4D(0x68db9c)),
    "\022",
    NFS4PI(NFS4D(0x595bf1)),
    {0},
    NFS4PI(NFS4D(0x68db9c)),
    "\017",
    NFS4PI(NFS4D(0x595bfa)),
    "\005",
    NFS4PI(NFS4D(0x68dba0)),
    "\020",
    NFS4PI(NFS4D(0x595c01)),
    "\005",
    NFS4PI(NFS4D(0x68db98)),
    "\021",
    NFS4PI(NFS4D(0x595c08)),
    "\005",
    NFS4PI(NFS4D(0x68dba0)),
    "\022",
    NFS4PI(NFS4D(0x595c0f)),
    "\005",
    NFS4PI(NFS4D(0x68dba0)),
    "\017",
    NFS4PI(NFS4D(0x595c16)),
    "\005",
    NFS4PI(NFS4D(0x68dba4)),
    "\020",
    NFS4PI(NFS4D(0x595c1d)),
    "\005",
    NFS4PI(NFS4D(0x68db9c)),
    "\021",
    NFS4PI(NFS4D(0x595c24)),
    "\005",
    NFS4PI(NFS4D(0x68dba4)),
    "\022",
    NFS4PI(NFS4D(0x595c2b)),
    "\005",
    NFS4PI(NFS4D(0x68dba4)),
    "\021",
    NFS4PI(NFS4D(0x595c32)),
    "\002",
    NFS4PI(NFS4D(0x68dbb0)),
    "\022",
    NFS4PI(NFS4D(0x595c3c)),
    "\002",
    NFS4PI(NFS4D(0x68dbb0)),
    "\023",
    NFS4PI(NFS4D(0x595c46)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\024",
    NFS4PI(NFS4D(0x595c4b)),
    {0},
    NFS4PI(NFS4D(0x68db8c)),
    "\024",
    NFS4PI(NFS4D(0x595c57)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    "\024",
    NFS4PI(NFS4D(0x595c62)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\024",
    NFS4PI(NFS4D(0x595c67)),
    {0},
    NFS4PI(NFS4D(0x68db8d)),
    "\024",
    NFS4PI(NFS4D(0x595c6f)),
    {0},
    NFS4PI(NFS4D(0x68db8e)),
    "\024",
    NFS4PI(NFS4D(0x595c78)),
    {0},
    NFS4PI(NFS4D(0x68db8f)),
    "\024",
    NFS4PI(NFS4D(0x595c7e)),
    "\006",
    NFS4PI(NFS4D(0x68db94)),
    "\024",
    NFS4PI(NFS4D(0x595c83)),
    "\006",
    NFS4PI(NFS4D(0x68db98)),
    "\024",
    NFS4PI(NFS4D(0x595c8b)),
    "\006",
    NFS4PI(NFS4D(0x68dba4)),
    "\024",
    NFS4PI(NFS4D(0x595c92)),
    "\006",
    NFS4PI(NFS4D(0x68db9c)),
    "\024",
    NFS4PI(NFS4D(0x595c9a)),
    "\006",
    NFS4PI(NFS4D(0x68dba8)),
    "\024",
    NFS4PI(NFS4D(0x595ca1)),
    "\006",
    NFS4PI(NFS4D(0x68dba0)),
    "\024",
    NFS4PI(NFS4D(0x595ca9)),
    "\006",
    NFS4PI(NFS4D(0x68dbac)),
    "\024",
    NFS4PI(NFS4D(0x595cb0)),
    "\005",
    NFS4PI(NFS4D(0x68dbb0)),
    "\024",
    NFS4PI(NFS4D(0x595cb5)),
    "\005",
    NFS4PI(NFS4D(0x68dbb4)),
    "\024",
    NFS4PI(NFS4D(0x595cc2)),
    "\005",
    NFS4PI(NFS4D(0x68dbb8)),
    "\025",
    NFS4PI(NFS4D(0x595ccf)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\025",
    NFS4PI(NFS4D(0x595cd5)),
    "\005",
    NFS4PI(NFS4D(0x68db90)),
    "\025",
    NFS4PI(NFS4D(0x595ce0)),
    "\005",
    NFS4PI(NFS4D(0x68db94)),
    "\025",
    NFS4PI(NFS4D(0x595ceb)),
    "\001",
    NFS4PI(NFS4D(0x68db98)),
    "\025",
    NFS4PI(NFS4D(0x595cf1)),
    "\001",
    NFS4PI(NFS4D(0x68db9a)),
    "\025",
    NFS4PI(NFS4D(0x595cf8)),
    "\001",
    NFS4PI(NFS4D(0x68db9c)),
    "\025",
    NFS4PI(NFS4D(0x595d03)),
    "\001",
    NFS4PI(NFS4D(0x68db9e)),
    "\025",
    NFS4PI(NFS4D(0x595d0e)),
    "\005",
    NFS4PI(NFS4D(0x68dba0)),
    "\025",
    NFS4PI(NFS4D(0x595d17)),
    "\005",
    NFS4PI(NFS4D(0x68dba4)),
    "\025",
    NFS4PI(NFS4D(0x595d20)),
    "\005",
    NFS4PI(NFS4D(0x68dba8)),
    "\025",
    NFS4PI(NFS4D(0x595d29)),
    "\005",
    NFS4PI(NFS4D(0x68dbac)),
    "\025",
    NFS4PI(NFS4D(0x595d32)),
    "\006",
    NFS4PI(NFS4D(0x68dbb0)),
    "\025",
    NFS4PI(NFS4D(0x595d3c)),
    "\006",
    NFS4PI(NFS4D(0x68dbb4)),
    "\025",
    NFS4PI(NFS4D(0x595d46)),
    "\002",
    NFS4PI(NFS4D(0x68dbb8)),
    "\027",
    NFS4PI(NFS4D(0x595d50)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\027",
    NFS4PI(NFS4D(0x595d55)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\027",
    NFS4PI(NFS4D(0x595d5c)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    "\030",
    NFS4PI(NFS4D(0x595d61)),
    "\005",
    NFS4PI(NFS4D(0x68dbf0)),
    "\030",
    NFS4PI(NFS4D(0x595d67)),
    "\005",
    NFS4PI(NFS4D(0x68dbf4)),
    "\030",
    NFS4PI(NFS4D(0x595d6d)),
    "\005",
    NFS4PI(NFS4D(0x68dbf8)),
    "\030",
    NFS4PI(NFS4D(0x595d75)),
    "\001",
    NFS4PI(NFS4D(0x68db8c)),
    "\030",
    NFS4PI(NFS4D(0x595d77)),
    "\001",
    NFS4PI(NFS4D(0x68db8e)),
    "\030",
    NFS4PI(NFS4D(0x595d79)),
    "\001",
    NFS4PI(NFS4D(0x68dbba)),
    "\030",
    NFS4PI(NFS4D(0x595d7d)),
    "\001",
    NFS4PI(NFS4D(0x68dbb8)),
    "\030",
    NFS4PI(NFS4D(0x595d81)),
    "\001",
    NFS4PI(NFS4D(0x68dbbc)),
    "\030",
    NFS4PI(NFS4D(0x595d85)),
    "\001",
    NFS4PI(NFS4D(0x68dbbe)),
    "\030",
    NFS4PI(NFS4D(0x595d89)),
    "\001",
    NFS4PI(NFS4D(0x68dbc2)),
    "\030",
    NFS4PI(NFS4D(0x595d8c)),
    "\001",
    NFS4PI(NFS4D(0x68dbc0)),
    "\030",
    NFS4PI(NFS4D(0x595d8f)),
    "\001",
    NFS4PI(NFS4D(0x68dbc4)),
    "\030",
    NFS4PI(NFS4D(0x595d92)),
    "\001",
    NFS4PI(NFS4D(0x68dbc6)),
    "\030",
    NFS4PI(NFS4D(0x595d95)),
    "\001",
    NFS4PI(NFS4D(0x68dbca)),
    "\030",
    NFS4PI(NFS4D(0x595d98)),
    "\001",
    NFS4PI(NFS4D(0x68dbc8)),
    "\030",
    NFS4PI(NFS4D(0x595d9b)),
    "\001",
    NFS4PI(NFS4D(0x68dbcc)),
    "\030",
    NFS4PI(NFS4D(0x595d9e)),
    "\001",
    NFS4PI(NFS4D(0x68dbce)),
    "\030",
    NFS4PI(NFS4D(0x595da1)),
    "\001",
    NFS4PI(NFS4D(0x68dbd2)),
    "\030",
    NFS4PI(NFS4D(0x595da5)),
    "\001",
    NFS4PI(NFS4D(0x68dbd0)),
    "\030",
    NFS4PI(NFS4D(0x595da9)),
    "\001",
    NFS4PI(NFS4D(0x68dbda)),
    "\030",
    NFS4PI(NFS4D(0x595daf)),
    "\001",
    NFS4PI(NFS4D(0x68dbd8)),
    "\030",
    NFS4PI(NFS4D(0x595db5)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\034",
    NFS4PI(NFS4D(0x595dba)),
    "\001",
    NFS4PI(NFS4D(0x68db8c)),
    "\034",
    NFS4PI(NFS4D(0x595dbd)),
    "\001",
    NFS4PI(NFS4D(0x68db8e)),
    "\034",
    NFS4PI(NFS4D(0x595dc0)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\034",
    NFS4PI(NFS4D(0x595dc3)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    "\034",
    NFS4PI(NFS4D(0x595dc6)),
    "\001",
    NFS4PI(NFS4D(0x68db94)),
    "\034",
    NFS4PI(NFS4D(0x595dc8)),
    "\001",
    NFS4PI(NFS4D(0x68db96)),
    "\032",
    NFS4PI(NFS4D(0x595dcf)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    "\032",
    NFS4PI(NFS4D(0x595dd4)),
    "\005",
    NFS4PI(NFS4D(0x68db90)),
    "\032",
    NFS4PI(NFS4D(0x595dde)),
    "\001",
    NFS4PI(NFS4D(0x68dba0)),
    " ",
    NFS4PI(NFS4D(0x595de5)),
    "\005",
    NFS4PI(NFS4D(0x68db8c)),
    " ",
    NFS4PI(NFS4D(0x595dea)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    " ",
    NFS4PI(NFS4D(0x595df3)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    " ",
    NFS4PI(NFS4D(0x595dfa)),
    "\001",
    NFS4PI(NFS4D(0x68db94)),
    " ",
    NFS4PI(NFS4D(0x595e00)),
    "\001",
    NFS4PI(NFS4D(0x68db96)),
    " ",
    NFS4PI(NFS4D(0x595e07)),
    "\001",
    NFS4PI(NFS4D(0x68db98)),
    " ",
    NFS4PI(NFS4D(0x595e15)),
    "\001",
    NFS4PI(NFS4D(0x68db9a)),
    "!",
    NFS4PI(NFS4D(0x595e23)),
    "\003",
    NFS4PI(NFS4D(0x68db8c)),
    "!",
    NFS4PI(NFS4D(0x595e2a)),
    "\003",
    NFS4PI(NFS4D(0x68db90)),
    "!",
    NFS4PI(NFS4D(0x595e31)),
    "\003",
    NFS4PI(NFS4D(0x68db94)),
    "!",
    NFS4PI(NFS4D(0x595e38)),
    "\003",
    NFS4PI(NFS4D(0x68db98)),
    "!",
    NFS4PI(NFS4D(0x595e3f)),
    "\001",
    NFS4PI(NFS4D(0x68db9c)),
    "!",
    NFS4PI(NFS4D(0x595e45)),
    "\001",
    NFS4PI(NFS4D(0x68db9e)),
    "!",
    NFS4PI(NFS4D(0x595e4c)),
    "\001",
    NFS4PI(NFS4D(0x68dba0)),
    "!",
    NFS4PI(NFS4D(0x595e56)),
    "\001",
    NFS4PI(NFS4D(0x68dba2)),
    "!",
    NFS4PI(NFS4D(0x595e5c)),
    "\001",
    NFS4PI(NFS4D(0x68dba8)),
    "$",
    NFS4PI(NFS4D(0x595e62)),
    "\002",
    NFS4PI(NFS4D(0x68db8c)),
    "$",
    NFS4PI(NFS4D(0x595e6a)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "$",
    NFS4PI(NFS4D(0x595e72)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    "$",
    NFS4PI(NFS4D(0x595e79)),
    "\004",
    NFS4PI(NFS4D(0x68db94)),
    "$",
    NFS4PI(NFS4D(0x595e80)),
    "\004",
    NFS4PI(NFS4D(0x68db9c)),
    "$",
    NFS4PI(NFS4D(0x595e87)),
    "\004",
    NFS4PI(NFS4D(0x68db98)),
    "$",
    NFS4PI(NFS4D(0x595e91)),
    "\004",
    NFS4PI(NFS4D(0x68dba0)),
    "(",
    NFS4PI(NFS4D(0x595e9b)),
    "\001",
    NFS4PI(NFS4D(0x68db9c)),
    "(",
    NFS4PI(NFS4D(0x595eab)),
    "\001",
    NFS4PI(NFS4D(0x68db98)),
    "(",
    NFS4PI(NFS4D(0x595eb1)),
    "\001",
    NFS4PI(NFS4D(0x68db9a)),
    "(",
    NFS4PI(NFS4D(0x595eb8)),
    "\001",
    NFS4PI(NFS4D(0x68db9e)),
    "(",
    NFS4PI(NFS4D(0x595ebf)),
    "\001",
    NFS4PI(NFS4D(0x68dba0)),
    "(",
    NFS4PI(NFS4D(0x595ec6)),
    "\001",
    NFS4PI(NFS4D(0x68dba2)),
    "(",
    NFS4PI(NFS4D(0x595ed7)),
    "\001",
    NFS4PI(NFS4D(0x68dba4)),
    "(",
    NFS4PI(NFS4D(0x595ee9)),
    "\001",
    NFS4PI(NFS4D(0x68dba6)),
    "(",
    NFS4PI(NFS4D(0x595efc)),
    "\001",
    NFS4PI(NFS4D(0x68dba8)),
    "(",
    NFS4PI(NFS4D(0x595f10)),
    "\007",
    NFS4PI(NFS4D(0x68db8e)),
    "\036",
    NFS4PI(NFS4D(0x595f18)),
    "\013\000\000\000\000\000\000\000\037",
    NFS4PI(NFS4D(0x595f1e)),
    "\013\000\000\000\000\000\000\000\012",
    NFS4PI(NFS4D(0x595f24)),
    "\001",
    NFS4PI(NFS4D(0x68db90)),
    "\012",
    NFS4PI(NFS4D(0x595f26)),
    "\001",
    NFS4PI(NFS4D(0x68db92)),
    "\012",
    NFS4PI(NFS4D(0x595f28)),
    "\001",
    NFS4PI(NFS4D(0x68db9c)),
    "\012",
    NFS4PI(NFS4D(0x595f34)),
    "\003",
    NFS4PI(NFS4D(0x68dba0)),
    "\012",
    NFS4PI(NFS4D(0x595f41)),
    "\003",
    NFS4PI(NFS4D(0x68dba4)),
    "\012",
    NFS4PI(NFS4D(0x595f4e)),
    "\003",
    NFS4PI(NFS4D(0x68dba8)),
    "\012",
    NFS4PI(NFS4D(0x595f5b)),
    "\003",
    NFS4PI(NFS4D(0x68dbac)),
    "\012",
    NFS4PI(NFS4D(0x595f67)),
    "\003",
    NFS4PI(NFS4D(0x68dbb0)),
    "\012",
    NFS4PI(NFS4D(0x595f6f)),
    "\010",
    NFS4PI(NFS4D(0x68db34)),
    "\012",
    NFS4PI(NFS4D(0x595f79)),
    "\011",
    NFS4PI(NFS4D(0x68db34)),
    "\012",
    NFS4PI(NFS4D(0x595f89)),
    "\012",
    NFS4PI(NFS4D(0x68db34)),
    "\000\000\000\000\000\000\000\000\002",
    -1,
    -1,
    -1,
    1,
    -1,
    1,
    -1,
    NFS4PIA({NFS4D(0x596368),
        NFS4D(0x59636c),
        NFS4D(0x596370),
        NFS4D(0x596374)}),
    "@\001\000\000S\001\000\000A\001",
    "name",
    0,
    NFS4PI(NFS4D(0x59640c)),
    {0},
    NFS4PI(((void *)fesliders_master_changed)),
    {0},
    NFS4PI(((void *)fesliders_refresh_master)),
    {0},
    0,
    NFS4PI(NFS4D(0x59641e)),
    {0},
    NFS4PI(((void *)fesliders_set_value1)),
    {0},
    NFS4PI(((void *)fesliders_refresh_value1)),
    {0},
    0,
    NFS4PI(NFS4D(0x596430)),
    {0},
    NFS4PI(((void *)fesliders_set_value0)),
    {0},
    NFS4PI(((void *)fesliders_refresh_value0)),
    {0},
    0,
    NFS4PI(NFS4D(0x596440)),
    {0},
    NFS4PI(((void *)fesliders_set_value2)),
    {0},
    NFS4PI(((void *)fesliders_refresh_value2)),
    {0},
    0,
    NFS4PI(NFS4D(0x59644d)),
    {0},
    NFS4PI(((void *)fesliders_set_value3_exclusive)),
    {0},
    NFS4PI(((void *)fesliders_refresh_value3)),
    {0},
    0,
    NFS4PI(NFS4D(0x59645c)),
    {0},
    NFS4PI(((void *)fesliders_set_value4_exclusive)),
    {0},
    NFS4PI(((void *)fesliders_refresh_value4)),
    {0},
    NFS4PI(NFS4D(0x59646b)),
    {0},
    NFS4PI(((void *)fesliders_restore_saved)),
    {0},
    -1,
    {-1, 0, 0, 0, 0, 7, 36, 57, 0, 0, 36, 52, 67, 80},
    {83, 16, 35, 56, 69, 82, 86, 68, 0, 0, 0, 0, 0, 1},
    {21, 0, 0, 0, 0, 19, 47, 64, 18, 31, 46, 59, 71, 80},
    {85, 29, 46, 61, 75, 85, 85, 76, 0, 0, 0, 0, 0, 13, 34},
    {0},
    NFS4PI(NFS4D(0x596536)),
    {0},
    NFS4PI(((void *)gfxopt_disable_if_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x59653f)),
    {0},
    NFS4PI(((void *)gfxopt_disable_and_hide_if_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x59654d)),
    {0},
    NFS4PI(((void *)gfxopt_restore_settings)),
    {0},
    {0},
    NFS4PI(NFS4D(0x596565)),
    {0},
    NFS4PI(((void *)gfxopt_show_if_setting_is_1)),
    {0},
    NFS4PI(NFS4D(0x596570)),
    {0},
    NFS4PI(((void *)gfxopt_disable_if_not_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x59657c)),
    {0},
    NFS4PI(((void *)gfxopt_disable_and_hide_if_not_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x596590)),
    {0},
    NFS4PI(((void *)gfxopt_disable_if_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x5965a0)),
    {0},
    NFS4PI(((void *)gfxopt_disable_if_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x5965b8)),
    {0},
    NFS4PI(((void *)gfxopt_disable_if_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x5965c6)),
    {0},
    NFS4PI(((void *)gfxopt_disable_if_hw_flag)),
    {0},
    NFS4PI(NFS4D(0x5965dc)),
    {0},
    NFS4PI(((void *)gfxopt_enable_if_mode_flag_clear)),
    {0},
    NFS4PI(NFS4D(0x5965e5)),
    {0},
    NFS4PI(((void *)gfxopt_hide_if_mode_flag_clear)),
    {0},
    NFS4PI(NFS4D(0x5965f3)),
    {0},
    NFS4PI(((void *)gfxopt_gamma_slider_changed)),
    {0},
    NFS4PI(NFS4D(0x596603)),
    {0},
    NFS4PI(((void *)gfxopt_restore_settings_refresh_gamma)),
    {0},
    0,
    NFS4PI(NFS4D(0x59661e)),
    {0},
    0,
    NFS4PI(NFS4D(0x59662f)),
    {0},
    0x1U,
    NFS4PI(NFS4D(0x596680)),
    {0},
    NFS4PI(NFS4D(0x596685)),
    {0},
    NFS4PI(NFS4D(0x59668a)),
    {0},
    NFS4PI(NFS4D(0x59668f)),
    {0},
    NFS4PI(NFS4D(0x596694)),
    {0},
    NFS4PI(NFS4D(0x596695)),
    {0},
    NFS4PI(NFS4D(0x596696)),
    {0},
    NFS4PI(NFS4D(0x59669b)),
    "\000\000\000\000\001",
    NFS4PI(NFS4D(0x5966a0)),
    {0},
    NFS4PI(NFS4D(0x5966a5)),
    {0},
    NFS4PI(NFS4D(0x5966aa)),
    {0},
    NFS4PI(NFS4D(0x5966af)),
    {0},
    NFS4PI(NFS4D(0x5966b4)),
    {0},
    NFS4PI(NFS4D(0x5966b5)),
    {0},
    NFS4PI(NFS4D(0x5966b6)),
    {0},
    NFS4PI(NFS4D(0x5966bb)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\001\000\000\000\004",
    NFS4PI(NFS4D(0x5966c0)),
    {0},
    NFS4PI(NFS4D(0x5966c1)),
    {0},
    NFS4PI(NFS4D(0x5966c2)),
    {0},
    NFS4PI(NFS4D(0x5966c3)),
    {0},
    NFS4PI(NFS4D(0x5966c4)),
    {0},
    NFS4PI(NFS4D(0x5966c5)),
    {0},
    NFS4PI(NFS4D(0x5966c6)),
    {0},
    NFS4PI(NFS4D(0x5966c7)),
    "\000\000\000\000\001\000\000\000\001\000\000\000\001\000\000\000\004",
    0,
    NFS4PI(NFS4D(0x5966c8)),
    {0},
    NFS4PI(((void *)grid_test_fill_rows)),
    {0},
    NFS4PI(NFS4D(0x5966cc)),
    {0},
    NFS4PI(((void *)grid_test_toggle_header)),
    {0},
    NFS4PI(NFS4D(0x5966d0)),
    {0},
    NFS4PI(((void *)grid_test_add_column)),
    {0},
    0,
    NFS4PI(NFS4D(0x5966d4)),
    {0},
    NFS4PI(((void *)grid_test_relayout)),
    {0},
    0,
    NFS4PI(NFS4D(0x5966d8)),
    {0},
    NFS4PI(((void *)grid_test_relayout_if_cols)),
    {0},
    NFS4PI(NFS4D(0x5966dc)),
    {0},
    NFS4PI(((void *)grid_test_cycle_select_mode)),
    {0},
    NFS4PI(NFS4D(0x5966e0)),
    {0},
    NFS4PI(((void *)grid_test_toggle_sortable)),
    {0},
    NFS4PI(NFS4D(0x5966e4)),
    {0},
    NFS4PI(((void *)grid_test_toggle_scrollbar)),
    {0},
    NFS4PI(NFS4D(0x5966e8)),
    {0},
    NFS4PI(((void *)grid_test_toggle_row_lines)),
    {0},
    NFS4PI(NFS4D(0x5966ec)),
    {0},
    NFS4PI(((void *)grid_test_toggle_border)),
    {0},
    0x1U,
    {1, 1, 1, 1, 1},
    {1, 1, 1},
    {1, 0, 0, 0, 0, 1},
    {1, 0, 0, 1},
    NFS4PI(NFS4D(0x596cdb)),
    "+",
    NFS4PI(NFS4D(0x596ce5)),
    "+",
    NFS4PI(NFS4D(0x596cef)),
    "+",
    NFS4PI(NFS4D(0x596cf9)),
    "\015\001\000\000\303",
    NFS4PI(NFS4D(0x596d03)),
    "+\000\000\000x",
    NFS4PI(NFS4D(0x596d0e)),
    "+\000\000\000x",
    NFS4PI(NFS4D(0x596d19)),
    "+\000\000\000x",
    NFS4PI(NFS4D(0x596d24)),
    "\331",
    NFS4PI(NFS4D(0x596d2e)),
    "\331",
    NFS4PI(NFS4D(0x596d38)),
    "\015\001\000\000\236",
    NFS4PI(NFS4D(0x596d42)),
    "\331\000\000\000x",
    NFS4PI(NFS4D(0x596d4d)),
    "\331\000\000\000x",
    NFS4PI(NFS4D(0x596d58)),
    "\003\001",
    NFS4PI(NFS4D(0x596d62)),
    "\003\001",
    NFS4PI(NFS4D(0x596d6c)),
    "\003\001",
    NFS4PI(NFS4D(0x596d76)),
    "\003\001\000\000x",
    NFS4PI(NFS4D(0x596d81)),
    "\003\001\000\000x",
    NFS4PI(NFS4D(0x596d8c)),
    "\003\001\000\000x",
    NFS4PI(NFS4D(0x596d97)),
    {0},
    NFS4PI(NFS4D(0x596da1)),
    "\000\000\000\000x",
    NFS4PI(NFS4D(0x596dac)),
    {0},
    NFS4PI(NFS4D(0x596db6)),
    "\000\000\000\000x",
    NFS4PI(NFS4D(0x596dc1)),
    "\000\000\000\000\344",
    NFS4PI(NFS4D(0x596dcb)),
    "\000\000\000\000\344",
    NFS4PI(NFS4D(0x596dd6)),
    "\023\001\000\000\344",
    NFS4PI(NFS4D(0x596de0)),
    "\023\001\000\000\344",
    NFS4PI(NFS4D(0x596deb)),
    "d",
    NFS4PI(NFS4D(0x596df5)),
    "\023\001\000\000\261",
    NFS4PI(NFS4D(0x596dff)),
    "\023\001\000\000H",
    NFS4PI(NFS4D(0x596e09)),
    "\023\001\000\000\300",
    NFS4PI(NFS4D(0x596e14)),
    "\000\000\000\000\266",
    NFS4PI(NFS4D(0x596e1e)),
    "\000\000\000\000\330",
    NFS4PI(NFS4D(0x596e28)),
    "\000\000\000\000\266",
    NFS4PI(NFS4D(0x596e33)),
    "\000\000\000\000\330",
    NFS4PI(NFS4D(0x596e3e)),
    "f\000\000\000&",
    NFS4PI(NFS4D(0x596e48)),
    "f\000\000\000z",
    NFS4PI(NFS4D(0x596e53)),
    "\003\001\000\000&",
    NFS4PI(NFS4D(0x596e5d)),
    "\003\001\000\000&",
    NFS4PI(NFS4D(0x596e67)),
    "\003\001\000\000\236",
    NFS4PI(NFS4D(0x596e72)),
    "\003\001\000\000\236",
    {0},
    NFS4PI(NFS4D(0x596ebe)),
    {0},
    NFS4PI(((void *)trksel_update_label_text)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x596ec2)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x596ed7)),
    {0},
    NFS4PI(((void *)trksel_enable_by_game_mode_a)),
    {0},
    NFS4PI(NFS4D(0x596edb)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596ef0)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f06)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f1a)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f2f)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f43)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f58)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f6e)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f85)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x596f9d)),
    {0},
    NFS4PI(((void *)trksel_disable_if_mode_1_2_4)),
    {0},
    NFS4PI(NFS4D(0x597026)),
    "\333\000\334\000\335",
    {0},
    NFS4PI(NFS4D(0x597253)),
    {0},
    NFS4PI(((void *)setupscr_show_message_a)),
    {0},
    NFS4PI(NFS4D(0x597263)),
    NFS4PI(NFS4D(0x7c4b30)),
    {0},
    NFS4PI(NFS4D(0x597274)),
    {0},
    NFS4PI(((void *)setupscr_disable_if_mode_1_or_2)),
    {0},
    NFS4PI(NFS4D(0x597289)),
    {0},
    NFS4PI(((void *)setupscr_disable_and_hide_if_mode_1_or_2)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x59729f)),
    {0},
    {0},
    NFS4PI(NFS4D(0x5972b4)),
    {0},
    NFS4PI(((void *)setupscr_show_message_a)),
    {0},
    NFS4PI(NFS4D(0x5972c4)),
    NFS4PI(NFS4D(0x7c4b30)),
    {0},
    NFS4PI(NFS4D(0x5972d5)),
    {0},
    NFS4PI(((void *)setupscr_disable_if_mode_1_or_2)),
    {0},
    NFS4PI(NFS4D(0x5972ea)),
    {0},
    NFS4PI(((void *)setupscr_disable_and_hide_if_mode_1_or_2)),
    {0},
    NFS4PI(0),
    NFS4PI(NFS4D(0x597300)),
    {0},
    NFS4PI(NFS4D(0x597315)),
    {0},
    NFS4PI(((void *)setupscr_show_message_b)),
    {0},
    NFS4PI(((void *)setupscr_enable_and_show_entry)),
    {0},
    NFS4PI(NFS4D(0x597325)),
    NFS4PI(NFS4D(0x7c4b84)),
    {0},
    NFS4PI(((void *)setupscr_enable_and_show_entry)),
    {0},
    1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    {11},
    "pb00",
    "pb04",
    "pb01",
    "pb03",
    "pb02",
    "\004\001",
    "F\000\004\001a\000\004\001|\000\004\001\227\000\004\001\262\000\004\001"
        "\315",
    "\377",
    "F\000\377\000X\000\377\000j\000\377\000|\000\377\000\216\000\377\000\240"
        "\000\377\000\262\000\377\000\304\000\377\000\326\000\377\000\350\000\377"
        "\000\372\000\377\000\014\001\377\000\036\001\377\0000\001\377\000B\001"
        "\377\000T\001\377\000f\001\377\000x\001\377\000\212\001\377\000\234\001"
        "\377\000\256\001",
    "q\002s\002\300\003s\002",
    "q\002s\002\300\003\341\001",
    "q\002s\002\300\003\015\003",
    "q\002s\002\300\003",
    "*\003s\002",
    0xffffffffU,
    0xffffffffU,
    {3, 5, 5},
    {3, 5, 5},
    "\377\002}\0032\002",
    {3, 5, 5},
    {0},
    NFS4PI(NFS4D(0x5978f4)),
    NFS4PI(NFS4D(0x5b3200)),
    {0},
    NFS4PI(NFS4D(0x5978fa)),
    {0},
    NFS4PI(((void *)career_call_5060d0_ret0)),
    {0},
    0,
    NFS4PI(NFS4D(0x597900)),
    {0},
    0,
    NFS4PI(NFS4D(0x597904)),
    {0},
    NFS4PI(NFS4D(0x597908)),
    NFS4PI(NFS4D(0x72b428)),
    {0},
    0,
    NFS4PI(NFS4D(0x59790c)),
    {0},
    0,
    NFS4PI(NFS4D(0x597911)),
    {0},
    0,
    NFS4PI(NFS4D(0x597916)),
    {0},
    0,
    NFS4PI(NFS4D(0x59791b)),
    {0},
    0,
    NFS4PI(NFS4D(0x597920)),
    {0},
    ".ffn",
    1.0,
    41,
    42,
    39,
    20,
    36,
    49,
    NFS4PI(NFS4D(0x597a8f)),
    {0},
    {0},    NFS4PI(/* g_fe_font_objs */
    NFS4D(0x597a9c)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000JLJ[\000"
        "\000\000\000KLJ[\000\000\000\000LLJ[\000\000\000\000MLXY\000\000\000\000"
        "NLXY\000\000\000\000OLXY\000\000\000\000LJ[\134\000\000\000\000][JLT\134"
        "\000\000PXOJ\134]\000\000VXWTNb\000\000VXXW\000\000\000\000S^YR]N[\000VJ"
        "MUJWM\000\134Tb_RN`\000K^b\000^Y9\000^Y:\000^Y;\000^Y<\000\000\000\000"
        "\000PJ]N\134\000\000\000JUU]RN[\134\000\000\000\000\000\000\000\000X^]Vb"
        "`Jb\000\000\000\000\000\000\000\000[N\134N]bJ",
    "KJ]Q^[\134]",
    NFS4PIA({(char *)NFS4D(0x5b84a8),
        (char *)NFS4D(0x5b84b0),
        (char *)NFS4D(0x5b84b8),
        (char *)NFS4D(0x5b84c0),
        (char *)NFS4D(0x5b84c8),
        (char *)NFS4D(0x5b84d0),
        (char *)NFS4D(0x5b84d8),
        (char *)NFS4D(0x5b84e0),
        (char *)NFS4D(0x5b84e8),
        (char *)NFS4D(0x5b84f0),
        (char *)NFS4D(0x5b84f8),
        (char *)NFS4D(0x5b8508),
        (char *)NFS4D(0x5b8510),
        (char *)NFS4D(0x5b8518),
        (char *)NFS4D(0x5b851c),
        (char *)NFS4D(0x5b8520),
        (char *)NFS4D(0x5b8524),
        (char *)NFS4D(0x5b8528),
        (char *)NFS4D(0x5b8530),
        (char *)NFS4D(0x5b8538),
        (char *)NFS4D(0x5b8548),
        (char *)NFS4D(0x5b8558)}),
    {49, 49, 49, 50, 50, 50, 51, 52, 53, 54, 55, 56, 12, 57, 58, 59, 60, 61, 62, 63},
    {0},
    "\005",
    "\014\003",
    "\265\003\000\000\003\000\000\000\005\000\000\000\017\003\000\000\332\000"
        "\000\000\002\000\000\000\005\000\000\000\016\003\000\000\326\000\000\000"
        "\001\000\000\000\005\000\000\000\015\003\000\000\325\000\000\000\000\000"
        "\000\000\002\000\000\000\375\002",
    {0},
    NFS4PI(NFS4D(0x597ac6)),
    {0},
    NFS4PI(((void *)fe_open_slot_menu_mode0)),
    {0},
    NFS4PI(((void *)fe_set_entry_flag1_if_enabled)),
    {0},
    NFS4PI(NFS4D(0x597aca)),
    {0},
    NFS4PI(((void *)fe_open_slot_menu_mode1)),
    {0},
    NFS4PI(((void *)fe_set_entry_flag1_if_enabled)),
    {0},
    0,
    NFS4PI(NFS4D(0x597ace)),
    {0},
    NFS4PI(((void *)fe_screen_show_driver_list)),
    {0},
    NFS4PI(((void *)fe_set_entry_flag1_if_enabled)),
    {0},
    NFS4PI(NFS4D(0x597ae2)),
    {0},
    NFS4PI(((void *)fe_start_save_flow)),
    {0},
    NFS4PI(NFS4D(0x597af7)),
    {0},
    NFS4PI(((void *)fe_set_entry_flag1_if_enabled)),
    {0},
    NFS4PI(NFS4D(0x597b08)),
    {0},
    NFS4PI(((void *)fe_set_entry_flag1_if_enabled)),
    {0},
    NFS4PI(NFS4D(0x597b0c)),
    {0},
    NFS4PI(((void *)fe_show_network_dialog)),
    {0},
    {1, 1},
    1,
    {0, 1, 2, 3, 4},
    0,
    NFS4PI(NFS4D(0x597d67)),
    {0},
    "\251\003\000\000\252\003\000\000\253\003\000\000\254\003\000\000x\001",
    {-1},
    {30, 25, 20, 16, 12, 8, 4},
    {10, 8, 6, 5, 4, 3, 2, 1, 15, 12, 9, 6, 4, 3, 2, 1, 20, 15, 12, 10, 8, 4, 3, 2},
    {10, 8, 6, 5, 4, 3, 2, 1, 12, 9, 7, 6, 4, 3, 2, 1, 14, 10, 8, 7, 6, 5, 3, 2},
    {12, 6, 4, 0, 0, 0, 0, 0, 14, 8, 6, 0, 0, 0, 0, 0, 16, 12, 9},
    {1, 4, 8, 10, 20, 40, 60, 80, 1, 6, 12, 15, 22, 50, 70, 90, 2, 8, 16, 20, 25, 60, 75, 100},
    1,
    NFS4PI(NFS4D(0x597de3)),
    NFS4PI(NFS4D(0x597de5)),
    NFS4PI(NFS4D(0x597de7)),
    NFS4PI(NFS4D(0x597de9)),
    NFS4PI(NFS4D(0x597deb)),
    NFS4PI(NFS4D(0x597ded)),
    NFS4PI(NFS4D(0x597def)),
    NFS4PI(NFS4D(0x597df1)),
    NFS4PI(NFS4D(0x597df3)),
    NFS4PI(NFS4D(0x597df5)),
    NFS4PIA({(char *)NFS4D(0x597df7),
        (char *)NFS4D(0x597dfc),
        (char *)NFS4D(0x597e01),
        (char *)NFS4D(0x597e06),
        (char *)NFS4D(0x597e0b),
        (char *)NFS4D(0x597e10),
        (char *)NFS4D(0x597e15),
        (char *)NFS4D(0x597e1a),
        (char *)NFS4D(0x597e1f)}),
    NFS4PIA({(char *)NFS4D(0x597e24),
        (char *)NFS4D(0x597e28),
        (char *)NFS4D(0x597e2c),
        (char *)NFS4D(0x597e30),
        (char *)NFS4D(0x597e34),
        (char *)NFS4D(0x597e38),
        (char *)NFS4D(0x597e3c),
        (char *)NFS4D(0x597e40),
        (char *)NFS4D(0x597e44)}),
    NFS4PIA({(char *)NFS4D(0x597e48),
        (char *)NFS4D(0x597e4c),
        (char *)NFS4D(0x597e50),
        (char *)NFS4D(0x597e54),
        (char *)NFS4D(0x597e58),
        (char *)NFS4D(0x597e5c),
        (char *)NFS4D(0x597e61),
        (char *)NFS4D(0x597e65),
        (char *)NFS4D(0x597e6a)}),
    NFS4PIA({(char *)NFS4D(0x597e6e),
        (char *)NFS4D(0x597e72),
        (char *)NFS4D(0x597e76),
        (char *)NFS4D(0x597e7a),
        (char *)NFS4D(0x597e7e),
        (char *)NFS4D(0x597e82),
        (char *)NFS4D(0x597e87),
        (char *)NFS4D(0x597e8b),
        (char *)NFS4D(0x597e90)}),
    {206, 431, 474, 253, 209, 403, 243, 557, 546},
    {277, 222, 307, 219, 283, 187, 233, 353, 212},
    NFS4PIA({(char *)NFS4D(0x597e94),
        (char *)NFS4D(0x597e99),
        (char *)NFS4D(0x597e9e),
        (char *)NFS4D(0x597ea3),
        (char *)NFS4D(0x597ea8),
        (char *)NFS4D(0x597ead),
        (char *)NFS4D(0x597eb2),
        (char *)NFS4D(0x597eb7),
        (char *)NFS4D(0x597ebc),
        (char *)NFS4D(0x597ec1),
        (char *)NFS4D(0x597ec6),
        (char *)NFS4D(0x597ecb),
        (char *)NFS4D(0x597ed0),
        (char *)NFS4D(0x597ed5),
        (char *)NFS4D(0x597eda),
        (char *)NFS4D(0x597edf),
        (char *)NFS4D(0x597ee4),
        (char *)NFS4D(0x597ee9),
        (char *)NFS4D(0x597eee),
        (char *)NFS4D(0x597ef3),
        (char *)NFS4D(0x597ef4),
        (char *)NFS4D(0x597ef9),
        (char *)NFS4D(0x597efe),
        (char *)NFS4D(0x597f03),
        (char *)NFS4D(0x597f04),
        (char *)NFS4D(0x597f09),
        (char *)NFS4D(0x597f0e),
        (char *)NFS4D(0x597f13),
        (char *)NFS4D(0x597f14),
        (char *)NFS4D(0x597f19),
        (char *)NFS4D(0x597f1e),
        (char *)NFS4D(0x597f23),
        (char *)NFS4D(0x597f24),
        (char *)NFS4D(0x597f29),
        (char *)NFS4D(0x597f2e),
        (char *)NFS4D(0x597f33)}),
    NFS4PIA({(int *)NFS4D(0x597f38),
        (int *)NFS4D(0x597f3d),
        (int *)NFS4D(0x597f42),
        (int *)NFS4D(0x597f47),
        (int *)NFS4D(0x597f4c),
        (int *)NFS4D(0x597f51),
        (int *)NFS4D(0x597f56),
        (int *)NFS4D(0x597f5b),
        (int *)NFS4D(0x597f60),
        (int *)NFS4D(0x597f65),
        (int *)NFS4D(0x597f6a),
        (int *)NFS4D(0x597f6f),
        (int *)NFS4D(0x597f74),
        (int *)NFS4D(0x597f79),
        (int *)NFS4D(0x597f7e),
        (int *)NFS4D(0x597f83),
        (int *)NFS4D(0x597f88),
        (int *)NFS4D(0x597f8d),
        (int *)NFS4D(0x597f92),
        (int *)NFS4D(0x597f97),
        (int *)NFS4D(0x597f9c),
        (int *)NFS4D(0x597fa1),
        (int *)NFS4D(0x597fa6),
        (int *)NFS4D(0x597fab),
        (int *)NFS4D(0x597fb0),
        (int *)NFS4D(0x597fb5),
        (int *)NFS4D(0x597fba),
        (int *)NFS4D(0x597fbf),
        (int *)NFS4D(0x597fc4),
        (int *)NFS4D(0x597fc9),
        (int *)NFS4D(0x597fce),
        (int *)NFS4D(0x597fd3),
        (int *)NFS4D(0x597fd8),
        (int *)NFS4D(0x597fdd),
        (int *)NFS4D(0x597fe2),
        (int *)NFS4D(0x597fe7)}),
    {4, 4, 4, 4, 3, 3, 3, 3, 4},
    {28, 48, 56, 48, 28, 8, 0, 8, 30},
    {0, 8, 28, 48, 56, 48, 28, 8, 30},
    {22, 42, 50, 42, 22, 2, -6, 2, 23},
    {-6, 2, 22, 42, 50, 42, 22, 2, 23},
    "cmh0",
    "cmg0",
    NFS4PIA({NFS4D(0x59813c),
        NFS4D(0x7414d0)}),
    NFS4PI(NFS4D(0x598145)),
    "\000\000\000\000\000\000\000\000\000\000\000\000UnReady",
    NFS4PI(NFS4D(0x598554)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\377\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\035",
    NFS4PI(NFS4D(0x59855c)),
    {0},
    NFS4PI(NFS4D(0x598560)),
    {0},
    NFS4PI(NFS4D(0x598565)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x59856a)),
    "\373\377\377\377\372\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\231\000\000\000\026",
    NFS4PI(NFS4D(0x59856f)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\377",
    NFS4PI(NFS4D(0x598574)),
    "\366\377\377\377\366\377\377\377E\000\000\000\025\000\000\000\002\000"
        "\000\000\000\000\000\000\000\000\000\000\217\000\000\000>",
    NFS4PI(NFS4D(0x598579)),
    {0},
    NFS4PI(NFS4D(0x598582)),
    {0},
    NFS4PI(NFS4D(0x598587)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x59858c)),
    "\373\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\204\000\000\000\026",
    NFS4PI(NFS4D(0x598591)),
    {0},
    NFS4PI(NFS4D(0x598598)),
    {0},
    NFS4PI(NFS4D(0x59859d)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x5985a2)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\004\000\000\000\376\377\377\377|\000\000\000\024",
    NFS4PI(NFS4D(0x5985a7)),
    "\004\001\000\000\300\001",
    NFS4PI(NFS4D(0x5985ae)),
    {0},
    NFS4PI(NFS4D(0x5985b3)),
    "\001\000\000\000\377",
    NFS4PI(NFS4D(0x5985b8)),
    "\365\377\377\377\367\377\377\377K\000\000\000\007\000\000\000\002\000"
        "\000\000\000\000\000\000\376\377\377\377\214\000\000\000\035",
    NFS4PI(NFS4D(0x5985bd)),
    "\222\001\000\000\306\001",
    NFS4PI(NFS4D(0x5985c4)),
    {0},
    NFS4PI(NFS4D(0x5985c9)),
    "\000\000\001\000\377",
    NFS4PI(NFS4D(0x5985ce)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377|\000\000\000\031",
    NFS4PI(NFS4D(0x5985d3)),
    "\005\002\000\000\307\001",
    NFS4PI(NFS4D(0x5985da)),
    {0},
    NFS4PI(NFS4D(0x5985df)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x5985e4)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\004\000\000\000\376\377\377\377|\000\000\000\024",
    NFS4PI(NFS4D(0x5985e9)),
    "\221\001\000\000\305\001",
    NFS4PI(NFS4D(0x5985f0)),
    "\001\000\001",
    NFS4PI(NFS4D(0x5985f5)),
    "\001\000\002\000\377",
    NFS4PI(NFS4D(0x5985fa)),
    "\375\377\377\377\374\377\377\377\014\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\031",
    NFS4PI(NFS4D(0x5985ff)),
    "\005\002\000\000\307\001",
    NFS4PI(NFS4D(0x598606)),
    {0},
    NFS4PI(NFS4D(0x59860b)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x598610)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\004\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x598615)),
    "\013\000\000\000\311\001",
    NFS4PI(NFS4D(0x59861c)),
    {0},
    NFS4PI(NFS4D(0x598621)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x598626)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x59862b)),
    "\007\000\000\000\264\001",
    NFS4PI(NFS4D(0x598632)),
    {0},
    NFS4PI(NFS4D(0x598637)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x59863c)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x598641)),
    "\013\000\000\000\311\001",
    NFS4PI(NFS4D(0x598648)),
    {0},
    NFS4PI(NFS4D(0x59864d)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x598652)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x598657)),
    "\004\000\000\000\236\001",
    NFS4PI(NFS4D(0x59865e)),
    {0},
    NFS4PI(NFS4D(0x598663)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x598668)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x59866d)),
    "\007\000\000\000\264\001",
    NFS4PI(NFS4D(0x598674)),
    {0},
    NFS4PI(NFS4D(0x598679)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x59867e)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x598683)),
    "\013\000\000\000\311\001",
    NFS4PI(NFS4D(0x59868a)),
    {0},
    NFS4PI(NFS4D(0x59868f)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x598694)),
    "\374\377\377\377\373\377\377\377\013\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\376\377\377\377z\000\000\000\024",
    NFS4PI(NFS4D(0x598699)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\377\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000i\000\000\000\024",
    NFS4PI(NFS4D(0x59869f)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\376\377\000\000"
        "\000\000\000\000\376\377\377",
    NFS4PI(NFS4D(0x5986a6)),
    "\334\377\377\377\334\377\377\377\235\000\000\000\357\377\377\377\000\000"
        "\000\000\342\377\377\377\345\377\377\377e\001\000\0006",
    NFS4PI(NFS4D(0x5986ab)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\377",
    NFS4PI(NFS4D(0x5986b2)),
    "\366\377\377\377\366\377\377\377\001\000\000\000P\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\323\000\000\0009",
    NFS4PI(NFS4D(0x5986b7)),
    {0},
    NFS4PI(NFS4D(0x5986be)),
    {0},
    NFS4PI(NFS4D(0x5986c3)),
    "\377\377\000\000\377",
    NFS4PI(NFS4D(0x5986c8)),
    "\372\377\377\377\371\377\377\377\017\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000o\000\000\000\024",
    NFS4PI(NFS4D(0x5986cd)),
    {0},
    NFS4PI(NFS4D(0x5986d4)),
    {0},
    NFS4PI(NFS4D(0x5986d9)),
    "\000\000\000\000\377",
    NFS4PI(NFS4D(0x5986de)),
    "\373\377\377\377\373\377\377\377\013\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\204\000\000\000\026\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\377",
    0,
    {12, 5, 2, 1, 4, 9, 16, 27, 30, 33},
    "#",
    {138, 173, 208, 243},
    {278, 313, 348, 383, 400, 420, 440},
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000\200\077",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000\200\077\000\000\200\077",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000\000\000\000\000\200\077",
    1234.0,
    1234,
    1234,
    -1,
    4,
    {256, 0, 0, 0, 0, 1073741824, -1090519040, 0, 1045220557, 1056964608, 1065353216, 1064514355, 0, -1, 16777215},
    "\000\000\240\077\000\000\200\277\000\000\360@9\216\343\274UUU\077\000"
        "\000\000\000\000\004\000\000\000\000\240\077\000\000\300\277\000\000\010"
        "A\253\252*\275\216\343x\077\000\000\000\000\000\005\000\000\000\000\240"
        "\077\000\000\000\300\000\000\030A9\216c\275\307q\134\077\000\000\000\000"
        "\000\006\000\000\000\000\240\077\000\000\300\277\000\000\010A\253\252*"
        "\275\000\000\000\077\000\000\000\000\200\007",
    {1.0, 0.0, -1.0},
    {1.0, 1.0, -1.0},
    NFS4PIA({(char *)NFS4D(0x5989d2),
        (char *)NFS4D(0x5989d9),
        (char *)NFS4D(0x5989e0),
        (char *)NFS4D(0x5989e7),
        (char *)NFS4D(0x5989ee)}),
    NFS4PIA({(char *)NFS4D(0x5989f5),
        (char *)NFS4D(0x5989fa),
        (char *)NFS4D(0x5989ff),
        (char *)NFS4D(0x598a04),
        (char *)NFS4D(0x598a09),
        (char *)NFS4D(0x598a0e),
        (char *)NFS4D(0x598a11),
        (char *)NFS4D(0x598a16),
        (char *)NFS4D(0x598a1a),
        (char *)NFS4D(0x598a1e),
        (char *)NFS4D(0x598a22),
        (char *)NFS4D(0x598a27),
        (char *)NFS4D(0x598a2c),
        (char *)NFS4D(0x598a31),
        (char *)NFS4D(0x598a36),
        (char *)NFS4D(0x598a3b),
        (char *)NFS4D(0x598a40),
        (char *)NFS4D(0x598a45),
        (char *)NFS4D(0x598a4a)}),
    {5, 5, 7, 5, 5, 5, 24, 13, 0, 2, 0, 15904, 0, 16146, 0, 16000, 0, 16146, 0, 16000, 0, 16158, 0, 15904, 0, 16158, 0, 2, 0, 16006, 0, 16146, 0, 16054, 0, 16146, 0, 16054, 0, 16158, 0, 16006, 0, 16158, 228, 17, 18, 0, 0, 0, 0, 16129, 0, 16100, 0, 16129, 0, 16100, 0, 16145, 0, 0, 0, 16145, 20, 0, 0, 0, 0, 16163, 0, 16104, 0, 16163, 0, 16104, 0, 16179, 0, 0, 0, 16179, 18, 17, 0, 0, 0, 15776, 0, 16146, 0, 15900, 0, 16146, 0, 15900, 0, 16162, 0, 15776, 0, 16162, 0, 0, 0, 0, 0, 16146, 0, 15768, 0, 16146, 0, 15768, 0, 16162, 0, 0, 0, 16162, 18, 17, 228, 0, 0, 15776, 0, 16146, 0, 15900, 0, 16146, 0, 15900, 0, 16162, 0, 15776, 0, 16162, 228, 0, 0, 0, 0, 16146, 0, 15768, 0, 16146, 0, 15768, 0, 16162, 0, 0, 0, 16162, 16, 16, 0, 0, 0, 16126, 0, 16148, 0, 16143, 0, 16148, 0, 16143, 0, 16163, 0, 16126, 0, 16163, 0, 0, 0, 16076, 0, 16148, 0, 16108, 0, 16148, 0, 16108, 0, 16164, 0, 16076, 0, 16164, 9, 15, 0, 1, 0, 16108, 0, 16148, 0, 16126, 0, 16148, 0, 16126, 0, 16163, 0, 16108, 0, 16163, 0, 1, 0, 16058, 0, 16148, 0, 16076, 0, 16148, 0, 16076, 0, 16163, 0, 16058, 0, 16163, 232, 16, 0, 0, 0, 0, 0, 16163, 0, 16102, 0, 16163, 0, 16102, 0, 16179, 0, 0, 0, 16179, 0, 0, 0, 0, 0, 16163, 0, 16102, 0, 16163, 0, 16102, 0, 16179, 0, 0, 0, 16179},
    NFS4PI(NFS4D(0x5b94b8)),
    {0},
    NFS4PI(NFS4D(0x5b946c)),
    NFS4PI(NFS4D(0x5b9504)),
    NFS4PI(NFS4D(0x5b9550)),
    NFS4PI(NFS4D(0x5b946c)),
    {0},
    NFS4PI(NFS4D(0x5b94b8)),
    {0},
    NFS4PI(NFS4D(0x5b946c)),
    NFS4PI(NFS4D(0x5b9504)),
    NFS4PI(NFS4D(0x5b9550)),
    NFS4PI(NFS4D(0x5b946c)),
    {0},
    NFS4PI(NFS4D(0x5b9634)),
    {0},
    NFS4PI(NFS4D(0x5b959c)),
    NFS4PI(NFS4D(0x5b95e8)),
    NFS4PI(NFS4D(0x5b95e8)),
    NFS4PI(NFS4D(0x5b95e8)),
    NFS4PI(NFS4D(0x5b95e8)),
    NFS4PI(NFS4D(0x5b94b8)),
    {0},
    NFS4PI(NFS4D(0x5b946c)),
    NFS4PI(NFS4D(0x5b9504)),
    NFS4PI(NFS4D(0x5b9550)),
    NFS4PI(NFS4D(0x5b946c)),
    {0},
    NFS4PI(NFS4D(0x5b94b8)),
    {0},
    NFS4PI(NFS4D(0x5b946c)),
    NFS4PI(NFS4D(0x5b9504)),
    NFS4PI(NFS4D(0x5b9550)),
    NFS4PI(NFS4D(0x5b946c)),
    {0},
    NFS4PI(NFS4D(0x5b94b8)),
    {0},
    NFS4PI(NFS4D(0x5b946c)),
    NFS4PI(NFS4D(0x5b9504)),
    NFS4PI(NFS4D(0x5b9550)),
    NFS4PI(NFS4D(0x5b946c)),
    {0},
    NFS4PI(NFS4D(0x598ad7)),
    "\377\377\000\000\377\377",
    NFS4PI(NFS4D(0x598adc)),
    "\377\377\004\000\002",
    NFS4PI(NFS4D(0x598ae1)),
    "\377\377\375\377\373\377",
    NFS4PI(NFS4D(0x598ae6)),
    "\377\377",
    NFS4PI(NFS4D(0x598aeb)),
    "\377\377",
    NFS4PI(NFS4D(0x598af0)),
    "\377\377\000\000\370\377",
    NFS4PI(NFS4D(0x598af5)),
    "\377\377",
    NFS4PI(NFS4D(0x598afa)),
    "\377\377",
    NFS4PI(NFS4D(0x598aff)),
    "\377\377\000\000\370\377",
    NFS4PI(NFS4D(0x598b04)),
    "\377\377\245\000\003\000\000\000\000\000\000\000\377\377\000\000\000\000"
        "\000\000\000\000\000\000\377\377",
    NFS4PI(NFS4D(0x598b09)),
    "\377\377\245\000\003\000\000\000\000\000\000\000\377\377\000\000\000\000"
        "\000\000\000\000\000\000\377\377\000\000\000\000\000\000\000\000\000\000"
        "\377\377",
    NFS4PI(NFS4D(0x598b0e)),
    "\377\377\220",
    NFS4PI(NFS4D(0x598b13)),
    "\377\377\212\000\372\377\000\000\000\000\000\000\377\377",
    NFS4PI(NFS4D(0x598b18)),
    "\377\377\272\001",
    NFS4PI(NFS4D(0x598b1d)),
    "\377\377\265\001\372\377",
    NFS4PI(NFS4D(0x598b22)),
    "\377\377\000\000\000\000\000\000\000\000\000\000\377\377\000\000\000\000"
        "\000\000\000\000\000\000\377\377",
    NFS4PI(NFS4D(0x598b27)),
    "\377\377",
    NFS4PI(NFS4D(0x598b2c)),
    "\377\377",
    NFS4PI(NFS4D(0x598b31)),
    "\377\377\000\000\370\377",
    NFS4PI(NFS4D(0x598b36)),
    "\377\377\240\000\001\000\000\000\000\000\000\000\377\377\000\000\000\000"
        "\000\000\000\000\000\000\377\377",
    NFS4PI(NFS4D(0x598b3b)),
    "\377\377\000\000\001",
    NFS4PI(NFS4D(0x598b40)),
    "\377\377\000\000\001",
    NFS4PI(NFS4D(0x598b45)),
    "\377\377\372\377\371\377",
    NFS4PI(NFS4D(0x598b4a)),
    "\377\377",
    NFS4PI(NFS4D(0x598b4f)),
    "\377\377\377\377\377\377\000\000\000\000\000\000\377\377\000\000\000\000"
        "\000\000\000\000\000\000\377\377",
    NFS4PI(NFS4D(0x598b54)),
    "\377\377\001",
    NFS4PI(NFS4D(0x598b59)),
    "\377\377\372\377\372\377\000\000\000\000\000\000\377\377",
    NFS4PI(NFS4D(0x598b5e)),
    "\377\377s",
    NFS4PI(NFS4D(0x598b63)),
    "\377\377m\000\372\377",
    NFS4PIA({NFS4D(0x5b974c),
        NFS4D(0x5b9794),
        NFS4D(0x5b9728),
        NFS4D(0x5b97dc),
        NFS4D(0x5b9800),
        NFS4D(0x5b9728)}),
    {0},
    NFS4PI(NFS4D(0x5b98b4)),
    {0},
    NFS4PI(NFS4D(0x5b9728)),
    NFS4PI(NFS4D(0x5b98d8)),
    NFS4PI(NFS4D(0x5b98fc)),
    NFS4PI(NFS4D(0x5b9728)),
    {0},
    NFS4PI(NFS4D(0x5b9848)),
    NFS4PI(NFS4D(0x5b986c)),
    NFS4PI(NFS4D(0x5b9824)),
    NFS4PI(NFS4D(0x5b9890)),
    NFS4PI(NFS4D(0x5b9890)),
    NFS4PI(NFS4D(0x5b9890)),
    NFS4PI(NFS4D(0x5b9890)),
    NFS4PI(NFS4D(0x5b9770)),
    NFS4PI(NFS4D(0x5b97b8)),
    NFS4PI(NFS4D(0x5b9728)),
    NFS4PI(NFS4D(0x5b97dc)),
    NFS4PI(NFS4D(0x5b9800)),
    NFS4PI(NFS4D(0x5b9728)),
    {0},
    NFS4PI(NFS4D(0x5b974c)),
    NFS4PI(NFS4D(0x5b9794)),
    NFS4PI(NFS4D(0x5b9728)),
    NFS4PI(NFS4D(0x5b97dc)),
    NFS4PI(NFS4D(0x5b9800)),
    NFS4PI(NFS4D(0x5b9728)),
    {0},
    NFS4PI(NFS4D(0x5b9770)),
    NFS4PI(NFS4D(0x5b97b8)),
    NFS4PI(NFS4D(0x5b9728)),
    NFS4PI(NFS4D(0x5b97dc)),
    NFS4PI(NFS4D(0x5b9800)),
    NFS4PI(NFS4D(0x5b9728)),
    {0},
    {0xff0d0423U, 0xff0d0423U, 0xff006100U, 0xff006500U, 0xff006f00U, 0xff008200U, 0xff12a30cU, 0xff14b80eU, 0xff00bc00U, 0xff00bf00U, 0xff00bf00U, 0xff00bf00U, 0xff0d0423U, 0xff0d0423U},
    {0xff0d0423U, 0xff0d0423U, 0xff00162fU, 0xff001e24U, 0xff253611U, 0xff575b00U, 0xffd5cf6fU, 0xffe1d86fU, 0xffa29500U, 0xff7b8312U, 0xff3f5f39U, 0xff184e52U, 0xff0d0423U, 0xff0d0423U},
    {791, 767, 562, 563, 5, 3, 5, 5},
    NFS4PI((void * *)NFS4D(0x5c4520)),
    "d",
    1,
    1,
    "EAtumble.mad",
    "NFStitle.mad\000\000\000\000demoav1.mad\000\000\000\000\000demoav2.mad"
        "\000\000\000\000\000demoav3.mad\000\000\000\000\000demoav4.mad\000\000"
        "\000\000\000demoav5.mad",
    "Z\222\346B6\315\273s\244\226W\336\217_}=$a\271\327\357\321\245\241\007u"
        "\012`Th\013\231\227)\212\376\211\353\276-\362\356\254\330\367\334\030"
        "\364\347\237o\274\037j\352z\373bq\025@\177D\275\201\306\375\314J\351#"
        "\031\355\377\215\301\252\016\325\214!\340\337\326\343d\310R\316\267\240C"
        "\023\272\253e1&\277\322\331\305w\333\035\034F\003{\202\224\266EO\270\323"
        "\207\022\2462\200\247tY3<\256\320x4k\350\225H\221[\223'\011\300\216\302S"
        "V\027\015m*\203\250\235\077\243\366\233\004Q\342\345A\024\324G0/\010i"
        "\020\262\026\312\017\335\032\344\042 \230\365\332P\002\372\371L(~\260Ug"
        "\311M\263\307\006\341\220^\000\374\363p5\036\014\021%n\264\370\354\206f."
        ">I+X]c\234\242\261,\213Nv:\1347\232\360\005\236\255\204y\265\304\313;"
        "\3179\001\251\257\303\2108r\033\205K\361l|",
    {0, 1, 2, 3, 4, 5},
    {3, 3, 2, 1, 1},
    {2, 1, 1, 0, 0, 0, 65537, 1},
    {2, 2, 1},
    {2, 1, 1},
    {0, 1, 1, 1, 1},
    {0, 0, 1, 1, 1},
    {0, 0, 0, 1, 1},
    "EGFSIWU",
    NFS4PIA({NFS4D(0x598d20),
        NFS4D(0x598d27)}),
    {0},
    NFS4PIA({NFS4D(0x598d2d),
        NFS4D(0x598d35),
        NFS4D(0x598d3c)}),
    {0},
    NFS4PIA({NFS4D(0x598d42),
        NFS4D(0x598d4a),
        NFS4D(0x598d53),
        NFS4D(0x598d5a)}),
    {0},
    NFS4PIA({NFS4D(0x598d60),
        NFS4D(0x598d69)}),
    {0},
    NFS4PIA({NFS4D(0x598d6f),
        NFS4D(0x598d74)}),
    {0},
    NFS4PIA({NFS4D(0x598d7a),
        NFS4D(0x598d83)}),
    {0},
    NFS4PIA({NFS4D(0x598d89),
        NFS4D(0x598d92),
        NFS4D(0x598d9a)}),
    {0},
    NFS4PIA({NFS4D(0x598da0),
        NFS4D(0x598da8)}),
    {0},
    NFS4PIA({NFS4D(0x598dae),
        NFS4D(0x598db7),
        NFS4D(0x598dc0),
        NFS4D(0x598dc9),
        NFS4D(0x598dd1),
        NFS4D(0x598dd9)}),
    {0},
    NFS4PIA({NFS4D(0x598ddf),
        NFS4D(0x598de7),
        NFS4D(0x598def)}),
    {0},
    "\006935:>6",
    "\006935:\0776",
    "\0063:8675",
    "\00624678@",
    "\0062467<5",
    "\0063:>975",
    "\0068:>\07775",
    "\006;<=467",
    "\006;<4672",
    "\006;<=467",
    "\006;<467=",
    "\0063:>975",
    "\0064685>@",
    "\0063:>\07775",
    "\001\000\000\000\002",
    {0},
    0,
    0,
    0,
    0,
    0,
    {3, 1, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0, 0, 3, 4, 0, 0, 0, 0, 0, 3},
    "\005\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\001\000\000\000\002\000\000\000\000\000\000\000\000\000\000\000"
        "\001\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\003\000"
        "\000\000\001\000\000\000\001\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\001\000\000\000\003\000\000\000\002\000\000\000\001\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000"
        "\003\000\000\000\003\000\000\000\000\000\000\000\000\000\000\000\001\000"
        "\000\000\000\000\000\000\001\000\000\000\003\000\000\000\004\000\000\000"
        "\000\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\001\000"
        "\000\000\003\000\000\000\006\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\001\000\000\000\002\000\000\000\002\000\000\000\001\000"
        "\000\000\001\000\000\000\001\000\000\000\000\000\000\000\000\000\000\000"
        "\002\000\000\000\003\000\000\000\002\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000"
        "\003\000\000\000\001\000\000\000\000\000\000\000\001\000\000\000\000\000"
        "\000\000\002\000\000\000\003\000\000\000\004\000\000\000\000\000\000\000"
        "\001\000\000\000\001\000\000\000\000\000\000\000\002\000\000\000\003\000"
        "\000\000\005\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000"
        "\001\000\000\000\002\000\000\000\003\000\000\000\006\000\000\000\000\000"
        "\000\000\000\000\000\000\001\000\000\000\001\000\000\000\002\000\000\000"
        "\004",
    {0},
    0,
    0,
    0,
    0,
    0,
    {3, 1, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0, 1, 3, 4, 0, 0, 0, 0, 1, 3},
    "\005\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\001\000\000\000\003",
    "\007\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\001\000\000\000\004\000\000\000\000\000\000\000\000\000\000\000"
        "\001\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\003\000"
        "\000\000\001\000\000\000\001\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\001\000\000\000\003\000\000\000\002\000\000\000\001\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000"
        "\003\000\000\000\003\000\000\000\000\000\000\000\000\000\000\000\001\000"
        "\000\000\000\000\000\000\001\000\000\000\003\000\000\000\004\000\000\000"
        "\000\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\002\000"
        "\000\000\003\000\000\000\006\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\010\000"
        "\000\000\000\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000"
        "\002\000\000\000\004\000\000\000\001\000\000\000\001\000\000\000\001\000"
        "\000\000\000\000\000\000\000\000\000\000\002\000\000\000\004\000\000\000"
        "\002\000\000\000\001\000\000\000\000\000\000\000\000\000\000\000\001\000"
        "\000\000\002\000\000\000\004\000\000\000\003\000\000\000\001\000\000\000"
        "\000\000\000\000\001\000\000\000\000\000\000\000\002\000\000\000\004\000"
        "\000\000\004\000\000\000\000\000\000\000\001\000\000\000\001\000\000\000"
        "\000\000\000\000\002\000\000\000\004\000\000\000\005\000\000\000\000\000"
        "\000\000\001\000\000\000\000\000\000\000\001\000\000\000\002\000\000\000"
        "\005\000\000\000\006\000\000\000\000\000\000\000\000\000\000\000\001\000"
        "\000\000\001\000\000\000\002\000\000\000\005\000\000\000\011\000\000\000"
        "\001\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\002\000"
        "\000\000\006",
    {1, 0, 4, 5, 2, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18},
    NFS4PIA({(char *)NFS4D(0x598e15),
        (char *)NFS4D(0x598e1b),
        (char *)NFS4D(0x598e23),
        (char *)NFS4D(0x598e2b),
        (char *)NFS4D(0x598e30),
        (char *)NFS4D(0x598e37),
        (char *)NFS4D(0x598e3a),
        (char *)NFS4D(0x598e40),
        (char *)NFS4D(0x598e44),
        (char *)NFS4D(0x598e48),
        (char *)NFS4D(0x598e4c),
        (char *)NFS4D(0x598e55),
        (char *)NFS4D(0x598e5d),
        (char *)NFS4D(0x598e66),
        (char *)NFS4D(0x598e6f),
        (char *)NFS4D(0x598e77),
        (char *)NFS4D(0x598e80),
        (char *)NFS4D(0x598e89),
        (char *)NFS4D(0x598e90)}),
    1065353216,
    0.0,
    1.0,
    1.0,
    1.0,
    1.0,
    1.0,
    2.0,
    0.20000000298023224,
    1.2000000476837158,
    1.149999976158142,
    1.5,
    2.0,
    2.0,
    0.0,
    -0.20000000298023224,
    0.800000011920929,
    0.8500000238418579,
    0.5,
    0.0,
    0.0,
    NFS4PIA({(char *)NFS4D(0x598e97),
        (char *)NFS4D(0x598e9b),
        (char *)NFS4D(0x598e9f),
        (char *)NFS4D(0x598ea3),
        (char *)NFS4D(0x598ea7),
        (char *)NFS4D(0x598eab),
        (char *)NFS4D(0x598eaf)}),
    0.0,
    1.0,
    0.0,
    0.0,
    0.0,
    1.0,
    100,
    100,
    100,
    {0.0, 65536.0},
    0xffffffffU,
    {0xffff0000U, 0xffffffffU, 0xff0000ffU, 0xfff9e931U, 0xffff9c24U, 0xff24deffU, 0xff8409ffU, 0xffff0000U, 0xffffffffU, 0xff0000ffU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7014118346046923e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7014118346046923e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7014118346046923e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7014118346046923e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\200\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\200\077\000\000\200\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\000\200\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\0004\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\360=\000\0004\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\360=\000\000s\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\000s\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\0004\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\000s\077",
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3e040000U, 0x3f340000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000|>\000\0004\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000|>\000\000s\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\004>\000\000s\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\004>\000\0004\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\004>\000\000s\077",
    {0.0, 1.401298464324817e-45, 2.802596928649634e-45, 4.203895392974451e-45, 1.401298464324817e-45, 5.605193857299268e-45, 7.006492321624085e-45, 2.802596928649634e-45},
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\377\377\377\377\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\200\000\2007"
        "\000\377\177\077\377\377\377\377",
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\007\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\003\077\000\000\007\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f020000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\002\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\003\077\000\000\007\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\007\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\002\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f020000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f020000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\002\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\007\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\003\077\000\000\007\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\002\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f020000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\003\077\000\000\007\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\374>\000\000\007\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f070000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f070000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f020000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f020000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f030000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f030000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f070000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f070000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3efc0000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f030000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3efc0000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f020000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3efc0000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3efc0000U, 0x3f090000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f020000U, 0x3f090000U},
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\004\000"
        "\000\000\005\000\000\000\006\000\000\000\007\000\000\000\010\000\000\000"
        "\011\000\000\000\012\000\000\000\013\000\000\000\014\000\000\000\015\000"
        "\000\000\016\000\000\000\017",
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x5f10063fU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.914094804301352e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7147039117384454e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7147039117384454e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7147039117384454e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -1.7147039117384454e+38},
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\004\000"
        "\000\000\005\000\000\000\006\000\000\000\007\000\000\000\010\000\000\000"
        "\011\000\000\000\012\000\000\000\013",
    "\000\000\000\000\001\000\000\000\001\000\000\000\002\000\000\000\002\000"
        "\000\000\003\000\000\000\003",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    0x0U,
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    0x0U,
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    0x0U,
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    0x0U,
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\000\000"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\000\000\377\377\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\000\000\377\377",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f1d0000U, 0x3e920000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f800000U, 0x3e920000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f800000U, 0x3f210000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f1d0000U, 0x3f210000U},
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\000\000"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\000\000\377\377\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\000\000\377\377",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0.0,
    0.0,
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0.0,
    0.0,
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    0.0,
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    0.0,
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -2.257960545656606e+38},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375, -2.257960545656606e+38},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f300000U, 0x3b800000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f800000U, 0x3b800000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f800000U, 0x3e900000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f300000U, 0x3e900000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000$\077\000\000\200;",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000-\077\000\000\200;",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000-\077\000\000\230=",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000$\077\000\000\230=",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000$\077\000\000\200;",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000$\077\000\000\230=",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\000\000"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\000\000\377\377\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\000\000\377\377",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\000\000"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\000\000\377\377\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\000\000\377\377",
    NFS4PIA({(char *)NFS4D(0x5999cb),
        (char *)NFS4D(0x5999d8),
        (char *)NFS4D(0x5999e5),
        (char *)NFS4D(0x5999f3),
        (char *)NFS4D(0x599a01),
        (char *)NFS4D(0x599a0f)}),
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x9ff73030U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x9ff73030U, 0x0U, 0x3f800000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x9ff73030U, 0x0U, 0x3f800000U, 0x3f800000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0x9ff73030U, 0x0U, 0x0U, 0x3f800000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U},
    {0xffffffffU, 0x0U, 0x3f048000U, 0x3f230000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f108000U, 0x3f230000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\200\020\077\000\0009\077",
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\200\004\077\000\0009\077",
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f048000U, 0x3f230000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\200\004\077\000\0009\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f138000U, 0x3f230000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f140000U, 0x3f230000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\024\077\000\0009\077",
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\200\023\077\000\0009\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U},
    {0xffffffffU},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU},
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377",
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\001\000"
        "\000\000\004\000\000\000\005\000\000\000\002",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\001\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\013\077\000\000\001\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\005\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\013\077\000\000\001\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\001\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\005\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\005\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\001\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\013\077\000\000\001\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\005\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\013\077\000\000\001\077",
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\007\077\000\000\001\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f010000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f010000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f050000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f010000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f010000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f070000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f070000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f070000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f070000U, 0x3f040000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f0b0000U, 0x3f040000U},
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\004\000"
        "\000\000\005\000\000\000\006\000\000\000\007\000\000\000\010\000\000\000"
        "\011\000\000\000\012\000\000\000\013\000\000\000\014\000\000\000\015\000"
        "\000\000\016\000\000\000\017",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077",
    {0xffffffffU, 0x0U, 0x3ec40000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ed80000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ed80000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ec40000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ec40000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ec40000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3edc0000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ef00000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ef00000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3edc0000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3edc0000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3edc0000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ef40000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f040000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f040000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ef40000U, 0x3f7a0000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ef40000U, 0x3f650000U, 0x0U, 0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3ef40000U, 0x3f7a0000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f060000U, 0x3f650000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f100000U, 0x3f650000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\020\077\000\000z\077",
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\006\077\000\000z\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f100000U, 0x3f7a0000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f060000U, 0x3f7a0000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3f060000U, 0x3f650000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U},
    {0xffffffffU, 0x0U, 0x3f100000U, 0x3f650000U},
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U},
    {0xffffffffU, 0x0U, 0x3f130000U, 0x3f650000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U},
    {0xffffffffU, 0x0U, 0x3f1a0000U, 0x3f650000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3f1a0000U, 0x3f680000U},
    0x0U,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3f130000U, 0x3f680000U},
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\001\000"
        "\000\000\004\000\000\000\005\000\000\000\002\000\000\000\006\000\000\000"
        "\007\000\000\000\010\000\000\000\011\000\000\000\007\000\000\000\012\000"
        "\000\000\013\000\000\000\010\000\000\000\014\000\000\000\015\000\000\000"
        "\016\000\000\000\017\000\000\000\015\000\000\000\020\000\000\000\021\000"
        "\000\000\016\000\000\000\022\000\000\000\023\000\000\000\024\000\000\000"
        "\025\000\000\000\026\000\000\000\027\000\000\000\030\000\000\000\031",
    {1478, 283, 284, 1},
    {1478, 283, 284, 1},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\000u\077",
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3e700000U, 0x3f750000U},
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000p>\000\000\177\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x0U, 0x3f7f0000U},
    0x0U,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ee60000U, 0x3f040000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ef80000U, 0x3f040000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ef80000U, 0x3f0d0000U},
    0x0U,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ee60000U, 0x3f0d0000U},
    0x0U,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ee60000U, 0x3f040000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ef80000U, 0x3f040000U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ef80000U, 0x3f0d0000U},
    0x0U,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xffffffffU, 0x0U, 0x3ee60000U, 0x3f0d0000U},
    0.0,
    0.0,
    0x0U,
    0x0U,
    {0x8f00ff00U},
    0.0,
    {0.0},
    {0x8f00ff00U},
    0.0,
    {0.0},
    {0x8f00ff00U},
    0.0,
    {0.0},
    {0x8f00ff00U},
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f2f8000U, 0x3f4e0000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f360000U, 0x3f4e0000U},
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\0006\077\000\000]\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f2f8000U, 0x3f5d0000U},
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\200:\077\000\000N\077\000\000\000\000\000"
        "\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000\000"
        "\000\000\000F\077\000\000N\077\000\000\000\000\000\000\000\000\200\000"
        "\2007\000\377\177\077\377\377\377\377\000\000\000\000\000\000F\077\000"
        "\000]\077\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077"
        "\377\377\377\377\000\000\000\000\000\200:\077\000\000]\077",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000I\077\000\000N\077\000\000\000\000\000"
        "\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000\000"
        "\000\000\000U\077\000\000N\077\000\000\000\000\000\000\000\000\200\000"
        "\2007\000\377\177\077\377\377\377\377\000\000\000\000\000\000U\077\000"
        "\000]\077\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077"
        "\377\377\377\377\000\000\000\000\000\000I\077\000\000]\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f368000U, 0x3f4e0000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f368000U, 0x3f4e0000U},
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\2006\077\000\000]\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f368000U, 0x3f5d0000U},
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000Z\077\000\000N\077\000\000\000\000\000"
        "\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000\000"
        "\000\000\200d\077\000\000N\077\000\000\000\000\000\000\000\000\200\000"
        "\2007\000\377\177\077\377\377\377\377\000\000\000\000\000\200d\077\000"
        "\000]\077\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077"
        "\377\377\377\377\000\000\000\000\000\000Z\077\000\000]\077",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000h\077\000\000N\077\000\000\000\000\000"
        "\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000\000"
        "\000\000\200r\077\000\000N\077\000\000\000\000\000\000\000\000\200\000"
        "\2007\000\377\177\077\377\377\377\377\000\000\000\000\000\200r\077\000"
        "\000]\077\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077"
        "\377\377\377\377\000\000\000\000\000\000h\077\000\000]\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f760000U, 0x3f4e0000U},
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f7e0000U, 0x3f4e0000U},
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000~\077\000\000]\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f760000U, 0x3f5d0000U},
    0.0,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\260>\000\000X\077",
    0.0,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3efa0000U, 0x3f580000U},
    0x0U,
    "\000\000\000\000\200\000\2007\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\372>\000\000_\077",
    0x0U,
    {0x0U, 0x37800080U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3eb00000U, 0x3f5f0000U},
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\377\177\077\377\377\377\377\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\377\177\077\377\377\377\377",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\377\377"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\377\177\077\377\377\377\377",
    NFS4PIA({(char *)NFS4D(0x599c0f),
        (char *)NFS4D(0x599c12),
        (char *)NFS4D(0x599c15),
        (char *)NFS4D(0x599c18)}),
    NFS4PIA({(char *)NFS4D(0x599c1b),
        (char *)NFS4D(0x599c1d),
        (char *)NFS4D(0x599c1f),
        (char *)NFS4D(0x599c21),
        (char *)NFS4D(0x599c23),
        (char *)NFS4D(0x599c25),
        (char *)NFS4D(0x599c27),
        (char *)NFS4D(0x599c29),
        (char *)NFS4D(0x599c2b),
        (char *)NFS4D(0x599c2d)}),
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xb00000bcU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xb00000bcU},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xb03e3058U},
    0.0,
    {0.0, 1.5259021893143654e-05, 0.9999847412109375},
    {0xb03e3058U},
    "\315\314\314=\315\314\314=q=\012>\315\314L\077\253\252*\077\341\340`\077"
        "\317\316N\077\341\340`\077\317\316N\077\000\000\200\077\253\252*\077\000"
        "\000\200\077",
    "\000\000\200>\000\000\200>q=\012>\000\000\000\077\000\000\000\000\000"
        "\000\000\000\000\000\200\077\000\000\000\000\000\000\200\077\000\000\200"
        "\077\000\000\000\000\000\000\200\077{\024\336>\000\000\200>q=\212=\000"
        "\000\000\077\217\216\016\077\273\272\272>\232\231\031\077\273\272\272>"
        "\232\231\031\077\333\332\332>\217\216\016\077\333\332\332>",
    "{\024\336>\000\000\200>q=\212=\000\000\000\077\203\202\002\077\273\272"
        "\272>\216\215\015\077\273\272\272>\216\215\015\077\333\332\332>\203\202"
        "\002\077\333\332\332>",
    "\244p\025\077\000\000\200>T\343\245=\000\000\000\077\232\231\031\077\273"
        "\272\272>\217\216\016\077\273\272\272>\217\216\016\077\333\332\332>\232"
        "\231\031\077\333\332\332>",
    "\012\327;\077\000\000\200>q=\212=\000\000\000\077\206\205\005\077\335"
        "\334\334>\226\225\025\077\335\334\334>\226\225\025\077\375\374\374>\206"
        "\205\005\077\375\374\374>",
    "\000\000\000\000\001\000\000\000\002\000\000\000\003\000\000\000\004\000"
        "\000\000\005\000\000\000\006\000\000\000\007\000\000\000\010\000\000\000"
        "\011\000\000\000\012\000\000\000\013\000\000\000\014\000\000\000\015\000"
        "\000\000\016\000\000\000\017\000\000\000\020\000\000\000\021\000\000\000"
        "\022\000\000\000\023\000\000\000\024\000\000\000\025\000\000\000\026\000"
        "\000\000\027\000\000\000\030\000\000\000\031\000\000\000\032\000\000\000"
        "\033\000\000\000\034\000\000\000\035\000\000\000\036\000\000\000\037\000"
        "\000\000 \000\000\000!\000\000\000\042\000\000\000#\000\000\000$\000\000"
        "\000%\000\000\000&\000\000\000'\000\000\000(\000\000\000)\000\000\000*"
        "\000\000\000+\000\000\000,\000\000\000-\000\000\000.\000\000\000/\000"
        "\000\0000\000\000\0001\000\000\0002\000\000\0003\000\000\0004\000\000"
        "\0005\000\000\0006\000\000\0007\000\000\0008\000\000\0009\000\000\000:"
        "\000\000\000;\000\000\000<\000\000\000=\000\000\000>\000\000\000\077",
    1.0,
    0x0U,
    "\000\000\000\000\000\000\000\000\000\377\177\077\377\377\377\377",
    0.0,
    0.0,
    0x0U,
    "\000\000\000\000\000\000\000\000\000\377\177\077\377\377\377\377",
    1.0,
    0.0,
    0x0U,
    "\000\000\000\000\000\000\000\000\000\377\177\077\377\377\377\377",
    1.0,
    1.0,
    0x0U,
    "\000\000\000\000\000\000\000\000\000\377\177\077\377\377\377\377",
    0.0,
    {1.0, 0.0, 0.0, 1.551696669863995e+19, 1.7483752551928627e+25, 7.499260590264779e+28, 1.8178655026245587e+31, 1.6114932339735396e-43, 0.0, 236768662126592.0, 6.973027336209131e+22, 4.1772707221522797e-41, 0.0, 0.0, 0.0, 236394999971840.0, 2.367782809291897e+20, 1.1258678412132771e+24, 1.1307542828377711e+24, 1.9283839294501626e+31, 0.0, 0.0, 0.0, 1.551696669863995e+19, 16401124352.0, 4.584049048607167e+30, 261403262976.0, 6.830642431110111e+22, 0.0, 236768662126592.0, 1.7581295214617111e+22, 1.1307542828377711e+24, 1.9283839294501626e+31},
    NFS4PIA({NFS4D(0x599d93),
        ((void *)ctrlpreset_apply_device_a),
        NFS4D(0x599db1),
        ((void *)ctrlpreset_apply_device_b),
        NFS4D(0x599dd4),
        ((void *)ctrlpreset_apply_device_k),
        NFS4D(0x599dfe),
        ((void *)ctrlpreset_apply_device_j),
        NFS4D(0x599e1a),
        ((void *)ctrlpreset_apply_device_c),
        NFS4D(0x599e3d),
        ((void *)ctrlpreset_apply_device_d),
        NFS4D(0x599e49),
        ((void *)ctrlpreset_apply_device_e),
        NFS4D(0x599e5c),
        ((void *)ctrlpreset_apply_device_f),
        NFS4D(0x599e7d),
        ((void *)ctrlpreset_apply_device_g),
        NFS4D(0x599e94),
        ((void *)ctrlpreset_apply_device_h),
        NFS4D(0x599ea8),
        ((void *)ctrlpreset_apply_device_i),
        NFS4D(0x599ebd),
        ((void *)ctrlpreset_apply_device_m),
        NFS4D(0x599ecf),
        ((void *)ctrlpreset_apply_device_l),
        NFS4D(0x599ef0),
        ((void *)ctrlpreset_apply_device_n)}),
    {0x4d04U, 0x4b04U, 0x4804U, 0x5004U, 0x20003904U, 0x41001e04U, 0x5a002c04U, 0x43002e04U, 0x48002304U, 0x42003004U, 0x52001304U, 0x53001f04U, 0x4c002604U, 0x2c003304U, 0x2e003404U, 0x4e003104U, 0x57001104U, 0x4a002404U, 0x4b002504U},
    {0x47002204U, 0x44002004U, 0x52001304U, 0x46002104U, 0x20003904U, 0x41001e04U, 0x5a002c04U, 0x51001004U, 0x57001104U, 0x45001204U, 0x58002d04U, 0x53001f04U, 0x59001504U, 0x43002e04U, 0x56002f04U, 0x4e003104U, 0x42003004U, 0x48002304U, 0x3f003504U, 0x4d04U, 0x4b04U, 0x4804U, 0x5004U, 0x5204U, 0x4904U, 0x5104U, 0x4b002504U, 0x4d003204U, 0x4704U, 0x4f04U, 0x50001904U, 0x4c002604U, 0x2c003304U, 0x2e003404U, 0x4f001804U, 0x49001704U, 0x4a002404U, 0x3a002704U},
    "\353\352\336\377\000\000\000\000\000\000\240@\000\000\000\000\000\000"
        "\000\000\000\000\000\000\377\377\377\271\000\000\000\000\000\000\220@"
        "\000\000\000\000\000\000\000\000\000\000\000\000\322\377\377\377\000\000"
        "\000\000\000\000\240@\000\000\000\000\000\000\000\000\000\000\000\000"
        "\360\345\200\377\000\000\000\000\000\000\220@\000\000\000\000\000\000"
        "\000\000\000\000\000\000^\304\331\377\000\000\000\000\000\000\240@\000"
        "\000\000\000\000\000\000\000\000\000\000\000\026\026\337\377\001\000\006"
        "\000\000\000\240@\000\000\000\000\000\000\000\000\000\000\000\000\026"
        "\026\337\377\001\000\005\033\000\000\240@\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\377\377\001\000\006\000\000\000H@\000\000"
        "\000\000\000\000\000\000\000\000\000\000\276\261\243\377\000\000\000\000"
        "\000\000p@\000\000\000\000\000\000\000\000\000\000\000\000\026\026\337"
        "\377\000\000\000\000\000\000H@\000\000\000\000\000\000\000\000\000\000"
        "\000\000\026\026\337\272\000\000\000\000\000\000 @\000\000\000\000\000"
        "\000\000\000\000\000\000\000\343\225\036\377\000\000\000\000\000\000 @"
        "\000\000\000\000\000\000\000\000\000\000\000\000\343\225\036\377\001\000"
        "\006\000\000\000H@\000\000\000\000\000\000\000\000\000\000\000\000'\340"
        "\340\377\000\000\000\000\000\000p@\000\000\000\000\000\000\000\000\000"
        "\000\000\000\353\352\336\377\000\000\000\000\000\000\240@\000\000\000"
        "\000\000\000\000\000\000\000\000\000\353\352\336\377\000\000\000\000\000"
        "\000\240@\000\000\000\000\000\000\000\000\000\000\000\000\353\352\336"
        "\377\000\000\000\000\000\000\240@\000\000\000\000\000\000\000\000\000"
        "\000\000\000\377\377\377\271\000\000\000\000\000\000\220@\000\000\000"
        "\000\000\000\000\000\000\000\000\000\322\377\377\377\000\000\000\000\000"
        "\000\240@\000\000\000\000\000\000\000\000\000\000\000\000\360\345\200"
        "\377\000\000\000\000\000\000\220@\000\000\000\000\000\000\000\000\000"
        "\000\000\000^\304\331\377\000\000\000\000\000\000\240@\000\000\000\000"
        "\000\000\000\000\000\000\000\000\026\026\337\377\001\000\006\000\000\000"
        "\240@\000\000\000\000\000\000\000\000\000\000\000\000\026\026\337\377"
        "\001\000\005\033\000\000\240@\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\377\377\001\000\006\000\000\000H@\000\000\000\000\000"
        "\000\000\000\000\000\000\000\276\261\243\377\000\000\000\000\000\000p@"
        "\000\000\000\000\000\000\000\000\000\000\000\000\026\026\337\377\000\000"
        "\000\000\000\000H@\000\000\000\000\000\000\000\000\000\000\000\000\026"
        "\026\337\272\000\000\000\000\000\000 @\000\000\000\000\000\000\000\000"
        "\000\000\000\000\343\225\036\377\000\000\000\000\000\000 @\000\000\000"
        "\000\000\000\000\000\000\000\000\000\343\225\036\377\001\000\006\000\000"
        "\000H@\000\000\000\000\000\000\000\000\000\000\000\000'\340\340\377\000"
        "\000\000\000\000\000p@\000\000\000\000\000\000\000\000\000\000\000\000"
        "\353\352\336\377\000\000\000\000\000\000\240@\000\000\000\000\000\000"
        "\000\000\000\000\000\000\353\352\336\377\000\000\000\000\000\000\240@",
    {0.07999999821186066, 0.10000000149011612, 0.12999999523162842, 0.15000000596046448, 0.18000000715255737, 0.23000000417232513, 0.25, 0.2800000011920929, 0.30000001192092896, 0.33000001311302185, 0.4000000059604645, 0.44999998807907104, 0.5, 0.550000011920929, 0.6000000238418579, 0.800000011920929, 0.8500000238418579, 0.8999999761581421, 0.949999988079071, 1.0},
    {0.05000000074505806, 0.10000000149011612, 0.12999999523162842, 0.07999999821186066, 0.07000000029802322, 0.10000000149011612, 0.20000000298023224, 0.25, 0.12999999523162842, 0.07000000029802322, 0.12999999523162842, 0.25, 0.5, 0.25, 0.12999999523162842, 0.07000000029802322, 0.12999999523162842, 0.25, 0.5, 1.0},
    {1.0, 0.5, 0.4000000059604645, 0.5, 1.0, 0.699999988079071, 0.6000000238418579, 0.4000000059604645, 0.6000000238418579, 0.699999988079071, 0.699999988079071, 0.699999988079071, 0.4000000059604645, 0.5, 0.6000000238418579, 1.0, 0.8999999761581421, 0.800000011920929, 0.699999988079071},
    24,
    40.0,
    40,
    3.0,
    9.0,
    0.25,
    0.25,
    0.5,
    1.0,
    20.0,
    1.0,
    35.0,
    1.0,
    1.0,
    2.0,
    19.0,
    10.0,
    9.0,
    {0x0U, 0x0U, 0x0U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x0U, 0x3f800000U, 0x0U, 0x0U, 0x0U, 0x3f7fff00U, 0xff86ffc5U, 0x0U, 0x0U, 0x0U, 0x0U, 0x0U, 0x0U, 0x3f7fff00U, 0xff86ffc5U, 0x0U, 0x3f800000U, 0x0U, 0x0U, 0x0U, 0x0U, 0x3f7fff00U, 0xffffffffU, 0x0U, 0x3f800000U, 0x3f800000U},
    NFS4PIA({1}),
    1,
    131072,
    0x0U,
    0xbf800000U,
    0x0U,
    0x7fU,
    0x7fU,
    0x7fU,
    0xffU,
    0xffU,
    0xffU,
    0xffU,
    0xffU,
    0xffU,
    0x7f7f7f7fU,
    0xff7f7f7fU,
    0xff000000U,
    0xffffffffU,
    0xff000000U,
    0x3f000000U,
    1,
    0x3f800000U,
    0x0U,
    0x0U,
    0x0U,
    0x3f800000U,
    0x0U,
    0x0U,
    0x0U,
    0x3f800000U,
    "a\2342\021Ek\321\021\257\207\000\240$\321w)",
    "\200\340\204\367]W\320\021\236V\000\240$\316+\263",
    0,
    0,
    {0},
    0x3e000000U,
    {1.25},
    "Need For Speed 4",
    "Need For Speed 4: High Stakes",
    "4.50",
    3276804,
    {0},
    NFS4PI(NFS4D(0x59a6ba)),
    NFS4PI(NFS4D(0x59a6c0)),
    NFS4PI(NFS4D(0x59a6c6)),
    NFS4PI(NFS4D(0x59a6cc)),
    NFS4PI(NFS4D(0x59a6d2)),
    NFS4PI(NFS4D(0x59a6d8)),
    NFS4PI(NFS4D(0x59a6de)),
    1,
    NFS4PI((char *)NFS4D(0x59a6e4)),
    {0},
    "play",
    NFS4PIA({(char *)NFS4D(0x5bd35c),
        (char *)NFS4D(0x5bd364),
        (char *)NFS4D(0x5bd36c),
        (char *)NFS4D(0x5bd374),
        (char *)NFS4D(0x5bd37c),
        (char *)NFS4D(0x5bd384)}),
    "\000\000\000\000\000\000\000\000\000\000\000\000$Nfs_tExceptClass$$",
    "\001",
    NFS4PI(NFS4D(0x59a9d5)),
    "\000\000\000\000\377\377\377\377",
    NFS4PI(NFS4D(0x59a9e2)),
    {0},
    NFS4PIA({(char *)NFS4D(0x59b948),
        (char *)NFS4D(0x59b94f),
        (char *)NFS4D(0x59b95b),
        (char *)NFS4D(0x59b966),
        (char *)NFS4D(0x59b973),
        (char *)NFS4D(0x59b97b)}),
    NFS4PIA({(char *)NFS4D(0x59b983),
        (char *)NFS4D(0x59b98a),
        (char *)NFS4D(0x59b996),
        (char *)NFS4D(0x59b9a1),
        (char *)NFS4D(0x59b9ae),
        (char *)NFS4D(0x59b9b6)}),
    "SOFTWARE\134Electronic Arts\134Network Play System\134System\000\000\000"
        "\000\000SOFTWARE\134Electronic Arts\134Network Play System\134PBA",
    {0},
    NFS4PIA({((void *)packet_on_version_message),
        ((void *)packet_on_session_info),
        ((void *)packet_on_connect_request),
        ((void *)packet_update_latency),
        ((void *)menucom_on_session_options_packet),
        ((void *)menucom_on_player_info_packet),
        ((void *)menucom_on_car_attrs_packet),
        ((void *)packet_on_ack),
        ((void *)netsetup_recv_setup_chunk),
        ((void *)netsetup_recv_input),
        ((void *)netstart_store_peer_info),
        ((void *)netsetup_handle_pause_packet),
        ((void *)ctrlcfg_recv_settings_packet),
        ((void *)chat_handle_incoming_packet),
        ((void *)netsync_on_car_state_packet),
        ((void *)netsync_on_car_data_packet),
        ((void *)netsync_on_finish_packet),
        ((void *)net_store_pending_guid),
        ((void *)menucom_on_car_header_host),
        ((void *)menucom_on_car_chunk_host),
        ((void *)menucom_on_car_header_client),
        ((void *)menucom_on_car_chunk_client)}),
    NFS4PIA({(char *)NFS4D(0x59baa5),
        (char *)NFS4D(0x59baa6),
        (char *)NFS4D(0x59bab0),
        (char *)NFS4D(0x59babd),
        (char *)NFS4D(0x59bacb),
        (char *)NFS4D(0x59bad6),
        (char *)NFS4D(0x59bae8),
        (char *)NFS4D(0x59baf8),
        (char *)NFS4D(0x59bb0b),
        (char *)NFS4D(0x59bb17),
        (char *)NFS4D(0x59bb22),
        (char *)NFS4D(0x59bb2f),
        (char *)NFS4D(0x59bb3b),
        (char *)NFS4D(0x59bb4a),
        (char *)NFS4D(0x59bb5c)}),
    {0},
    "english\000german\000\000french\000\000spanish\000italian\000swedish",
    {50, 50, 10, 15, 20, 22, 50, 50},
    {0x4U, 0x1U, 0x2U, 0x4U, 0x4U, 0x4U},
    NFS4PI(NFS4D(0x59bec7)),
    "\000\000\000\000\000\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x59bed5)),
    "\001\000\000\000\004\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x59bee8)),
    "\002\000\000\000\010\000\000\000\004\000\001",
    NFS4PI(NFS4D(0x59bef2)),
    "\003\000\000\000\014\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x59bf26)),
    "K\000\000\000\020\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x59bf51)),
    "\004\000\000\000\024\000\000\000\000\000\001",
    NFS4PI(NFS4D(0x59bf6a)),
    "\005\000\000\000\030\000\000\000\000\000\010",
    NFS4PI(NFS4D(0x59bf85)),
    "\006\000\000\0008\000\000\000\000\000\010",
    NFS4PI(NFS4D(0x59bfa0)),
    "\007\000\000\000\230\000\000\000\004\000\010",
    NFS4PI(NFS4D(0x59bfbf)),
    "L\000\000\000\270\000\000\000\004\000\010",
    NFS4PI(NFS4D(0x59bfe7)),
    "\010\000\000\000X\000\000\000\004\000\010",
    NFS4PI(NFS4D(0x59bffc)),
    "M\000\000\000x\000\000\000\004\000\010",
    NFS4PI(NFS4D(0x59c01b)),
    "\011\000\000\000\330\000\000\000\004\000\010",
    NFS4PI(NFS4D(0x59c034)),
    "N\000\000\000\370\000\000\000\004\000\010",
    NFS4PI(NFS4D(0x59c057)),
    "\012\000\000\000\030\001\000\000\004\000\025",
    NFS4PI(NFS4D(0x59c084)),
    "\013\000\000\000l\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c08f)),
    "O\000\000\000p\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c0a4)),
    "\014\000\000\000t\001\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c0b7)),
    "\015\000\000\000x\001\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c0cd)),
    "\016\000\000\000|\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c0eb)),
    "\017\000\000\000\200\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c0ff)),
    "\020\000\000\000\204\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c111)),
    "\021\000\000\000\210\001\000\000\001\000\001",
    NFS4PI(NFS4D(0x59c12c)),
    "\022\000\000\000\214\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c149)),
    "\023\000\000\000\220\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c160)),
    "\024\000\000\000\224\001\000\000\001\000\010",
    NFS4PI(NFS4D(0x59c175)),
    "\025\000\000\000\234\001\000\000\001\000\010",
    NFS4PI(NFS4D(0x59c18a)),
    "\026\000\000\000\244\001\000\000\004\000\010",
    NFS4PI(NFS4D(0x59c1a1)),
    "\027\000\000\000\304\001\000\000\004\000\010",
    NFS4PI(NFS4D(0x59c1b8)),
    "\030\000\000\000\344\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c1c3)),
    "\031\000\000\000\350\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c1d3)),
    "\032\000\000\000\354\001\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c1ec)),
    "\033\000\000\000\360\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c20a)),
    "\034\000\000\000\364\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c217)),
    "\035\000\000\000\370\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c225)),
    "\036\000\000\000\374\001\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c24a)),
    "P\000\000\000\000\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c25e)),
    "\037\000\000\000\004\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c27f)),
    " \000\000\000\010\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c28e)),
    "!\000\000\000\014\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c2a0)),
    "\042\000\000\000\020\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c2b6)),
    "#\000\000\000\024\002\000\000\000\000\003",
    NFS4PI(NFS4D(0x59c2c7)),
    "$\000\000\000 \002\000\000\000\000\003",
    NFS4PI(NFS4D(0x59c2d7)),
    "%\000\000\000,\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c2e1)),
    "&\000\000\0000\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c2f2)),
    "'\000\000\0004\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c304)),
    "(\000\000\0008\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c317)),
    ")\000\000\000<\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c32f)),
    "*\000\000\000@\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c33b)),
    "+\000\000\000D\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c377)),
    ",\000\000\000H\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c3b4)),
    "-\000\000\000L\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c3c6)),
    ".\000\000\000P\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c3dc)),
    "/\000\000\000T\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c3f2)),
    "0\000\000\000X\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c411)),
    "1\000\000\000\134\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c425)),
    "2\000\000\000`\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c438)),
    "3\000\000\000d\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c44a)),
    "4\000\000\000h\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c465)),
    "5\000\000\000l\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c47f)),
    "6\000\000\000p\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c49b)),
    "7\000\000\000t\002\000\000\000\000\001",
    NFS4PI(NFS4D(0x59c4ab)),
    "8\000\000\000x\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c4b6)),
    "9\000\000\000|\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c4c2)),
    ":\000\000\000\200\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c4d0)),
    ";\000\000\000\204\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c4e2)),
    "<\000\000\000\210\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c4f0)),
    "=\000\000\000\214\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c4fe)),
    ">\000\000\000\220\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c50d)),
    "\077\000\000\000\224\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c51d)),
    "@\000\000\000\230\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c532)),
    "A\000\000\000\234\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c53e)),
    "B\000\000\000\240\002\000\000\004\000\001",
    NFS4PI(NFS4D(0x59c54a)),
    "C\000\000\000\244\002\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c56d)),
    "D\000\000\000\334\002\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c590)),
    "E\000\000\000\024\003\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c5b3)),
    "F\000\000\000L\003\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c5d6)),
    "G\000\000\000\204\003\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c5f9)),
    "H\000\000\000\274\003\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c61c)),
    "I\000\000\000\364\003\000\000\004\000\016",
    NFS4PI(NFS4D(0x59c63f)),
    "J\000\000\000,\004\000\000\004\000\016\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000@\234E\010\000\000\000\010\000\000\000@"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\334\005\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\315\314L>\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\232\231\231\077\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000@"
        "\315\314L>\232\231\231\07733\223\077\000\000\000@\000\000\000@\000\000"
        "\000@",
    "\000\000\000\000\000\000\000\000\000\000\310C\005\000\000\000\005\000"
        "\000\000\002\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\274\002\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\315\314L\276\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\315\314L\077\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\315\314L\276\315\314L\077\232\231Y\077",
    "\000\000\000\000\000\000\000\000\000\000zD\010\000\000\000\010\000\000"
        "\000\010\000\000\000,\001\000\000\000\000\000\000\023\001\000\000\372"
        "\000\000\000\310\000\000\000\257\000\000\000\226\000\000\000\000\000\000"
        "\000,\001\000\000\000\000\000\000\023\001\000\000\372\000\000\000\310"
        "\000\000\000\257\000\000\000\226\000\000\000\000\000\000\000\000\000\200"
        "\077\000\000\000\000\000\000\200\077\000\000\200\077\000\000\200\077\000"
        "\000\200\077\000\000\200\077\000\000\200\077\000\000\200\077\000\000\000"
        "\000\000\000\200\077\000\000\200\077\000\000\200\077\000\000\200\077\000"
        "\000\200\077\000\000\200\077\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\200\077\000\000\200\077\000\000\200\077\000\000\200\077\000\000\200"
        "\077\000\000\200\077\000\000\200\077\000\000\200\077\000\000\200\077\000"
        "\000\200\077\000\000\200\077\000\000\200\077\000\000\200\077\000\000\200"
        "\077\000\000\200\077\000\000\200\077\000\000 A\000\000\240A\000\000\360A"
        "\000\000 B\000\000HB\000\000pB\000\000\214B\000\000\240B\000\000\264B"
        "\000\000\310B\000\000\310B\000\000\264B\000\000\240B\000\000\214B\000"
        "\000pB\000\000HB\000\000 B\000\000\360A\000\000\360A\000\000\360A\000"
        "\000\360A\000\000\200@\000\000\200@\356\002\000\000@\037\000\000\000\000"
        "HB\000\000HB\000\000\000\000\000\000\000\000\000\000 A\000\000\000\000"
        "\020\020\020\020\020\020\020\020\020\020\020\020\020\020\020\020\000\000"
        "\200\077\000\000\000@\000\000@@\000\000\200@\000\000\240@\000\000\300@"
        "\000\000\340@\000\000\000A\000\000\200B\000\000\000B\000\000\200A\000"
        "\000\000A\000\000\200@\000\000\000@\000\000\200\077\000\000\200\077\000"
        "\000 @\000\000\000\077\001\000\000\000\000\000 A\000\000\000@\000\000"
        "\000@\000\000\200\077\000\000\200\077\012\327\243;o\022\003:\315\314L>"
        "\000\000\310A\023\001\000\000(\000\000\000\023\000\000\0001\001\000\000("
        "\000\000\000\023\000\000\000\000\000\000\000\000\000\000\077\000\000\000"
        "\077\000\000\000\077\012\000\000\000\012\000\000\000\000\000\000\077\232"
        "\231\031\077\000\000\200\077333\077\000\000\000\000\000\000\000\000`\000"
        "\000\000p\000\000\000\200\000\000\000333\077\232\231\031\077\000\000\000"
        "\077\000\000\000\000\000\000\200>\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\200\077\000\000\000\000\000\000\200\077\000\000\200"
        "\077\000\000\200\077\000\000\000\000\000\000\200\077\000\000 B\012\327"
        "\005B\022\203\215AH\341*A\341z\364@\341z\314@\341z\304@33\303@\024\256"
        "\277@\256G\301@ff\306@{\024\306@\256G\301@\205\353\301@H\341\302@\244p"
        "\305@\315\314\314@\037\205\313@\000\000\310@)\134\317@\232\231\351@\244p"
        "\011Aff\032A\037\205#AH\341\042A\315\314\034A\232\231\021A\354Q\370@\024"
        "\256\327@=\012\317@\270\036\315@\315\314\314@\303\365\310@\205\353\271@"
        "\000\000\250@q=\242@\134\217\242@\341z\244@\232\231\251@\303\365\250@R"
        "\270\246@\244p\245@q=\242@\000\000\240@=\012\237@\232\231\231@\315\314"
        "\214@\134\217\202@\354Q\200@\205\353\201@)\134\207@)\134\217@\205\353"
        "\221@\024\256\227@\024\256\257@\232\231\271@\341z\254@\037\205\263@H\341"
        "\272@ff\226@\315\314L@ff\026@\366(\014@\205\353A@\232\231\211@\354Q\240@"
        "\134\217\252@\134\217\342\077",
    {13, 1, 13, 0, 4, 2, 104, 1},
    NFS4PIA({NFS4D(0x59ca64),
        NFS4D(0x59cab1),
        NFS4D(0x59cb08),
        NFS4D(0x59cb6a),
        NFS4D(0x59cbcd),
        NFS4D(0x59cc29)}),
    NFS4PIA({NFS4D(0x59cc80),
        NFS4D(0x59cca3),
        NFS4D(0x59ccd7),
        NFS4D(0x59cd03),
        NFS4D(0x59cd38),
        NFS4D(0x59cd65)}),
    NFS4PIA({NFS4D(0x59cd8c),
        NFS4D(0x59cdca),
        NFS4D(0x59ce14),
        NFS4D(0x59ce6d),
        NFS4D(0x59ceab),
        NFS4D(0x59cee9)}),
    NFS4PIA({NFS4D(0x59cf27),
        NFS4D(0x59cf5e),
        NFS4D(0x59cf9e),
        NFS4D(0x59cfe9),
        NFS4D(0x59d020),
        NFS4D(0x59d057)}),
    NFS4PIA({NFS4D(0x59d08e),
        NFS4D(0x59d09b),
        NFS4D(0x59d0a8),
        NFS4D(0x59d0bb),
        NFS4D(0x59d0cc),
        NFS4D(0x59d0dc)}),
    NFS4PIA({NFS4D(0x59d0e9),
        NFS4D(0x59d171),
        NFS4D(0x59d239),
        NFS4D(0x59d2f4),
        NFS4D(0x59d3a5),
        NFS4D(0x59d433)}),
    NFS4PIA({NFS4D(0x59d4d5),
        NFS4D(0x59d4dd),
        NFS4D(0x59d4e5),
        NFS4D(0x59d4f3),
        NFS4D(0x59d4ff),
        NFS4D(0x59d50a)}),
    NFS4PIA({NFS4D(0x59d512),
        NFS4D(0x59d59f),
        NFS4D(0x59d667),
        NFS4D(0x59d722),
        NFS4D(0x59d7d3),
        NFS4D(0x59d861)}),
    NFS4PIA({NFS4D(0x59d903),
        NFS4D(0x59d90b),
        NFS4D(0x59d913),
        NFS4D(0x59d921),
        NFS4D(0x59d92d),
        NFS4D(0x59d938)}),
    NFS4PIA({NFS4D(0x59d940),
        NFS4D(0x59d9ac),
        NFS4D(0x59da3e),
        NFS4D(0x59dae2),
        NFS4D(0x59db7d),
        NFS4D(0x59dbf6)}),
    NFS4PIA({NFS4D(0x59dc7f),
        NFS4D(0x59dc87),
        NFS4D(0x59dc8f),
        NFS4D(0x59dc9d),
        NFS4D(0x59dca9),
        NFS4D(0x59dcb4)}),
    {0},
    {0},
    -175,
    146,
    NFS4PI(NFS4D(0x59e098)),
    1,
    {1, 1, 1, 388, 387, 367, 467},
    -1,
    -1,
    {-1},
    NFS4PI(NFS4D(0x59e0a0)),
    NFS4PI(NFS4D(0x828950)),
    {0},
    NFS4PI(NFS4D(0x59e0a5)),
    {0},
    NFS4PI(((void *)evpanel_fill_trophy_list)),
    {0},
    NFS4PI(NFS4D(0x59e0aa)),
    {0},
    NFS4PI(((void *)evpanel_page_button_cb)),
    {0},
    NFS4PI(NFS4D(0x59e0b0)),
    {0},
    NFS4PI(NFS4D(0x59e0b4)),
    {0},
    NFS4PI(NFS4D(0x59e0b8)),
    NFS4PI(NFS4D(0x8289d0)),
    {0},
    NFS4PI(NFS4D(0x59e0bd)),
    {0},
    NFS4PI(((void *)evpanel_fill_event_list)),
    {0},
    NFS4PI(NFS4D(0x59e0c2)),
    {0},
    NFS4PI(((void *)evpanel_page_button_cb)),
    {0},
    NFS4PI(NFS4D(0x59e0c8)),
    {0},
    NFS4PI(((void *)evpanel_fill_car_info_list)),
    {0},
    NFS4PI(NFS4D(0x59e0ce)),
    {0},
    NFS4PI(((void *)evpanel_fill_car_stat_rows)),
    {0},
    NFS4PI(NFS4D(0x59e0d4)),
    {0},
    NFS4PI(((void *)evpanel_page_button_cb)),
    {0},
    NFS4PI(NFS4D(0x59e0da)),
    {0},
    NFS4PI(((void *)evpanel_fill_repair_list)),
    {0},
    NFS4PI(NFS4D(0x59e0e0)),
    NFS4PI(NFS4D(0x828dd0)),
    {0},
    NFS4PI(NFS4D(0x59e0e6)),
    {0},
    NFS4PI(((void *)evpanel_page_button_cb)),
    {0},
    NFS4PIA({NFS4D(0x5be958),
        NFS4D(0x5be9c8),
        NFS4D(0x5bea70),
        NFS4D(0x5beae0)}),
    {0},
    1.25,
    -1.0,
    7.5,
    -0.02777777798473835,
    0.8333333134651184,
    {0.0, 2.152394441202919e-42, 0.75, -1.5, 8.5, -0.0416666679084301, 0.9722222089767456, 0.0, 1.793662034335766e-42, 0.25, -2.0, 9.5, -0.0555555559694767, 0.8611111044883728, 0.0, 2.152394441202919e-42, -0.25, -1.5, 13.5, -0.125, 0.5, 0.0, 2.6904930515036488e-42, -1.25, -2.0, 9.5, -0.013888888992369175, 0.625, 0.0, 2.152394441202919e-42, 0.0, -2.0, 8.5, -0.0416666679084301, 0.25, 0.0, 2.6904930515036488e-42},
    {1.0, -0.5, 0.375, -0.3125, 0.2734375, -0.24609375, 0.2255859375, -0.20947265625, 0.196380615234375, -0.1854705810546875},
    {1, 2},
    {1, 2},
    255,
    255,
    255,
    111,
    "\000\000\310A",
    "\000\000HB",
    "\000\000\310B",
    "\000\000\226C\000\000\000\000\000\000\310A\000\000\252B\000\000HC\000"
        "\000\000\000\000\000\240A\000\000\226B\000\000\026C\000\000\000\000\000"
        "\000\310A\000\000HB\000\000\026C\000\000\000\000\000\000\000\000\000\000"
        " B\000\000\310B\000\000\000\000\000\000\000\000\000\000\014B\000\000\226"
        "B",
    "\000\000\240B",
    "\000\000\360A\000\000pB\000\000\310A\000\000 B\000\000\240A\000\000\240A"
        "\000\000 A\000\000\000\000\000\000 A\000\000\000\000\000\000 A",
    256,
    128,
    0.18000000715255737,
    0.1899999976158142,
    0.1899999976158142,
    255,
    "\077",
    NFS4PIA({NFS4D(0x59e417),
        NFS4D(0x59e41b),
        NFS4D(0x59e41f),
        NFS4D(0x59e423)}),
    NFS4PIA({NFS4D(0x59e427),
        NFS4D(0x59e42d)}),
    {0},
    NFS4PIA({NFS4D(0x59e433),
        NFS4D(0x59e439)}),
    {0},
    NFS4PIA({NFS4D(0x59e43f),
        NFS4D(0x59e445)}),
    {0},
    NFS4PIA({NFS4D(0x59e44b),
        NFS4D(0x59e451)}),
    {0},
    NFS4PIA({NFS4D(0x59e457),
        NFS4D(0x59e45d)}),
    {0},
    NFS4PIA({NFS4D(0x59e463),
        NFS4D(0x59e469)}),
    {0},
    NFS4PIA({NFS4D(0x59e46f),
        NFS4D(0x59e473)}),
    {0},
    NFS4PIA({NFS4D(0x59e477),
        NFS4D(0x59e47c),
        NFS4D(0x59e481)}),
    {0},
    NFS4PIA({NFS4D(0x59e486),
        NFS4D(0x59e48a),
        NFS4D(0x59e48e)}),
    {0},
    NFS4PIA({NFS4D(0x59e492),
        NFS4D(0x59e496),
        NFS4D(0x59e49a)}),
    {0},
    NFS4PIA({NFS4D(0x59e49e),
        NFS4D(0x59e4a2),
        NFS4D(0x59e4a6)}),
    {0},
    NFS4PI(NFS4D(0x59e4aa)),
    {0},
    NFS4PI(NFS4D(0x59e4af)),
    {0},
    NFS4PIA({NFS4D(0x59e4b4),
        NFS4D(0x59e4b8),
        NFS4D(0x59e4bc)}),
    {0},
    NFS4PIA({NFS4D(0x59e4c0),
        NFS4D(0x59e4c4),
        NFS4D(0x59e4c8)}),
    {0},
    NFS4PI(NFS4D(0x59e4cc)),
    {0},
    NFS4PI(NFS4D(0x59e4d1)),
    {0},
    NFS4PI(NFS4D(0x59e4d6)),
    {0},
    {0.0, 1.0, 0.0, 0.02500000037252903},
    0.07500000298023224,
    {0.07500000298023224, 0.07500000298023224},
    {15, 8, 2, 1, 6, 3, 9, 7, 14},
    {1, 1, 8, 14, 8, 9, 8, 8, 13, 12, 8, 9, 8, 6, 12, 8, 8, 7, 8, 9, 8},
    {1},
    "Please enter a new persona name.",
    NFS4PI(NFS4D(0x59e662)),
    NFS4PIA({((void *)npsq_cmd_nop_b),
        ((void *)npsq_cmd_login),
        ((void *)npsq_cmd_logout),
        ((void *)npsq_cmd_enum_personas),
        ((void *)npsq_cmd_create_persona),
        ((void *)npsq_cmd_select_persona),
        ((void *)npsq_cmd_delete_persona),
        ((void *)npsq_cmd_logout_persona),
        ((void *)npsq_cmd_connect_lobby),
        ((void *)npsq_cmd_disconnect_lobby),
        ((void *)npsq_cmd_connect_room_server),
        ((void *)npsq_cmd_update_room_list),
        ((void *)npsq_cmd_disconnect_room_server),
        ((void *)npsq_cmd_create_room),
        ((void *)npsq_cmd_join_room),
        ((void *)npsq_cmd_leave_room),
        ((void *)npsq_cmd_change_room_info),
        ((void *)npsq_cmd_update_room_user_list_a),
        ((void *)npsq_cmd_update_room_user_list_b),
        ((void *)npsq_cmd_room_ready_player),
        ((void *)npsq_cmd_change_user_info),
        ((void *)npsq_cmd_start_game_server),
        ((void *)npsq_cmd_connect_game_server),
        ((void *)npsq_cmd_disconnect_game_server),
        ((void *)npsq_cmd_forward_50fe20),
        ((void *)npsq_cmd_forward_50ff10),
        ((void *)npsq_cmd_forward_50ff60),
        ((void *)npsq_cmd_forward_510400),
        ((void *)npsq_cmd_enum_buddies),
        ((void *)npsq_cmd_add_buddy),
        ((void *)npsq_cmd_remove_buddy),
        ((void *)npsq_cmd_get_lobby_user_info),
        ((void *)npsq_cmd_measure_latency),
        ((void *)npsq_cmd_abort_push),
        ((void *)npsq_cmd_nop_a)}),
    -1,
    1,
    1,
    640,
    4194304,
    {0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.7014118346046923e+38},
    {0.0, 1.401298464324817e-45, 1.2611686178923354e-44, 1.1210387714598537e-44, 2.802596928649634e-45, 4.203895392974451e-45, 1.5414283107572988e-44, 1.401298464324817e-44, 1.401298464324817e-45, 2.802596928649634e-45, 7.006492321624085e-45, 5.605193857299268e-45, 8.407790785948902e-45, 9.80908925027372e-45, 1.401298464324817e-44, 1.2611686178923354e-44},
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\377\177\077\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\377\177\077\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\377\177\077",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\377\177\077\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\377\177\077\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\377\177\077\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\377\177\077",
    -1,
    1,
    1,
    "HayBale\000\000\000\000\000\000\000\000\000\320\007\000\000\232\231Y\077"
        "\315\314L\077Median\000\000\000\000\000\000\000\000\000\000`\011\000\000"
        "\000\000@\077\037\205+\077",
    0xffffffffU,
    -1,
    100000,
    NFS4PIA({(char *)NFS4D(0x59ee35),
        (char *)NFS4D(0x59ee3d),
        (char *)NFS4D(0x59ee44),
        (char *)NFS4D(0x59ee4b),
        (char *)NFS4D(0x59ee53),
        (char *)NFS4D(0x59ee5b),
        (char *)NFS4D(0x59ee63)}),
    NFS4PIA({(char *)NFS4D(0x59ee6b),
        (char *)NFS4D(0x59ee72),
        (char *)NFS4D(0x59ee79),
        (char *)NFS4D(0x59ee80),
        (char *)NFS4D(0x59ee87),
        (char *)NFS4D(0x59ee8d),
        (char *)NFS4D(0x59ee94),
        (char *)NFS4D(0x59ee9d)}),
    {0.0, 1.0},
    {1.0, 1.0, 0.8500000238418579, 0.699999988079071},
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\001\000\000\000\001\000\000\000@\000\000\000\000\000\000\000\000\000"
        "\360A\000\000@@\000\000 @\000\000`@\315\314L>\315\314L=\315\314\314<\000"
        "\000\300<\000\000\240\276\315\314\314=\000\000\000\077fff\077\000\000"
        "\000\000333\077\000\000\000\277\000\000\000\077\377\377\377\200\000\000"
        "\000 \000\000\000\000\000\000\000\000\000\000\000\000\000\000\264B\000"
        "\000\000\000\012\000\000\000`\000\000\000\001\000\000\000\012\327\243="
        "\232\231\031>\377\377\377\177\000\000\000\000\000\000\000\000<\000\000"
        "\000\002\000\000\000\001\000\000\000\200\000\000\000\001\000\000\000\000"
        "\000\360AffF@\000\000\000@\000\000`@\000\000\000\077\315\314\314=\315"
        "\314L=\000\000@=\000\000\000\000\000\000\000\077\000\000\000\077\315\314"
        "L\077\000\000\000\000\000\000@\077\000\000@@\000\000\000\077\337\337\337"
        "\177\000\000\000\177\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\026C",
    "\003",
    {30, 16, 0, 1106247680, 1073741824, 1084227584, 1073741824, 1056964608, 1017370378, 1028443341, 1023410176, -1098907648, 0, 1056964608, 1065353216, 0, 1008981770, 0, 0, -1, -16726273, 0, 1, 1, 1112014848, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 64, 0, 1106247680, 1080033280, 1075838976, 1080033280, 1065353216, 1028443341, 1020054733, 1019215872, -1103101952, 1053609165, 1036831949, 1064514355, 0, 1050253722, 1036831949, 1056964608, -1, 0, 0, 0, 0, 1120403456, 0, 1, 76800, 1, 1038845215, 0, -1879048193, 981668463, 0, 3, 5, 1, 64, 0, 1106247680, 1080033280, 1075838976, 1080033280, 1045220557, 1028443341, 1020054733, 1019215872, -1105199104, 1048576000, 1050253722, 1063675494, 0, 1056964608, 1048576000, 1036831949, -452984833, 0, 0, 0, 0, 1119092736, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 1, 256, 3, 0, 1069547520, 1056964608, 1056964608, 1056964608, 0, 0, 0, 0, 1036831949, 1056964608, 1064514355, 0, 1061158912, 1075838976, 1056964608, 2147483647, 2134917184, 0, 128, 0, 1125515264},
    "\007\000\000\000\001\000\000\000\010\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\240@\000\000\000@\000\000`@\000\000\000\077\315\314\314"
        "=\315\314L=\000\000@=\000\000\000\000\232\231\231>\000\000\000\077\000"
        "\000\200\077\000\000\000\000\000\000\000\077\000\000\000@\000\000\000"
        "\077",
    255,
    255,
    255,
    255,
    255,
    127,
    0,
    "\377\000\000\000\000\001\000\000\000\000\000\000\000\000\000\026C",
    "\010\000\000\000\001\000\000\0008\000\000\000\002\000\000\000\000\000"
        "\000\000\000\000\240@\000\000\000@\000\000`@\000\000\000\077\315\314\314"
        "=\315\314L=\000\000@=\000\000\000\000\315\314L>\000\000\000\07733s\077"
        "\000\000\000\000\000\000\000\077\000\000@@\000\000\000\077\377\377\377"
        "\377\177\177\000\377\000\000\000\000\001\000\000\000\000\000\000\000\000"
        "\000\360B",
    "\011\000\000\000\001\000\000\000@\000\000\000\002\000\000\000\000\000"
        "\000\000\000\000\240@\000\000\000@\000\000`@\000\000\000\077\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\315\314L>\000\000"
        "\000\07733s\077\000\000\000\000\000\000\000\077\000\000@@\000\000\000"
        "\077\377\377\377\377\000\000\000\377\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000HC\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\012\000\000\000\001\000\000\000"
        " \000\000\000\001\000\000\000\000\000HBffF@\000\000\000@\000\000`@\000"
        "\000\000\077\217\302u=\315\314L=\232\231Y=\000\000 \276\000\000\000\077f"
        "ff\077fff\077\000\000\000\000\000\000@\077\000\000\200@\000\000\000\077"
        "\377\377\377\177\000\000\000\177\000\000\000\000\200\000\000\000\000\000"
        "\000\000\000\000\360B\000\000\000\000\005\000\000\000\200\000\000\000"
        "\001\000\000\000\315\314L>\000\000\200>\377\354\354\377\000\000\000\000"
        "\000\000\000\000<\000\000\000\013\000\000\000\001\000\000\000@\000\000"
        "\000\000\000\000\000\000\000\360A\000\000@@\000\000 @\000\000`@\315\314L"
        ">\315\314L=\315\314\314<\000\000\300<\000\000 \276\315\314L>\000\000\000"
        "\077\315\314L\077\000\000\000\000333\077\000\000\000\277\000\000\000\077"
        "\377\377\377\377\000\000\000\377\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\310B\000\000\000\000\002\000\000\000\000\004\000\000"
        "\000\000\000\000\315\314L>\232\231\031>\377\377\377\177\000\000\000\000"
        "\000\000\000\000<\000\000\000\014\000\000\000\002\000\000\000\200\000"
        "\000\000\002\000\000\000\000\000pAff\006@\000\000\000\000\000\000 @\000"
        "\000\000@\315\314L>\315\314L=\000\000\200<fff\275\315\314\314=\000\000"
        "\200\07733s\077\001\000\000\000\000\000\200>\000\000\000\000\000\000\200"
        ">\377\377\377\377",
    255,
    127,
    0,
    "\000\000\000\000\000\000\000\000\000\000\000\264B\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\015"
        "\000\000\000\003\000\000\000\200\000\000\000\000\000\000\000\000\000\000"
        "\00033\203@\000\000\000\000\000\000\260@\000\000\000@\315\314L>\315\314L"
        "=\000\000\200<\315\314\234\276\315\314\314=\000\000\200\07733s\077\000"
        "\000\000\000\232\231\031\077\000\000\000\000\000\000\200>\377\377\377"
        "\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\264B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\016\000\000\000\017\000\000\000\200\000\000"
        "\000\000\000\000\000\000\000\000\00033\203@\000\000\000\000\000\000\260@"
        "\000\000\000@\315\314L>\315\314L=\000\000\200<\315\314\234\276\315\314"
        "\314=\000\000\200\07733s\077\000\000\000\000\315\314\314=\000\000\000"
        "\000\000\000\200>\377\377\377\377\000\000\000\000\077\077\077\077\000"
        "\000\000\000\000\000\000\000\000\000\264B",
    "\017\000\000\000\001\000\000\000\200\000\000\000\003\000\000\000\000\000"
        "\000\000\000\000\300\077\000\000`\300\000\000\000\077\000\000\000\077"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\315\314"
        "\314=\000\000\000\07733s\077\000\000\000\000\000\000\000\077\000\000\000"
        "@\000\000\000\077\377\377\377\377\000\000\000\377\000\000\000\000\200"
        "\000\000\000\000\000\000\000\000\000\026C",
    "::'''.",
    "..\042\042\042,",
    NFS4PI(NFS4D(0x59f731)),
    NFS4PI(NFS4D(0x59f741)),
    NFS4PI(NFS4D(0x59f74f)),
    NFS4PI(NFS4D(0x59f75e)),
    NFS4PI(NFS4D(0x59f76c)),
    NFS4PI(NFS4D(0x59f77b)),
    NFS4PI(NFS4D(0x59f788)),
    NFS4PI(NFS4D(0x59f796)),
    NFS4PI(NFS4D(0x59f7a3)),
    NFS4PI(NFS4D(0x59f7af)),
    NFS4PI(NFS4D(0x59f7bc)),
    NFS4PI(NFS4D(0x59f7c8)),
    NFS4PI(NFS4D(0x59f7d5)),
    NFS4PI(NFS4D(0x59f7e0)),
    NFS4PI(NFS4D(0x59f7eb)),
    NFS4PI(NFS4D(0x59f7fb)),
    NFS4PI(NFS4D(0x59f806)),
    NFS4PI(NFS4D(0x59f815)),
    NFS4PI(NFS4D(0x59f822)),
    NFS4PI(NFS4D(0x59f831)),
    NFS4PI(NFS4D(0x59f83e)),
    NFS4PI(NFS4D(0x59f84c)),
    NFS4PI(NFS4D(0x59f858)),
    NFS4PI(NFS4D(0x59f868)),
    {1.0, 0.9800000190734863, 0.9300000071525574, 0.8999999761581421, 0.9800000190734863, 0.8999999761581421, 0.5099999904632568, 0.949999988079071, 0.949999988079071, 0.8700000047683716, 0.9800000190734863, 0.9800000190734863, 0.949999988079071, 0.8999999761581421, 1.0, 0.8700000047683716, 0.9800000190734863, 0.9800000190734863, 0.9800000190734863, 0.9800000190734863, 0.9800000190734863, 0.9800000190734863, 0.9800000190734863, 0.9800000190734863},
    {1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 0.8999999761581421, 0.7829999923706055, 0.675000011920929, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 1.0, 0.8700000047683716, 0.75, 0.6000000238418579, 0.5220000147819519, 0.44999998807907104, 0.8999999761581421, 0.7829999923706055, 0.675000011920929, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 0.8999999761581421, 0.7829999923706055, 0.675000011920929, 1.0, 0.8700000047683716, 0.75, 0.8999999761581421, 0.7829999923706055, 0.675000011920929, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75},
    {0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 3, 0, 1, 0, 0, 1084227584, 1101004800, 4, 0, 2, 1036831949, 7, 4, 0, 0, 0, 5, 2, 2, 1008981770, 17, 0, 1065353216, 1084227584, 1101004800, 12, 1, 3, 0, 1, 0, 0, 1077936128, 1101004800, 2, 0, 2, 1039516303, 7, 4, 0, 1084227584, 1101004800, 10, 0, 0, 0, 3, 2, 0, 0, 0, 0, 1, 3, 1028443341, 1, 0, 0, 0, 0, 0, 0, 1, 0, 16, 0, 0, 1090519040, 1101004800, 1, 0, 1, 1022739087, 16, 16, 0, 0, 0, 0, 1, 3, 0, 1, 0, 1065353216, 1084227584, 1101004800, 12, 1, 3, 0, 1, 0, 0, 0, 0, 0, 1, 3, 1034147594, 1, 0, 0, 1077936128, 1101004800, 2, 0, 2, 1039516303, 7, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1090519040, 1101004800, 1, 0, 1, 1022739087, 16, 16, 0, 0, 0, 0, 1, 3, 1036831949, 1, 0, 0, 0, 0, 0, 1, 3, 1036831949, 1, 0, 0, 0, 0, 0, 1, 3, 1045220557, 1, 0, 0, 0, 0, 0, 1, 3, 1045220557, 1, 0, 0, 0, 0, 0, 1, 3, 1028443341, 1, 0, 0, 0, 0, 0, 1, 3, 1028443341, 1, 0, 0, 0, 0, 0, 0, 3, 1041865114, 1, 0, 0, 0, 0, 0, 0, 3, 1041865114, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 1084227584, 1101004800, 11, 0, 11, 1036831949, 7, 4, 0, 0, 0, 11, 2, 11, 1008981770, 7, 0, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 0, 0, 11, 0, 11, 1039516303, 7, 4, 0, 1084227584, 1101004800, 10, 0, 0, 0, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 0, 0, 0, 0, 1, 0, 16, 0, 0, 1090519040, 1101004800, 1, 0, 1, 1022739087, 16, 16, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 0, 0, 11, 0, 11, 1039516303, 7, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1090519040, 1101004800, 1, 0, 1, 1022739087, 16, 16, 0, 1084227584, 1101004800, 10, 0, 3, 1036831949, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1036831949, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1045220557, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1045220557, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1041865114, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1041865114, 3, 2, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 1084227584, 1101004800, 11, 0, 11, 1036831949, 7, 4, 0, 0, 0, 11, 2, 11, 1008981770, 7, 0, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 0, 0, 11, 0, 11, 1039516303, 7, 0, 0, 1084227584, 1101004800, 10, 0, 0, 0, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 0, 0, 0, 0, 1, 0, 16, 0, 0, 1090519040, 1101004800, 1, 0, 1, 1022739087, 16, 16, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 0, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 0, 0, 11, 0, 11, 1039516303, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1090519040, 1101004800, 1, 0, 1, 1022739087, 16, 16, 0, 1084227584, 1101004800, 10, 0, 3, 1036831949, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1036831949, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1045220557, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1045220557, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1028443341, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1041865114, 3, 2, 0, 1084227584, 1101004800, 10, 0, 3, 1041865114, 3, 2},
    {1.0, 1.0, 0.75, 0.800000011920929, 0.9800000190734863, 0.800000011920929, 0.75, 0.949999988079071, 0.75, 0.75, 0.9800000190734863, 0.949999988079071, 0.949999988079071, 0.800000011920929, 1.0, 0.75, 0.9800000190734863, 0.9800000190734863, 0.800000011920929, 0.800000011920929, 0.800000011920929, 0.800000011920929, 0.800000011920929, 0.800000011920929},
    {1.0, 0.8700000047683716, 0.75, 1.0, 0.8700000047683716, 0.75, 0.75, 0.6524999737739563, 0.5625, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.9800000190734863, 0.8525999784469604, 0.7350000143051147, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.75, 0.6524999737739563, 0.5625, 0.949999988079071, 0.8264999985694885, 0.7124999761581421, 0.75, 0.6524999737739563, 0.5625, 0.75, 0.6524999737739563, 0.5625, 0.9800000190734863, 0.8525999784469604, 0.7350000143051147, 0.949999988079071, 0.8264999985694885, 0.7124999761581421, 0.949999988079071, 0.8264999985694885, 0.7124999761581421, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 1.0, 0.8700000047683716, 0.75, 0.75, 0.6524999737739563, 0.5625, 0.9800000190734863, 0.8525999784469604, 0.7350000143051147, 0.9800000190734863, 0.8525999784469604, 0.7350000143051147, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.800000011920929, 0.6959999799728394, 0.6000000238418579, 0.800000011920929, 0.6959999799728394, 0.6000000238418579},
    0xffffffffU,
    -1,
    NFS4PIA({(char *)NFS4D(0x59f8f2),
        (char *)NFS4D(0x59f905),
        (char *)NFS4D(0x59f915),
        (char *)NFS4D(0x59f929),
        (char *)NFS4D(0x59f938),
        (char *)NFS4D(0x59f94a),
        (char *)NFS4D(0x59f95b),
        (char *)NFS4D(0x59f96b),
        (char *)NFS4D(0x59f977),
        (char *)NFS4D(0x59f98d),
        (char *)NFS4D(0x59f999),
        (char *)NFS4D(0x59f9a6),
        (char *)NFS4D(0x59f9b2),
        (char *)NFS4D(0x59f9c7),
        (char *)NFS4D(0x59f9d9),
        (char *)NFS4D(0x59f9fa),
        (char *)NFS4D(0x59fa05),
        (char *)NFS4D(0x59fa0f),
        (char *)NFS4D(0x59fa1a),
        (char *)NFS4D(0x59fa2b),
        (char *)NFS4D(0x59fa3c),
        (char *)NFS4D(0x59fa4f),
        (char *)NFS4D(0x59fa61),
        (char *)NFS4D(0x59fa73),
        (char *)NFS4D(0x59fa85),
        (char *)NFS4D(0x59fa96),
        (char *)NFS4D(0x59faaa),
        (char *)NFS4D(0x59faba),
        (char *)NFS4D(0x59face),
        (char *)NFS4D(0x59fae3),
        (char *)NFS4D(0x59faf7),
        (char *)NFS4D(0x59fb09),
        (char *)NFS4D(0x59fb18),
        (char *)NFS4D(0x59fb25),
        (char *)NFS4D(0x59fb37),
        (char *)NFS4D(0x59fb49),
        (char *)NFS4D(0x59fb5c),
        (char *)NFS4D(0x59fb6c),
        (char *)NFS4D(0x59fb7d),
        (char *)NFS4D(0x59fb93),
        (char *)NFS4D(0x59fba8),
        (char *)NFS4D(0x59fbc0),
        (char *)NFS4D(0x59fbd5),
        (char *)NFS4D(0x59fbe6),
        (char *)NFS4D(0x59fbfe),
        (char *)NFS4D(0x59fc16),
        (char *)NFS4D(0x59fc2b),
        (char *)NFS4D(0x59fc3b),
        (char *)NFS4D(0x59fc4f),
        (char *)NFS4D(0x59fc66),
        (char *)NFS4D(0x59fc78),
        (char *)NFS4D(0x59fc8d),
        (char *)NFS4D(0x59fca3),
        (char *)NFS4D(0x59fcbc),
        (char *)NFS4D(0x59fcd2),
        (char *)NFS4D(0x59fce7),
        (char *)NFS4D(0x59fcfc),
        (char *)NFS4D(0x59fd0e),
        (char *)NFS4D(0x59fd20),
        (char *)NFS4D(0x59fd2f),
        (char *)NFS4D(0x59fd41),
        (char *)NFS4D(0x59fd54),
        (char *)NFS4D(0x59fd66),
        (char *)NFS4D(0x59fd7a),
        (char *)NFS4D(0x59fd8d),
        (char *)NFS4D(0x59fd9c),
        (char *)NFS4D(0x59fdad),
        (char *)NFS4D(0x59fdbd),
        (char *)NFS4D(0x59fdc7),
        (char *)NFS4D(0x59fdd1),
        (char *)NFS4D(0x59fddb),
        (char *)NFS4D(0x59fde7),
        (char *)NFS4D(0x59fdf5),
        (char *)NFS4D(0x59fe04),
        (char *)NFS4D(0x59fe12),
        (char *)NFS4D(0x59fe20),
        (char *)NFS4D(0x59fe33),
        (char *)NFS4D(0x59fe40),
        (char *)NFS4D(0x59fe51),
        (char *)NFS4D(0x59fe60),
        (char *)NFS4D(0x59fe71),
        (char *)NFS4D(0x59fe83),
        (char *)NFS4D(0x59fe95),
        (char *)NFS4D(0x59fead),
        (char *)NFS4D(0x59feb6),
        (char *)NFS4D(0x59fecd),
        (char *)NFS4D(0x59fed9),
        (char *)NFS4D(0x59fee5),
        (char *)NFS4D(0x59feef),
        (char *)NFS4D(0x59fefe),
        (char *)NFS4D(0x59ff0c),
        (char *)NFS4D(0x59ff1a),
        (char *)NFS4D(0x59ff27),
        (char *)NFS4D(0x59ff32),
        (char *)NFS4D(0x59ff3b),
        (char *)NFS4D(0x59ff45),
        (char *)NFS4D(0x59ff52),
        (char *)NFS4D(0x59ff5d),
        (char *)NFS4D(0x59ff6a),
        (char *)NFS4D(0x59ff76),
        (char *)NFS4D(0x59ff86),
        (char *)NFS4D(0x59ff92),
        (char *)NFS4D(0x59ff9c),
        (char *)NFS4D(0x59ffa6),
        (char *)NFS4D(0x59ffb2),
        (char *)NFS4D(0x59ffc8),
        (char *)NFS4D(0x59ffde),
        (char *)NFS4D(0x59fff2),
        (char *)NFS4D(0x5a0000),
        (char *)NFS4D(0x5a000f),
        (char *)NFS4D(0x5a001f),
        (char *)NFS4D(0x5a0030),
        (char *)NFS4D(0x5a0048),
        (char *)NFS4D(0x5a005b),
        (char *)NFS4D(0x5a006e),
        (char *)NFS4D(0x5a0084),
        (char *)NFS4D(0x5a0098),
        (char *)NFS4D(0x5a00ab),
        (char *)NFS4D(0x5a00b9),
        (char *)NFS4D(0x5a00ca),
        (char *)NFS4D(0x5a00d8),
        (char *)NFS4D(0x5a00e7),
        (char *)NFS4D(0x5a00f5),
        (char *)NFS4D(0x5a0104),
        (char *)NFS4D(0x5a0111),
        (char *)NFS4D(0x5a011f),
        (char *)NFS4D(0x5a0130),
        (char *)NFS4D(0x5a0144),
        (char *)NFS4D(0x5a014e),
        (char *)NFS4D(0x5a015c),
        (char *)NFS4D(0x5a0166),
        (char *)NFS4D(0x5a0174),
        (char *)NFS4D(0x5a0182),
        (char *)NFS4D(0x5a018f),
        (char *)NFS4D(0x5a01a0),
        (char *)NFS4D(0x5a01b2),
        (char *)NFS4D(0x5a01c3),
        (char *)NFS4D(0x5a01d5),
        (char *)NFS4D(0x5a01e8),
        (char *)NFS4D(0x5a01f8),
        (char *)NFS4D(0x5a0204),
        (char *)NFS4D(0x5a0213),
        (char *)NFS4D(0x5a0220),
        (char *)NFS4D(0x5a022f),
        (char *)NFS4D(0x5a023d),
        (char *)NFS4D(0x5a024e),
        (char *)NFS4D(0x5a0258),
        (char *)NFS4D(0x5a0266),
        (char *)NFS4D(0x5a0275),
        (char *)NFS4D(0x5a0283),
        (char *)NFS4D(0x5a029d),
        (char *)NFS4D(0x5a02ab),
        (char *)NFS4D(0x5a02bb),
        (char *)NFS4D(0x5a02ce),
        (char *)NFS4D(0x5a02db),
        (char *)NFS4D(0x5a02ea),
        (char *)NFS4D(0x5a02fc),
        (char *)NFS4D(0x5a0306),
        (char *)NFS4D(0x5a0313),
        (char *)NFS4D(0x5a0321),
        (char *)NFS4D(0x5a032d),
        (char *)NFS4D(0x5a0343),
        (char *)NFS4D(0x5a035b),
        (char *)NFS4D(0x5a036f),
        (char *)NFS4D(0x5a037a),
        (char *)NFS4D(0x5a0385),
        (char *)NFS4D(0x5a0398),
        (char *)NFS4D(0x5a03b0),
        (char *)NFS4D(0x5a03bf),
        (char *)NFS4D(0x5a03da),
        (char *)NFS4D(0x5a03ec),
        (char *)NFS4D(0x5a03ff),
        (char *)NFS4D(0x5a040f),
        (char *)NFS4D(0x5a041e),
        (char *)NFS4D(0x5a042f),
        (char *)NFS4D(0x5a0445),
        (char *)NFS4D(0x5a0459),
        (char *)NFS4D(0x5a046d),
        (char *)NFS4D(0x5a047c),
        (char *)NFS4D(0x5a048c),
        (char *)NFS4D(0x5a049c),
        (char *)NFS4D(0x5a04ab),
        (char *)NFS4D(0x5a04bb),
        (char *)NFS4D(0x5a04c9),
        (char *)NFS4D(0x5a04d7),
        (char *)NFS4D(0x5a04e8),
        (char *)NFS4D(0x5a04fa),
        (char *)NFS4D(0x5a050f),
        (char *)NFS4D(0x5a051f),
        (char *)NFS4D(0x5a052d),
        (char *)NFS4D(0x5a053b),
        (char *)NFS4D(0x5a054c),
        (char *)NFS4D(0x5a055b),
        (char *)NFS4D(0x5a0569),
        (char *)NFS4D(0x5a057b),
        (char *)NFS4D(0x5a058e),
        (char *)NFS4D(0x5a05a2),
        (char *)NFS4D(0x5a05b4),
        (char *)NFS4D(0x5a05c8),
        (char *)NFS4D(0x5a05de),
        (char *)NFS4D(0x5a05f8),
        (char *)NFS4D(0x5a0610),
        (char *)NFS4D(0x5a0626),
        (char *)NFS4D(0x5a063d),
        (char *)NFS4D(0x5a0654),
        (char *)NFS4D(0x5a066d),
        (char *)NFS4D(0x5a0685),
        (char *)NFS4D(0x5a069c),
        (char *)NFS4D(0x5a06ae),
        (char *)NFS4D(0x5a06c4),
        (char *)NFS4D(0x5a06dd),
        (char *)NFS4D(0x5a06ee),
        (char *)NFS4D(0x5a0703),
        (char *)NFS4D(0x5a0713),
        (char *)NFS4D(0x5a0727),
        (char *)NFS4D(0x5a0739),
        (char *)NFS4D(0x5a0747),
        (char *)NFS4D(0x5a075b),
        (char *)NFS4D(0x5a0773),
        (char *)NFS4D(0x5a0787),
        (char *)NFS4D(0x5a0798),
        (char *)NFS4D(0x5a07a9),
        (char *)NFS4D(0x5a07bb),
        (char *)NFS4D(0x5a07ca),
        (char *)NFS4D(0x5a07dd),
        (char *)NFS4D(0x5a07f2),
        (char *)NFS4D(0x5a0806),
        (char *)NFS4D(0x5a081b),
        (char *)NFS4D(0x5a082d),
        (char *)NFS4D(0x5a083e),
        (char *)NFS4D(0x5a084e),
        (char *)NFS4D(0x5a085d),
        (char *)NFS4D(0x5a086f),
        (char *)NFS4D(0x5a0882),
        (char *)NFS4D(0x5a089e),
        (char *)NFS4D(0x5a08ac),
        (char *)NFS4D(0x5a08ba),
        (char *)NFS4D(0x5a08c8),
        (char *)NFS4D(0x5a08e2),
        (char *)NFS4D(0x5a08f2),
        (char *)NFS4D(0x5a090b),
        (char *)NFS4D(0x5a0921),
        (char *)NFS4D(0x5a0937),
        (char *)NFS4D(0x5a0954),
        (char *)NFS4D(0x5a096f),
        (char *)NFS4D(0x5a098d),
        (char *)NFS4D(0x5a09a3),
        (char *)NFS4D(0x5a09bc),
        (char *)NFS4D(0x5a09d1),
        (char *)NFS4D(0x5a09e6),
        (char *)NFS4D(0x5a09f7),
        (char *)NFS4D(0x5a0a13),
        (char *)NFS4D(0x5a0a2f),
        (char *)NFS4D(0x5a0a3c),
        (char *)NFS4D(0x5a0a4d),
        (char *)NFS4D(0x5a0a5d),
        (char *)NFS4D(0x5a0a6a),
        (char *)NFS4D(0x5a0a77),
        (char *)NFS4D(0x5a0a84),
        (char *)NFS4D(0x5a0a91),
        (char *)NFS4D(0x5a0aa4),
        (char *)NFS4D(0x5a0aba),
        (char *)NFS4D(0x5a0acd),
        (char *)NFS4D(0x5a0adf),
        (char *)NFS4D(0x5a0aee),
        (char *)NFS4D(0x5a0afe),
        (char *)NFS4D(0x5a0b0a),
        (char *)NFS4D(0x5a0b1a),
        (char *)NFS4D(0x5a0b2a),
        (char *)NFS4D(0x5a0b3b),
        (char *)NFS4D(0x5a0b49),
        (char *)NFS4D(0x5a0b5b),
        (char *)NFS4D(0x5a0b70),
        (char *)NFS4D(0x5a0b87),
        (char *)NFS4D(0x5a0b9c),
        (char *)NFS4D(0x5a0bac),
        (char *)NFS4D(0x5a0bbb),
        (char *)NFS4D(0x5a0bc7),
        (char *)NFS4D(0x5a0bd7),
        (char *)NFS4D(0x5a0be6),
        (char *)NFS4D(0x5a0bf5),
        (char *)NFS4D(0x5a0c03),
        (char *)NFS4D(0x5a0c12),
        (char *)NFS4D(0x5a0c27),
        (char *)NFS4D(0x5a0c35),
        (char *)NFS4D(0x5a0c3f),
        (char *)NFS4D(0x5a0c4d),
        (char *)NFS4D(0x5a0c60),
        (char *)NFS4D(0x5a0c6f),
        (char *)NFS4D(0x5a0c80),
        (char *)NFS4D(0x5a0c8f),
        (char *)NFS4D(0x5a0cae),
        (char *)NFS4D(0x5a0ccd),
        (char *)NFS4D(0x5a0ce5),
        (char *)NFS4D(0x5a0cfa),
        (char *)NFS4D(0x5a0d10),
        (char *)NFS4D(0x5a0d24),
        (char *)NFS4D(0x5a0d39),
        (char *)NFS4D(0x5a0d4a),
        (char *)NFS4D(0x5a0d5e),
        (char *)NFS4D(0x5a0d71),
        (char *)NFS4D(0x5a0d84),
        (char *)NFS4D(0x5a0d90),
        (char *)NFS4D(0x5a0d9c),
        (char *)NFS4D(0x5a0da8),
        (char *)NFS4D(0x5a0db4),
        (char *)NFS4D(0x5a0dc0),
        (char *)NFS4D(0x5a0dcc),
        (char *)NFS4D(0x5a0dd8),
        (char *)NFS4D(0x5a0de4),
        (char *)NFS4D(0x5a0df0),
        (char *)NFS4D(0x5a0dfd),
        (char *)NFS4D(0x5a0e0a),
        (char *)NFS4D(0x5a0e17),
        (char *)NFS4D(0x5a0e24),
        (char *)NFS4D(0x5a0e31),
        (char *)NFS4D(0x5a0e3e),
        (char *)NFS4D(0x5a0e4b),
        (char *)NFS4D(0x5a0e58),
        (char *)NFS4D(0x5a0e65),
        (char *)NFS4D(0x5a0e72),
        (char *)NFS4D(0x5a0e7f),
        (char *)NFS4D(0x5a0e8d),
        (char *)NFS4D(0x5a0e97),
        (char *)NFS4D(0x5a0ead),
        (char *)NFS4D(0x5a0ec4),
        (char *)NFS4D(0x5a0ecd),
        (char *)NFS4D(0x5a0ed7),
        (char *)NFS4D(0x5a0ee8),
        (char *)NFS4D(0x5a0ef6),
        (char *)NFS4D(0x5a0f0a),
        (char *)NFS4D(0x5a0f1b),
        (char *)NFS4D(0x5a0f2e),
        (char *)NFS4D(0x5a0f3e),
        (char *)NFS4D(0x5a0f4a),
        (char *)NFS4D(0x5a0f53),
        (char *)NFS4D(0x5a0f5d),
        (char *)NFS4D(0x5a0f6b),
        (char *)NFS4D(0x5a0f7c),
        (char *)NFS4D(0x5a0f8c),
        (char *)NFS4D(0x5a0f95),
        (char *)NFS4D(0x5a0fa7),
        (char *)NFS4D(0x5a0fb9),
        (char *)NFS4D(0x5a0fc7),
        (char *)NFS4D(0x5a0fd9),
        (char *)NFS4D(0x5a0feb),
        (char *)NFS4D(0x5a0ffd),
        (char *)NFS4D(0x5a1011),
        (char *)NFS4D(0x5a1023),
        (char *)NFS4D(0x5a1035),
        (char *)NFS4D(0x5a1047),
        (char *)NFS4D(0x5a105d),
        (char *)NFS4D(0x5a1076),
        (char *)NFS4D(0x5a108c),
        (char *)NFS4D(0x5a109d),
        (char *)NFS4D(0x5a10b4),
        (char *)NFS4D(0x5a10c4),
        (char *)NFS4D(0x5a10d3),
        (char *)NFS4D(0x5a10eb),
        (char *)NFS4D(0x5a10ff),
        (char *)NFS4D(0x5a1115),
        (char *)NFS4D(0x5a1129),
        (char *)NFS4D(0x5a1139),
        (char *)NFS4D(0x5a114d),
        (char *)NFS4D(0x5a1164),
        (char *)NFS4D(0x5a117d),
        (char *)NFS4D(0x5a1192),
        (char *)NFS4D(0x5a11a5),
        (char *)NFS4D(0x5a11b6),
        (char *)NFS4D(0x5a11c8),
        (char *)NFS4D(0x5a11d9),
        (char *)NFS4D(0x5a11e9),
        (char *)NFS4D(0x5a11f7),
        (char *)NFS4D(0x5a1201),
        (char *)NFS4D(0x5a1212),
        (char *)NFS4D(0x5a1224),
        (char *)NFS4D(0x5a123b),
        (char *)NFS4D(0x5a1248),
        (char *)NFS4D(0x5a1254),
        (char *)NFS4D(0x5a1264),
        (char *)NFS4D(0x5a1277),
        (char *)NFS4D(0x5a128a),
        (char *)NFS4D(0x5a129b),
        (char *)NFS4D(0x5a12b0),
        (char *)NFS4D(0x5a12c9),
        (char *)NFS4D(0x5a12dc),
        (char *)NFS4D(0x5a12f2),
        (char *)NFS4D(0x5a1300),
        (char *)NFS4D(0x5a1311),
        (char *)NFS4D(0x5a1326),
        (char *)NFS4D(0x5a133e),
        (char *)NFS4D(0x5a134d),
        (char *)NFS4D(0x5a135d),
        (char *)NFS4D(0x5a1370),
        (char *)NFS4D(0x5a1380),
        (char *)NFS4D(0x5a1392),
        (char *)NFS4D(0x5a13a4),
        (char *)NFS4D(0x5a13b8),
        (char *)NFS4D(0x5a13ce),
        (char *)NFS4D(0x5a13e6),
        (char *)NFS4D(0x5a13fa),
        (char *)NFS4D(0x5a140e),
        (char *)NFS4D(0x5a1427),
        (char *)NFS4D(0x5a143d),
        (char *)NFS4D(0x5a1453),
        (char *)NFS4D(0x5a1469),
        (char *)NFS4D(0x5a1483),
        (char *)NFS4D(0x5a14a0),
        (char *)NFS4D(0x5a14ba),
        (char *)NFS4D(0x5a14d6),
        (char *)NFS4D(0x5a14ed),
        (char *)NFS4D(0x5a1502),
        (char *)NFS4D(0x5a1514),
        (char *)NFS4D(0x5a152d),
        (char *)NFS4D(0x5a153e),
        (char *)NFS4D(0x5a1556),
        (char *)NFS4D(0x5a1576),
        (char *)NFS4D(0x5a1594),
        (char *)NFS4D(0x5a15b4),
        (char *)NFS4D(0x5a15c7),
        (char *)NFS4D(0x5a15dd),
        (char *)NFS4D(0x5a15f0),
        (char *)NFS4D(0x5a1600),
        (char *)NFS4D(0x5a1617),
        (char *)NFS4D(0x5a1635),
        (char *)NFS4D(0x5a1653),
        (char *)NFS4D(0x5a1667),
        (char *)NFS4D(0x5a1683),
        (char *)NFS4D(0x5a169a),
        (char *)NFS4D(0x5a16ae),
        (char *)NFS4D(0x5a16cf),
        (char *)NFS4D(0x5a16ec),
        (char *)NFS4D(0x5a1705),
        (char *)NFS4D(0x5a171c),
        (char *)NFS4D(0x5a172a),
        (char *)NFS4D(0x5a1736),
        (char *)NFS4D(0x5a1741),
        (char *)NFS4D(0x5a174c),
        (char *)NFS4D(0x5a1764),
        (char *)NFS4D(0x5a1774),
        (char *)NFS4D(0x5a1784),
        (char *)NFS4D(0x5a1794),
        (char *)NFS4D(0x5a17a9),
        (char *)NFS4D(0x5a17b6),
        (char *)NFS4D(0x5a17c5),
        (char *)NFS4D(0x5a17d4),
        (char *)NFS4D(0x5a17dd),
        (char *)NFS4D(0x5a17ea),
        (char *)NFS4D(0x5a17f6),
        (char *)NFS4D(0x5a1806),
        (char *)NFS4D(0x5a1817),
        (char *)NFS4D(0x5a1828),
        (char *)NFS4D(0x5a1833),
        (char *)NFS4D(0x5a1840),
        (char *)NFS4D(0x5a1850),
        (char *)NFS4D(0x5a185a),
        (char *)NFS4D(0x5a1868),
        (char *)NFS4D(0x5a1872),
        (char *)NFS4D(0x5a1887),
        (char *)NFS4D(0x5a1899),
        (char *)NFS4D(0x5a18a9),
        (char *)NFS4D(0x5a18b9),
        (char *)NFS4D(0x5a18c9),
        (char *)NFS4D(0x5a18d9),
        (char *)NFS4D(0x5a18e9),
        (char *)NFS4D(0x5a18f3),
        (char *)NFS4D(0x5a18ff),
        (char *)NFS4D(0x5a190b),
        (char *)NFS4D(0x5a191a),
        (char *)NFS4D(0x5a192c),
        (char *)NFS4D(0x5a1941),
        (char *)NFS4D(0x5a1951),
        (char *)NFS4D(0x5a1965),
        (char *)NFS4D(0x5a197d),
        (char *)NFS4D(0x5a1999),
        (char *)NFS4D(0x5a19af),
        (char *)NFS4D(0x5a19c9),
        (char *)NFS4D(0x5a19de),
        (char *)NFS4D(0x5a19fb),
        (char *)NFS4D(0x5a1a0d),
        (char *)NFS4D(0x5a1a1f),
        (char *)NFS4D(0x5a1a37),
        (char *)NFS4D(0x5a1a4a),
        (char *)NFS4D(0x5a1a61),
        (char *)NFS4D(0x5a1a73),
        (char *)NFS4D(0x5a1a85),
        (char *)NFS4D(0x5a1a9a),
        (char *)NFS4D(0x5a1aa9),
        (char *)NFS4D(0x5a1ab7),
        (char *)NFS4D(0x5a1ad0),
        (char *)NFS4D(0x5a1aea),
        (char *)NFS4D(0x5a1b03),
        (char *)NFS4D(0x5a1b17),
        (char *)NFS4D(0x5a1b2b),
        (char *)NFS4D(0x5a1b46),
        (char *)NFS4D(0x5a1b5a),
        (char *)NFS4D(0x5a1b6c),
        (char *)NFS4D(0x5a1b7d),
        (char *)NFS4D(0x5a1b90),
        (char *)NFS4D(0x5a1b9f),
        (char *)NFS4D(0x5a1bac),
        (char *)NFS4D(0x5a1bbc),
        (char *)NFS4D(0x5a1bca),
        (char *)NFS4D(0x5a1bdb),
        (char *)NFS4D(0x5a1bf1),
        (char *)NFS4D(0x5a1c01),
        (char *)NFS4D(0x5a1c0f),
        (char *)NFS4D(0x5a1c23),
        (char *)NFS4D(0x5a1c30),
        (char *)NFS4D(0x5a1c47),
        (char *)NFS4D(0x5a1c5d),
        (char *)NFS4D(0x5a1c70),
        (char *)NFS4D(0x5a1c85),
        (char *)NFS4D(0x5a1c96),
        (char *)NFS4D(0x5a1caa),
        (char *)NFS4D(0x5a1cb7),
        (char *)NFS4D(0x5a1ccc),
        (char *)NFS4D(0x5a1cd8),
        (char *)NFS4D(0x5a1ce5),
        (char *)NFS4D(0x5a1cf9),
        (char *)NFS4D(0x5a1d0a),
        (char *)NFS4D(0x5a1d18),
        (char *)NFS4D(0x5a1d28),
        (char *)NFS4D(0x5a1d31),
        (char *)NFS4D(0x5a1d3d),
        (char *)NFS4D(0x5a1d49),
        (char *)NFS4D(0x5a1d53),
        (char *)NFS4D(0x5a1d61),
        (char *)NFS4D(0x5a1d6c),
        (char *)NFS4D(0x5a1d7f),
        (char *)NFS4D(0x5a1d96),
        (char *)NFS4D(0x5a1da7),
        (char *)NFS4D(0x5a1db7),
        (char *)NFS4D(0x5a1dc8),
        (char *)NFS4D(0x5a1dd9),
        (char *)NFS4D(0x5a1de9),
        (char *)NFS4D(0x5a1dfe),
        (char *)NFS4D(0x5a1e0b),
        (char *)NFS4D(0x5a1e1f),
        (char *)NFS4D(0x5a1e2f),
        (char *)NFS4D(0x5a1e42),
        (char *)NFS4D(0x5a1e54),
        (char *)NFS4D(0x5a1e63),
        (char *)NFS4D(0x5a1e70),
        (char *)NFS4D(0x5a1e7a),
        (char *)NFS4D(0x5a1e8b),
        (char *)NFS4D(0x5a1e95),
        (char *)NFS4D(0x5a1ea2),
        (char *)NFS4D(0x5a1eac),
        (char *)NFS4D(0x5a1eb8),
        (char *)NFS4D(0x5a1ec8),
        (char *)NFS4D(0x5a1eda),
        (char *)NFS4D(0x5a1ef0),
        (char *)NFS4D(0x5a1f06),
        (char *)NFS4D(0x5a1f1a),
        (char *)NFS4D(0x5a1f30),
        (char *)NFS4D(0x5a1f4a),
        (char *)NFS4D(0x5a1f64),
        (char *)NFS4D(0x5a1f6e),
        (char *)NFS4D(0x5a1f79),
        (char *)NFS4D(0x5a1f84),
        (char *)NFS4D(0x5a1f95),
        (char *)NFS4D(0x5a1fa0),
        (char *)NFS4D(0x5a1faf),
        (char *)NFS4D(0x5a1fbd),
        (char *)NFS4D(0x5a1fce),
        (char *)NFS4D(0x5a1fdc),
        (char *)NFS4D(0x5a1fe4),
        (char *)NFS4D(0x5a1ff5),
        (char *)NFS4D(0x5a2002),
        (char *)NFS4D(0x5a200c),
        (char *)NFS4D(0x5a201e),
        (char *)NFS4D(0x5a202a),
        (char *)NFS4D(0x5a2037),
        (char *)NFS4D(0x5a2043),
        (char *)NFS4D(0x5a2050),
        (char *)NFS4D(0x5a205c),
        (char *)NFS4D(0x5a2068),
        (char *)NFS4D(0x5a2076),
        (char *)NFS4D(0x5a2082),
        (char *)NFS4D(0x5a208e),
        (char *)NFS4D(0x5a209a),
        (char *)NFS4D(0x5a20a9),
        (char *)NFS4D(0x5a20b7),
        (char *)NFS4D(0x5a20c6),
        (char *)NFS4D(0x5a20da),
        (char *)NFS4D(0x5a20f0),
        (char *)NFS4D(0x5a2101),
        (char *)NFS4D(0x5a2113),
        (char *)NFS4D(0x5a2123),
        (char *)NFS4D(0x5a2132),
        (char *)NFS4D(0x5a2142),
        (char *)NFS4D(0x5a214f),
        (char *)NFS4D(0x5a215d),
        (char *)NFS4D(0x5a216a),
        (char *)NFS4D(0x5a2178),
        (char *)NFS4D(0x5a2184),
        (char *)NFS4D(0x5a2192),
        (char *)NFS4D(0x5a21a4),
        (char *)NFS4D(0x5a21b4),
        (char *)NFS4D(0x5a21c6),
        (char *)NFS4D(0x5a21d5),
        (char *)NFS4D(0x5a21e8),
        (char *)NFS4D(0x5a21f5),
        (char *)NFS4D(0x5a2204),
        (char *)NFS4D(0x5a2212),
        (char *)NFS4D(0x5a2223),
        (char *)NFS4D(0x5a2231),
        (char *)NFS4D(0x5a223f),
        (char *)NFS4D(0x5a224b),
        (char *)NFS4D(0x5a2254),
        (char *)NFS4D(0x5a225e),
        (char *)NFS4D(0x5a2269),
        (char *)NFS4D(0x5a2274),
        (char *)NFS4D(0x5a2280),
        (char *)NFS4D(0x5a228c),
        (char *)NFS4D(0x5a2296),
        (char *)NFS4D(0x5a229f),
        (char *)NFS4D(0x5a22a9),
        (char *)NFS4D(0x5a22b5),
        (char *)NFS4D(0x5a22bd),
        (char *)NFS4D(0x5a22c7),
        (char *)NFS4D(0x5a22d1),
        (char *)NFS4D(0x5a22dc),
        (char *)NFS4D(0x5a22eb),
        (char *)NFS4D(0x5a22f4),
        (char *)NFS4D(0x5a2305),
        (char *)NFS4D(0x5a231b),
        (char *)NFS4D(0x5a232d),
        (char *)NFS4D(0x5a233a),
        (char *)NFS4D(0x5a2347),
        (char *)NFS4D(0x5a2354),
        (char *)NFS4D(0x5a2361),
        (char *)NFS4D(0x5a236e),
        (char *)NFS4D(0x5a237a),
        (char *)NFS4D(0x5a2386),
        (char *)NFS4D(0x5a2392),
        (char *)NFS4D(0x5a239e),
        (char *)NFS4D(0x5a23aa),
        (char *)NFS4D(0x5a23b7),
        (char *)NFS4D(0x5a23c3),
        (char *)NFS4D(0x5a23d8),
        (char *)NFS4D(0x5a23ec),
        (char *)NFS4D(0x5a23ff),
        (char *)NFS4D(0x5a2411),
        (char *)NFS4D(0x5a2426),
        (char *)NFS4D(0x5a243a),
        (char *)NFS4D(0x5a244b),
        (char *)NFS4D(0x5a2453),
        (char *)NFS4D(0x5a245b),
        (char *)NFS4D(0x5a2463),
        (char *)NFS4D(0x5a246b),
        (char *)NFS4D(0x5a247b),
        (char *)NFS4D(0x5a248b),
        (char *)NFS4D(0x5a249c),
        (char *)NFS4D(0x5a24a5),
        (char *)NFS4D(0x5a24b0),
        (char *)NFS4D(0x5a24ba),
        (char *)NFS4D(0x5a24c4),
        (char *)NFS4D(0x5a24cd),
        (char *)NFS4D(0x5a24d9),
        (char *)NFS4D(0x5a24e4),
        (char *)NFS4D(0x5a24f3),
        (char *)NFS4D(0x5a2501),
        (char *)NFS4D(0x5a250e),
        (char *)NFS4D(0x5a2522),
        (char *)NFS4D(0x5a2535),
        (char *)NFS4D(0x5a253d),
        (char *)NFS4D(0x5a2544),
        (char *)NFS4D(0x5a2550),
        (char *)NFS4D(0x5a255a),
        (char *)NFS4D(0x5a2565),
        (char *)NFS4D(0x5a2571),
        (char *)NFS4D(0x5a2580),
        (char *)NFS4D(0x5a258d),
        (char *)NFS4D(0x5a259b),
        (char *)NFS4D(0x5a25a9),
        (char *)NFS4D(0x5a25b7),
        (char *)NFS4D(0x5a25c5),
        (char *)NFS4D(0x5a25d3),
        (char *)NFS4D(0x5a25e1),
        (char *)NFS4D(0x5a25ef),
        (char *)NFS4D(0x5a25fd),
        (char *)NFS4D(0x5a260b),
        (char *)NFS4D(0x5a261a),
        (char *)NFS4D(0x5a2629),
        (char *)NFS4D(0x5a2638),
        (char *)NFS4D(0x5a2647),
        (char *)NFS4D(0x5a2656),
        (char *)NFS4D(0x5a2665),
        (char *)NFS4D(0x5a2674),
        (char *)NFS4D(0x5a2683),
        (char *)NFS4D(0x5a2692),
        (char *)NFS4D(0x5a26a1),
        (char *)NFS4D(0x5a26b0),
        (char *)NFS4D(0x5a26bf),
        (char *)NFS4D(0x5a26ce),
        (char *)NFS4D(0x5a26dd),
        (char *)NFS4D(0x5a26ec),
        (char *)NFS4D(0x5a26fc),
        (char *)NFS4D(0x5a270c),
        (char *)NFS4D(0x5a271c),
        (char *)NFS4D(0x5a272c),
        (char *)NFS4D(0x5a273c),
        (char *)NFS4D(0x5a274c),
        (char *)NFS4D(0x5a275c),
        (char *)NFS4D(0x5a276c),
        (char *)NFS4D(0x5a277d),
        (char *)NFS4D(0x5a278d),
        (char *)NFS4D(0x5a279b),
        (char *)NFS4D(0x5a27a8),
        (char *)NFS4D(0x5a27b3),
        (char *)NFS4D(0x5a27be),
        (char *)NFS4D(0x5a27c9),
        (char *)NFS4D(0x5a27d4),
        (char *)NFS4D(0x5a27df),
        (char *)NFS4D(0x5a27ea),
        (char *)NFS4D(0x5a27f5),
        (char *)NFS4D(0x5a2800),
        (char *)NFS4D(0x5a280b),
        (char *)NFS4D(0x5a2816),
        (char *)NFS4D(0x5a2822),
        (char *)NFS4D(0x5a282e),
        (char *)NFS4D(0x5a283a),
        (char *)NFS4D(0x5a2846),
        (char *)NFS4D(0x5a2852),
        (char *)NFS4D(0x5a285e),
        (char *)NFS4D(0x5a286a),
        (char *)NFS4D(0x5a2876),
        (char *)NFS4D(0x5a2882),
        (char *)NFS4D(0x5a2893),
        (char *)NFS4D(0x5a28a4),
        (char *)NFS4D(0x5a28b5),
        (char *)NFS4D(0x5a28c6),
        (char *)NFS4D(0x5a28d6),
        (char *)NFS4D(0x5a28e6),
        (char *)NFS4D(0x5a28f6),
        (char *)NFS4D(0x5a2906),
        (char *)NFS4D(0x5a2913),
        (char *)NFS4D(0x5a2920),
        (char *)NFS4D(0x5a292d),
        (char *)NFS4D(0x5a293a),
        (char *)NFS4D(0x5a2946),
        (char *)NFS4D(0x5a2952),
        (char *)NFS4D(0x5a2961),
        (char *)NFS4D(0x5a296f),
        (char *)NFS4D(0x5a297c),
        (char *)NFS4D(0x5a298a),
        (char *)NFS4D(0x5a2995),
        (char *)NFS4D(0x5a29a2),
        (char *)NFS4D(0x5a29ab),
        (char *)NFS4D(0x5a29b5),
        (char *)NFS4D(0x5a29bf),
        (char *)NFS4D(0x5a29cc),
        (char *)NFS4D(0x5a29d7),
        (char *)NFS4D(0x5a29e0),
        (char *)NFS4D(0x5a29ed),
        (char *)NFS4D(0x5a29f9),
        (char *)NFS4D(0x5a2a05),
        (char *)NFS4D(0x5a2a11),
        (char *)NFS4D(0x5a2a1d),
        (char *)NFS4D(0x5a2a27),
        (char *)NFS4D(0x5a2a3a),
        (char *)NFS4D(0x5a2a44),
        (char *)NFS4D(0x5a2a4d),
        (char *)NFS4D(0x5a2a55),
        (char *)NFS4D(0x5a2a61),
        (char *)NFS4D(0x5a2a71),
        (char *)NFS4D(0x5a2a7d),
        (char *)NFS4D(0x5a2a8c),
        (char *)NFS4D(0x5a2a9b),
        (char *)NFS4D(0x5a2aa7),
        (char *)NFS4D(0x5a2ab3),
        (char *)NFS4D(0x5a2acd),
        (char *)NFS4D(0x5a2ae4),
        (char *)NFS4D(0x5a2afd),
        (char *)NFS4D(0x5a2b15),
        (char *)NFS4D(0x5a2b28),
        (char *)NFS4D(0x5a2b38),
        (char *)NFS4D(0x5a2b4a),
        (char *)NFS4D(0x5a2b5b),
        (char *)NFS4D(0x5a2b6b),
        (char *)NFS4D(0x5a2b7b),
        (char *)NFS4D(0x5a2b89),
        (char *)NFS4D(0x5a2b96),
        (char *)NFS4D(0x5a2ba5),
        (char *)NFS4D(0x5a2bb1),
        (char *)NFS4D(0x5a2bbe),
        (char *)NFS4D(0x5a2bcd),
        (char *)NFS4D(0x5a2bd9),
        (char *)NFS4D(0x5a2be8),
        (char *)NFS4D(0x5a2bf4),
        (char *)NFS4D(0x5a2bff),
        (char *)NFS4D(0x5a2c07),
        (char *)NFS4D(0x5a2c10),
        (char *)NFS4D(0x5a2c21),
        (char *)NFS4D(0x5a2c33),
        (char *)NFS4D(0x5a2c3f),
        (char *)NFS4D(0x5a2c4c),
        (char *)NFS4D(0x5a2c5f),
        (char *)NFS4D(0x5a2c6c),
        (char *)NFS4D(0x5a2c7c),
        (char *)NFS4D(0x5a2c84),
        (char *)NFS4D(0x5a2c9d),
        (char *)NFS4D(0x5a2ca8),
        (char *)NFS4D(0x5a2cb8),
        (char *)NFS4D(0x5a2cca),
        (char *)NFS4D(0x5a2cd9),
        (char *)NFS4D(0x5a2ce8),
        (char *)NFS4D(0x5a2cf6),
        (char *)NFS4D(0x5a2d02),
        (char *)NFS4D(0x5a2d16),
        (char *)NFS4D(0x5a2d2f),
        (char *)NFS4D(0x5a2d3a),
        (char *)NFS4D(0x5a2d47),
        (char *)NFS4D(0x5a2d4f),
        (char *)NFS4D(0x5a2d61),
        (char *)NFS4D(0x5a2d73),
        (char *)NFS4D(0x5a2d81),
        (char *)NFS4D(0x5a2d91),
        (char *)NFS4D(0x5a2da1),
        (char *)NFS4D(0x5a2db0),
        (char *)NFS4D(0x5a2dc0),
        (char *)NFS4D(0x5a2dcb),
        (char *)NFS4D(0x5a2dd9),
        (char *)NFS4D(0x5a2de8),
        (char *)NFS4D(0x5a2df9),
        (char *)NFS4D(0x5a2e0b),
        (char *)NFS4D(0x5a2e1c),
        (char *)NFS4D(0x5a2e2e),
        (char *)NFS4D(0x5a2e3f),
        (char *)NFS4D(0x5a2e50),
        (char *)NFS4D(0x5a2e61),
        (char *)NFS4D(0x5a2e73),
        (char *)NFS4D(0x5a2e87),
        (char *)NFS4D(0x5a2e96),
        (char *)NFS4D(0x5a2ea2),
        (char *)NFS4D(0x5a2eac),
        (char *)NFS4D(0x5a2eb8),
        (char *)NFS4D(0x5a2ecc),
        (char *)NFS4D(0x5a2ede),
        (char *)NFS4D(0x5a2eeb),
        (char *)NFS4D(0x5a2ef8),
        (char *)NFS4D(0x5a2f05),
        (char *)NFS4D(0x5a2f12),
        (char *)NFS4D(0x5a2f1f),
        (char *)NFS4D(0x5a2f2c),
        (char *)NFS4D(0x5a2f39),
        (char *)NFS4D(0x5a2f46),
        (char *)NFS4D(0x5a2f53),
        (char *)NFS4D(0x5a2f62),
        (char *)NFS4D(0x5a2f71),
        (char *)NFS4D(0x5a2f80),
        (char *)NFS4D(0x5a2f8f),
        (char *)NFS4D(0x5a2f9e),
        (char *)NFS4D(0x5a2fad),
        (char *)NFS4D(0x5a2fbc),
        (char *)NFS4D(0x5a2fcb),
        (char *)NFS4D(0x5a2fda),
        (char *)NFS4D(0x5a2fea),
        (char *)NFS4D(0x5a2ffa),
        (char *)NFS4D(0x5a300a),
        (char *)NFS4D(0x5a301a),
        (char *)NFS4D(0x5a302a),
        (char *)NFS4D(0x5a303a),
        (char *)NFS4D(0x5a304a),
        (char *)NFS4D(0x5a305a),
        (char *)NFS4D(0x5a306a),
        (char *)NFS4D(0x5a307a),
        (char *)NFS4D(0x5a308b),
        (char *)NFS4D(0x5a309c),
        (char *)NFS4D(0x5a30ad),
        (char *)NFS4D(0x5a30be),
        (char *)NFS4D(0x5a30cf),
        (char *)NFS4D(0x5a30e0),
        (char *)NFS4D(0x5a30f1),
        (char *)NFS4D(0x5a3102),
        (char *)NFS4D(0x5a3113),
        (char *)NFS4D(0x5a3124),
        (char *)NFS4D(0x5a3135),
        (char *)NFS4D(0x5a3146),
        (char *)NFS4D(0x5a3157),
        (char *)NFS4D(0x5a3168),
        (char *)NFS4D(0x5a3178),
        (char *)NFS4D(0x5a3187),
        (char *)NFS4D(0x5a319b),
        (char *)NFS4D(0x5a31ad),
        (char *)NFS4D(0x5a31bd),
        (char *)NFS4D(0x5a31cd),
        (char *)NFS4D(0x5a31e1),
        (char *)NFS4D(0x5a31ec),
        (char *)NFS4D(0x5a31fd),
        (char *)NFS4D(0x5a320e),
        (char *)NFS4D(0x5a3220),
        (char *)NFS4D(0x5a3230),
        (char *)NFS4D(0x5a3242),
        (char *)NFS4D(0x5a3252),
        (char *)NFS4D(0x5a325d),
        (char *)NFS4D(0x5a326e),
        (char *)NFS4D(0x5a3282),
        (char *)NFS4D(0x5a3295),
        (char *)NFS4D(0x5a32a6),
        (char *)NFS4D(0x5a32b3),
        (char *)NFS4D(0x5a32bf),
        (char *)NFS4D(0x5a32cb),
        (char *)NFS4D(0x5a32da),
        (char *)NFS4D(0x5a32e9),
        (char *)NFS4D(0x5a32f3),
        (char *)NFS4D(0x5a32fd),
        (char *)NFS4D(0x5a3309),
        (char *)NFS4D(0x5a331b),
        (char *)NFS4D(0x5a3328),
        (char *)NFS4D(0x5a3335),
        (char *)NFS4D(0x5a333f),
        (char *)NFS4D(0x5a3349),
        (char *)NFS4D(0x5a3353),
        (char *)NFS4D(0x5a335d),
        (char *)NFS4D(0x5a3367),
        (char *)NFS4D(0x5a3371),
        (char *)NFS4D(0x5a337b),
        (char *)NFS4D(0x5a3385),
        (char *)NFS4D(0x5a3390),
        (char *)NFS4D(0x5a339b),
        (char *)NFS4D(0x5a33a6),
        (char *)NFS4D(0x5a33b1),
        (char *)NFS4D(0x5a33bc),
        (char *)NFS4D(0x5a33c7),
        (char *)NFS4D(0x5a33d2),
        (char *)NFS4D(0x5a33dd),
        (char *)NFS4D(0x5a33e8),
        (char *)NFS4D(0x5a33f3),
        (char *)NFS4D(0x5a33fe),
        (char *)NFS4D(0x5a3409),
        (char *)NFS4D(0x5a3414),
        (char *)NFS4D(0x5a341f),
        (char *)NFS4D(0x5a342a),
        (char *)NFS4D(0x5a3436),
        (char *)NFS4D(0x5a3443),
        (char *)NFS4D(0x5a3452),
        (char *)NFS4D(0x5a3464),
        (char *)NFS4D(0x5a3476),
        (char *)NFS4D(0x5a3487),
        (char *)NFS4D(0x5a3494),
        (char *)NFS4D(0x5a34a1),
        (char *)NFS4D(0x5a34b1),
        (char *)NFS4D(0x5a34c1),
        (char *)NFS4D(0x5a34d1),
        (char *)NFS4D(0x5a34e1),
        (char *)NFS4D(0x5a34f8),
        (char *)NFS4D(0x5a350c),
        (char *)NFS4D(0x5a3520),
        (char *)NFS4D(0x5a3534),
        (char *)NFS4D(0x5a3546),
        (char *)NFS4D(0x5a3557),
        (char *)NFS4D(0x5a356f),
        (char *)NFS4D(0x5a357d),
        (char *)NFS4D(0x5a358a),
        (char *)NFS4D(0x5a3598),
        (char *)NFS4D(0x5a35a7),
        (char *)NFS4D(0x5a35b2),
        (char *)NFS4D(0x5a35be),
        (char *)NFS4D(0x5a35cf),
        (char *)NFS4D(0x5a35db),
        (char *)NFS4D(0x5a35e5),
        (char *)NFS4D(0x5a35f3),
        (char *)NFS4D(0x5a3601),
        (char *)NFS4D(0x5a360f),
        (char *)NFS4D(0x5a361b),
        (char *)NFS4D(0x5a3627),
        (char *)NFS4D(0x5a3637),
        (char *)NFS4D(0x5a3645),
        (char *)NFS4D(0x5a3653),
        (char *)NFS4D(0x5a3663),
        (char *)NFS4D(0x5a3671),
        (char *)NFS4D(0x5a367f),
        (char *)NFS4D(0x5a3690),
        (char *)NFS4D(0x5a369f),
        (char *)NFS4D(0x5a36ac),
        (char *)NFS4D(0x5a36bb),
        (char *)NFS4D(0x5a36cb),
        (char *)NFS4D(0x5a36df),
        (char *)NFS4D(0x5a36e9),
        (char *)NFS4D(0x5a36f5),
        (char *)NFS4D(0x5a3701),
        (char *)NFS4D(0x5a370d),
        (char *)NFS4D(0x5a371b),
        (char *)NFS4D(0x5a372c),
        (char *)NFS4D(0x5a3744),
        (char *)NFS4D(0x5a375e),
        (char *)NFS4D(0x5a376a),
        (char *)NFS4D(0x5a3779),
        (char *)NFS4D(0x5a378c),
        (char *)NFS4D(0x5a379c),
        (char *)NFS4D(0x5a37af),
        (char *)NFS4D(0x5a37c4),
        (char *)NFS4D(0x5a37d5),
        (char *)NFS4D(0x5a37e6),
        (char *)NFS4D(0x5a37fa),
        (char *)NFS4D(0x5a3808),
        (char *)NFS4D(0x5a3816),
        (char *)NFS4D(0x5a3824),
        (char *)NFS4D(0x5a3832),
        (char *)NFS4D(0x5a3843),
        (char *)NFS4D(0x5a3850),
        (char *)NFS4D(0x5a385c),
        (char *)NFS4D(0x5a386e),
        (char *)NFS4D(0x5a387f),
        (char *)NFS4D(0x5a3893),
        (char *)NFS4D(0x5a38a2),
        (char *)NFS4D(0x5a38ba),
        (char *)NFS4D(0x5a38dc),
        (char *)NFS4D(0x5a38eb),
        (char *)NFS4D(0x5a38fa),
        (char *)NFS4D(0x5a3909),
        (char *)NFS4D(0x5a3918),
        (char *)NFS4D(0x5a3927),
        (char *)NFS4D(0x5a3936),
        (char *)NFS4D(0x5a3945),
        (char *)NFS4D(0x5a3954),
        (char *)NFS4D(0x5a3963),
        (char *)NFS4D(0x5a3972),
        (char *)NFS4D(0x5a3982),
        (char *)NFS4D(0x5a3992),
        (char *)NFS4D(0x5a39a2),
        (char *)NFS4D(0x5a39b7),
        (char *)NFS4D(0x5a39c9),
        (char *)NFS4D(0x5a39da),
        (char *)NFS4D(0x5a39ed),
        (char *)NFS4D(0x5a39fa),
        (char *)NFS4D(0x5a3a0b),
        (char *)NFS4D(0x5a3a18),
        (char *)NFS4D(0x5a3a2a),
        (char *)NFS4D(0x5a3a35),
        (char *)NFS4D(0x5a3a41),
        (char *)NFS4D(0x5a3a56),
        (char *)NFS4D(0x5a3a60),
        (char *)NFS4D(0x5a3a6a),
        (char *)NFS4D(0x5a3a7b),
        (char *)NFS4D(0x5a3a88),
        (char *)NFS4D(0x5a3a9b),
        (char *)NFS4D(0x5a3ab4),
        (char *)NFS4D(0x5a3ac5),
        (char *)NFS4D(0x5a3adc),
        (char *)NFS4D(0x5a3ae8),
        (char *)NFS4D(0x5a3af6),
        (char *)NFS4D(0x5a3b04),
        (char *)NFS4D(0x5a3b12),
        (char *)NFS4D(0x5a3b26),
        (char *)NFS4D(0x5a3b3a),
        (char *)NFS4D(0x5a3b4a),
        (char *)NFS4D(0x5a3b59),
        (char *)NFS4D(0x5a3b6b),
        (char *)NFS4D(0x5a3b7e),
        (char *)NFS4D(0x5a3b92),
        (char *)NFS4D(0x5a3ba0),
        (char *)NFS4D(0x5a3baf),
        (char *)NFS4D(0x5a3bc4),
        (char *)NFS4D(0x5a3bdc),
        (char *)NFS4D(0x5a3bf1),
        (char *)NFS4D(0x5a3c07),
        (char *)NFS4D(0x5a3c1d),
        (char *)NFS4D(0x5a3c33),
        (char *)NFS4D(0x5a3c49),
        (char *)NFS4D(0x5a3c5f),
        (char *)NFS4D(0x5a3c75),
        (char *)NFS4D(0x5a3c8b),
        (char *)NFS4D(0x5a3ca1),
        (char *)NFS4D(0x5a3cb3),
        (char *)NFS4D(0x5a3cc9),
        (char *)NFS4D(0x5a3cdf),
        (char *)NFS4D(0x5a3cf5),
        (char *)NFS4D(0x5a3d0e),
        (char *)NFS4D(0x5a3d27),
        (char *)NFS4D(0x5a3d40),
        (char *)NFS4D(0x5a3d59),
        (char *)NFS4D(0x5a3d71),
        (char *)NFS4D(0x5a3d8a),
        (char *)NFS4D(0x5a3d9f),
        (char *)NFS4D(0x5a3db6),
        (char *)NFS4D(0x5a3dcf),
        (char *)NFS4D(0x5a3de8),
        (char *)NFS4D(0x5a3e01),
        (char *)NFS4D(0x5a3e1a),
        (char *)NFS4D(0x5a3e33),
        (char *)NFS4D(0x5a3e4c),
        (char *)NFS4D(0x5a3e60),
        (char *)NFS4D(0x5a3e79),
        (char *)NFS4D(0x5a3e92),
        (char *)NFS4D(0x5a3eab),
        (char *)NFS4D(0x5a3ec4),
        (char *)NFS4D(0x5a3ed8),
        (char *)NFS4D(0x5a3ef1),
        (char *)NFS4D(0x5a3f0a),
        (char *)NFS4D(0x5a3f23),
        (char *)NFS4D(0x5a3f3c),
        (char *)NFS4D(0x5a3f52),
        (char *)NFS4D(0x5a3f67),
        (char *)NFS4D(0x5a3f79),
        (char *)NFS4D(0x5a3f8c),
        (char *)NFS4D(0x5a3fa2),
        (char *)NFS4D(0x5a3fb7),
        (char *)NFS4D(0x5a3fcd),
        (char *)NFS4D(0x5a3fe3),
        (char *)NFS4D(0x5a3ff9),
        (char *)NFS4D(0x5a400f),
        (char *)NFS4D(0x5a4024),
        (char *)NFS4D(0x5a4039),
        (char *)NFS4D(0x5a404a),
        (char *)NFS4D(0x5a405f),
        (char *)NFS4D(0x5a4074),
        (char *)NFS4D(0x5a4089),
        (char *)NFS4D(0x5a409e),
        (char *)NFS4D(0x5a40b3),
        (char *)NFS4D(0x5a40c8),
        (char *)NFS4D(0x5a40dd),
        (char *)NFS4D(0x5a40f2),
        (char *)NFS4D(0x5a4107),
        (char *)NFS4D(0x5a411a),
        (char *)NFS4D(0x5a412b),
        (char *)NFS4D(0x5a413f),
        (char *)NFS4D(0x5a4154),
        (char *)NFS4D(0x5a4169),
        (char *)NFS4D(0x5a417e),
        (char *)NFS4D(0x5a4193),
        (char *)NFS4D(0x5a41ac),
        (char *)NFS4D(0x5a41c1),
        (char *)NFS4D(0x5a41da),
        (char *)NFS4D(0x5a41f3),
        (char *)NFS4D(0x5a420c),
        (char *)NFS4D(0x5a4225),
        (char *)NFS4D(0x5a423e),
        (char *)NFS4D(0x5a4257),
        (char *)NFS4D(0x5a4270),
        (char *)NFS4D(0x5a4289),
        (char *)NFS4D(0x5a42a2),
        (char *)NFS4D(0x5a42bb),
        (char *)NFS4D(0x5a42d4),
        (char *)NFS4D(0x5a42eb),
        (char *)NFS4D(0x5a4304),
        (char *)NFS4D(0x5a4315),
        (char *)NFS4D(0x5a432a),
        (char *)NFS4D(0x5a4342),
        (char *)NFS4D(0x5a435b),
        (char *)NFS4D(0x5a4374),
        (char *)NFS4D(0x5a438d),
        (char *)NFS4D(0x5a43a6),
        (char *)NFS4D(0x5a43be),
        (char *)NFS4D(0x5a43d5),
        (char *)NFS4D(0x5a43ed),
        (char *)NFS4D(0x5a4405),
        (char *)NFS4D(0x5a441d),
        (char *)NFS4D(0x5a4435),
        (char *)NFS4D(0x5a444d),
        (char *)NFS4D(0x5a4462),
        (char *)NFS4D(0x5a447a),
        (char *)NFS4D(0x5a4490),
        (char *)NFS4D(0x5a44a8),
        (char *)NFS4D(0x5a44c0),
        (char *)NFS4D(0x5a44d7),
        (char *)NFS4D(0x5a44f0),
        (char *)NFS4D(0x5a4509),
        (char *)NFS4D(0x5a451e),
        (char *)NFS4D(0x5a4535),
        (char *)NFS4D(0x5a454e),
        (char *)NFS4D(0x5a4564),
        (char *)NFS4D(0x5a4579),
        (char *)NFS4D(0x5a4590),
        (char *)NFS4D(0x5a45a9),
        (char *)NFS4D(0x5a45be),
        (char *)NFS4D(0x5a45d6),
        (char *)NFS4D(0x5a45ed),
        (char *)NFS4D(0x5a4605),
        (char *)NFS4D(0x5a461d),
        (char *)NFS4D(0x5a4631),
        (char *)NFS4D(0x5a4645),
        (char *)NFS4D(0x5a465c),
        (char *)NFS4D(0x5a4674),
        (char *)NFS4D(0x5a468b),
        (char *)NFS4D(0x5a469f),
        (char *)NFS4D(0x5a46b5),
        (char *)NFS4D(0x5a46cd),
        (char *)NFS4D(0x5a46e5),
        (char *)NFS4D(0x5a46fd),
        (char *)NFS4D(0x5a4715),
        (char *)NFS4D(0x5a472a),
        (char *)NFS4D(0x5a473e),
        (char *)NFS4D(0x5a4754),
        (char *)NFS4D(0x5a476c),
        (char *)NFS4D(0x5a4784),
        (char *)NFS4D(0x5a479c),
        (char *)NFS4D(0x5a47b3),
        (char *)NFS4D(0x5a47ca),
        (char *)NFS4D(0x5a47e1),
        (char *)NFS4D(0x5a47f8),
        (char *)NFS4D(0x5a4810),
        (char *)NFS4D(0x5a4825),
        (char *)NFS4D(0x5a483c),
        (char *)NFS4D(0x5a4854),
        (char *)NFS4D(0x5a486c),
        (char *)NFS4D(0x5a4884),
        (char *)NFS4D(0x5a489c),
        (char *)NFS4D(0x5a48b4),
        (char *)NFS4D(0x5a48cb),
        (char *)NFS4D(0x5a48e3),
        (char *)NFS4D(0x5a48fa),
        (char *)NFS4D(0x5a4912),
        (char *)NFS4D(0x5a492a),
        (char *)NFS4D(0x5a4942),
        (char *)NFS4D(0x5a495a),
        (char *)NFS4D(0x5a496e),
        (char *)NFS4D(0x5a4984),
        (char *)NFS4D(0x5a499c),
        (char *)NFS4D(0x5a49b4),
        (char *)NFS4D(0x5a49cc),
        (char *)NFS4D(0x5a49e4),
        (char *)NFS4D(0x5a49f8),
        (char *)NFS4D(0x5a4a0e),
        (char *)NFS4D(0x5a4a26),
        (char *)NFS4D(0x5a4a3e),
        (char *)NFS4D(0x5a4a51),
        (char *)NFS4D(0x5a4a69),
        (char *)NFS4D(0x5a4a81),
        (char *)NFS4D(0x5a4a99),
        (char *)NFS4D(0x5a4ab1),
        (char *)NFS4D(0x5a4ac9),
        (char *)NFS4D(0x5a4ae1),
        (char *)NFS4D(0x5a4af5),
        (char *)NFS4D(0x5a4b0b),
        (char *)NFS4D(0x5a4b23),
        (char *)NFS4D(0x5a4b3b),
        (char *)NFS4D(0x5a4b4e),
        (char *)NFS4D(0x5a4b66),
        (char *)NFS4D(0x5a4b7e),
        (char *)NFS4D(0x5a4b96),
        (char *)NFS4D(0x5a4bac),
        (char *)NFS4D(0x5a4bc2),
        (char *)NFS4D(0x5a4bd4),
        (char *)NFS4D(0x5a4be8),
        (char *)NFS4D(0x5a4bfe),
        (char *)NFS4D(0x5a4c14),
        (char *)NFS4D(0x5a4c2a),
        (char *)NFS4D(0x5a4c3b),
        (char *)NFS4D(0x5a4c51),
        (char *)NFS4D(0x5a4c67),
        (char *)NFS4D(0x5a4c7d),
        (char *)NFS4D(0x5a4c93),
        (char *)NFS4D(0x5a4cab),
        (char *)NFS4D(0x5a4cc3),
        (char *)NFS4D(0x5a4cdb),
        (char *)NFS4D(0x5a4cf3),
        (char *)NFS4D(0x5a4d0b),
        (char *)NFS4D(0x5a4d23),
        (char *)NFS4D(0x5a4d3b),
        (char *)NFS4D(0x5a4d53),
        (char *)NFS4D(0x5a4d67),
        (char *)NFS4D(0x5a4d7e),
        (char *)NFS4D(0x5a4d95),
        (char *)NFS4D(0x5a4dad),
        (char *)NFS4D(0x5a4dc2),
        (char *)NFS4D(0x5a4dd6),
        (char *)NFS4D(0x5a4dee),
        (char *)NFS4D(0x5a4e01),
        (char *)NFS4D(0x5a4e14),
        (char *)NFS4D(0x5a4e27),
        (char *)NFS4D(0x5a4e3a),
        (char *)NFS4D(0x5a4e4d),
        (char *)NFS4D(0x5a4e65),
        (char *)NFS4D(0x5a4e7d),
        (char *)NFS4D(0x5a4e90),
        (char *)NFS4D(0x5a4ea3),
        (char *)NFS4D(0x5a4ebb),
        (char *)NFS4D(0x5a4ed3),
        (char *)NFS4D(0x5a4ee7),
        (char *)NFS4D(0x5a4efc),
        (char *)NFS4D(0x5a4f11),
        (char *)NFS4D(0x5a4f23),
        (char *)NFS4D(0x5a4f38),
        (char *)NFS4D(0x5a4f4d),
        (char *)NFS4D(0x5a4f62),
        (char *)NFS4D(0x5a4f77),
        (char *)NFS4D(0x5a4f8c),
        (char *)NFS4D(0x5a4f9d),
        (char *)NFS4D(0x5a4fb1),
        (char *)NFS4D(0x5a4fc6),
        (char *)NFS4D(0x5a4fdb),
        (char *)NFS4D(0x5a4fee),
        (char *)NFS4D(0x5a5002),
        (char *)NFS4D(0x5a501b),
        (char *)NFS4D(0x5a5030),
        (char *)NFS4D(0x5a5049),
        (char *)NFS4D(0x5a5062),
        (char *)NFS4D(0x5a507b),
        (char *)NFS4D(0x5a5094),
        (char *)NFS4D(0x5a50ad),
        (char *)NFS4D(0x5a50c6),
        (char *)NFS4D(0x5a50df),
        (char *)NFS4D(0x5a50f7),
        (char *)NFS4D(0x5a5110),
        (char *)NFS4D(0x5a5129),
        (char *)NFS4D(0x5a5142),
        (char *)NFS4D(0x5a5157),
        (char *)NFS4D(0x5a516f),
        (char *)NFS4D(0x5a5188),
        (char *)NFS4D(0x5a51a1),
        (char *)NFS4D(0x5a51ba),
        (char *)NFS4D(0x5a51d3),
        (char *)NFS4D(0x5a51ec),
        (char *)NFS4D(0x5a5203),
        (char *)NFS4D(0x5a521c),
        (char *)NFS4D(0x5a5234),
        (char *)NFS4D(0x5a524d),
        (char *)NFS4D(0x5a5266),
        (char *)NFS4D(0x5a527f),
        (char *)NFS4D(0x5a5294),
        (char *)NFS4D(0x5a52ac),
        (char *)NFS4D(0x5a52c5),
        (char *)NFS4D(0x5a52de),
        (char *)NFS4D(0x5a52f4),
        (char *)NFS4D(0x5a5309),
        (char *)NFS4D(0x5a531f),
        (char *)NFS4D(0x5a5335),
        (char *)NFS4D(0x5a534b),
        (char *)NFS4D(0x5a5361),
        (char *)NFS4D(0x5a5377),
        (char *)NFS4D(0x5a538d),
        (char *)NFS4D(0x5a53a3),
        (char *)NFS4D(0x5a53b9),
        (char *)NFS4D(0x5a53cf),
        (char *)NFS4D(0x5a53e5),
        (char *)NFS4D(0x5a53fb),
        (char *)NFS4D(0x5a5411),
        (char *)NFS4D(0x5a5427),
        (char *)NFS4D(0x5a543d),
        (char *)NFS4D(0x5a5452),
        (char *)NFS4D(0x5a5468),
        (char *)NFS4D(0x5a547a),
        (char *)NFS4D(0x5a548f),
        (char *)NFS4D(0x5a54a5),
        (char *)NFS4D(0x5a54ba),
        (char *)NFS4D(0x5a54cf),
        (char *)NFS4D(0x5a54e4),
        (char *)NFS4D(0x5a54f9),
        (char *)NFS4D(0x5a550b),
        (char *)NFS4D(0x5a5520),
        (char *)NFS4D(0x5a5535),
        (char *)NFS4D(0x5a554a),
        (char *)NFS4D(0x5a555f),
        (char *)NFS4D(0x5a5570),
        (char *)NFS4D(0x5a5584),
        (char *)NFS4D(0x5a5599),
        (char *)NFS4D(0x5a55ae),
        (char *)NFS4D(0x5a55c1),
        (char *)NFS4D(0x5a55d5),
        (char *)NFS4D(0x5a55ee),
        (char *)NFS4D(0x5a5603),
        (char *)NFS4D(0x5a561c),
        (char *)NFS4D(0x5a5632),
        (char *)NFS4D(0x5a564b),
        (char *)NFS4D(0x5a5664),
        (char *)NFS4D(0x5a567d),
        (char *)NFS4D(0x5a5696),
        (char *)NFS4D(0x5a56af),
        (char *)NFS4D(0x5a56c8),
        (char *)NFS4D(0x5a56e1),
        (char *)NFS4D(0x5a56fa),
        (char *)NFS4D(0x5a5711),
        (char *)NFS4D(0x5a5726),
        (char *)NFS4D(0x5a573e),
        (char *)NFS4D(0x5a5757),
        (char *)NFS4D(0x5a5770),
        (char *)NFS4D(0x5a5789),
        (char *)NFS4D(0x5a57a2),
        (char *)NFS4D(0x5a57b6),
        (char *)NFS4D(0x5a57ca),
        (char *)NFS4D(0x5a57de),
        (char *)NFS4D(0x5a57f2),
        (char *)NFS4D(0x5a5804),
        (char *)NFS4D(0x5a5818),
        (char *)NFS4D(0x5a582e),
        (char *)NFS4D(0x5a5844),
        (char *)NFS4D(0x5a585a),
        (char *)NFS4D(0x5a5870),
        (char *)NFS4D(0x5a5886),
        (char *)NFS4D(0x5a589c),
        (char *)NFS4D(0x5a58b2),
        (char *)NFS4D(0x5a58c8),
        (char *)NFS4D(0x5a58de),
        (char *)NFS4D(0x5a58f4),
        (char *)NFS4D(0x5a590a),
        (char *)NFS4D(0x5a591c),
        (char *)NFS4D(0x5a5930),
        (char *)NFS4D(0x5a5942),
        (char *)NFS4D(0x5a5957),
        (char *)NFS4D(0x5a596d),
        (char *)NFS4D(0x5a5980),
        (char *)NFS4D(0x5a5999),
        (char *)NFS4D(0x5a59b2),
        (char *)NFS4D(0x5a59cb),
        (char *)NFS4D(0x5a59e4),
        (char *)NFS4D(0x5a59fd),
        (char *)NFS4D(0x5a5a16),
        (char *)NFS4D(0x5a5a2b),
        (char *)NFS4D(0x5a5a42),
        (char *)NFS4D(0x5a5a5b),
        (char *)NFS4D(0x5a5a70),
        (char *)NFS4D(0x5a5a87),
        (char *)NFS4D(0x5a5a9c),
        (char *)NFS4D(0x5a5ab3),
        (char *)NFS4D(0x5a5ac8),
        (char *)NFS4D(0x5a5adf),
        (char *)NFS4D(0x5a5af4),
        (char *)NFS4D(0x5a5b0b),
        (char *)NFS4D(0x5a5b21),
        (char *)NFS4D(0x5a5b34),
        (char *)NFS4D(0x5a5b49),
        (char *)NFS4D(0x5a5b62),
        (char *)NFS4D(0x5a5b7b),
        (char *)NFS4D(0x5a5b94),
        (char *)NFS4D(0x5a5bad),
        (char *)NFS4D(0x5a5bc6),
        (char *)NFS4D(0x5a5bdf),
        (char *)NFS4D(0x5a5bf8),
        (char *)NFS4D(0x5a5c11),
        (char *)NFS4D(0x5a5c2a),
        (char *)NFS4D(0x5a5c43),
        (char *)NFS4D(0x5a5c5c),
        (char *)NFS4D(0x5a5c75),
        (char *)NFS4D(0x5a5c8d),
        (char *)NFS4D(0x5a5ca6),
        (char *)NFS4D(0x5a5cbf),
        (char *)NFS4D(0x5a5cd8),
        (char *)NFS4D(0x5a5ced),
        (char *)NFS4D(0x5a5d04),
        (char *)NFS4D(0x5a5d19),
        (char *)NFS4D(0x5a5d31),
        (char *)NFS4D(0x5a5d4a),
        (char *)NFS4D(0x5a5d5e),
        (char *)NFS4D(0x5a5d72),
        (char *)NFS4D(0x5a5d86),
        (char *)NFS4D(0x5a5d9a),
        (char *)NFS4D(0x5a5da9),
        (char *)NFS4D(0x5a5dbd),
        (char *)NFS4D(0x5a5dd1),
        (char *)NFS4D(0x5a5de5),
        (char *)NFS4D(0x5a5df9),
        (char *)NFS4D(0x5a5e0d),
        (char *)NFS4D(0x5a5e21),
        (char *)NFS4D(0x5a5e35),
        (char *)NFS4D(0x5a5e49),
        (char *)NFS4D(0x5a5e5d),
        (char *)NFS4D(0x5a5e71),
        (char *)NFS4D(0x5a5e85),
        (char *)NFS4D(0x5a5e99),
        (char *)NFS4D(0x5a5ea9),
        (char *)NFS4D(0x5a5ebb),
        (char *)NFS4D(0x5a5ecb),
        (char *)NFS4D(0x5a5ede),
        (char *)NFS4D(0x5a5ef2),
        (char *)NFS4D(0x5a5f06),
        (char *)NFS4D(0x5a5f1e),
        (char *)NFS4D(0x5a5f35),
        (char *)NFS4D(0x5a5f49),
        (char *)NFS4D(0x5a5f5f),
        (char *)NFS4D(0x5a5f77),
        (char *)NFS4D(0x5a5f8f),
        (char *)NFS4D(0x5a5fa4),
        (char *)NFS4D(0x5a5fb9),
        (char *)NFS4D(0x5a5fce),
        (char *)NFS4D(0x5a5fe6),
        (char *)NFS4D(0x5a5ffe),
        (char *)NFS4D(0x5a6016),
        (char *)NFS4D(0x5a602d),
        (char *)NFS4D(0x5a6044),
        (char *)NFS4D(0x5a6058),
        (char *)NFS4D(0x5a606e),
        (char *)NFS4D(0x5a6086),
        (char *)NFS4D(0x5a609e),
        (char *)NFS4D(0x5a60b6),
        (char *)NFS4D(0x5a60ce),
        (char *)NFS4D(0x5a60e4),
        (char *)NFS4D(0x5a60fc),
        (char *)NFS4D(0x5a6114),
        (char *)NFS4D(0x5a612a),
        (char *)NFS4D(0x5a613f),
        (char *)NFS4D(0x5a6153),
        (char *)NFS4D(0x5a616a),
        (char *)NFS4D(0x5a6180),
        (char *)NFS4D(0x5a6195),
        (char *)NFS4D(0x5a61aa),
        (char *)NFS4D(0x5a61be),
        (char *)NFS4D(0x5a61d1),
        (char *)NFS4D(0x5a61e6),
        (char *)NFS4D(0x5a61fa),
        (char *)NFS4D(0x5a620d),
        (char *)NFS4D(0x5a6224),
        (char *)NFS4D(0x5a623a),
        (char *)NFS4D(0x5a624f),
        (char *)NFS4D(0x5a6266),
        (char *)NFS4D(0x5a627c),
        (char *)NFS4D(0x5a6291),
        (char *)NFS4D(0x5a62aa),
        (char *)NFS4D(0x5a62bf),
        (char *)NFS4D(0x5a62d2),
        (char *)NFS4D(0x5a62eb),
        (char *)NFS4D(0x5a6304),
        (char *)NFS4D(0x5a631d),
        (char *)NFS4D(0x5a6336),
        (char *)NFS4D(0x5a634b),
        (char *)NFS4D(0x5a6363),
        (char *)NFS4D(0x5a637c),
        (char *)NFS4D(0x5a6395),
        (char *)NFS4D(0x5a63ae),
        (char *)NFS4D(0x5a63c7),
        (char *)NFS4D(0x5a63dc),
        (char *)NFS4D(0x5a63f3),
        (char *)NFS4D(0x5a640c),
        (char *)NFS4D(0x5a6425),
        (char *)NFS4D(0x5a643e),
        (char *)NFS4D(0x5a6457),
        (char *)NFS4D(0x5a6470),
        (char *)NFS4D(0x5a6485),
        (char *)NFS4D(0x5a649c),
        (char *)NFS4D(0x5a64b5),
        (char *)NFS4D(0x5a64ce),
        (char *)NFS4D(0x5a64e7),
        (char *)NFS4D(0x5a6500),
        (char *)NFS4D(0x5a6519),
        (char *)NFS4D(0x5a6532),
        (char *)NFS4D(0x5a654b),
        (char *)NFS4D(0x5a6560),
        (char *)NFS4D(0x5a6576),
        (char *)NFS4D(0x5a658f),
        (char *)NFS4D(0x5a65a8),
        (char *)NFS4D(0x5a65c1),
        (char *)NFS4D(0x5a65da),
        (char *)NFS4D(0x5a65f3),
        (char *)NFS4D(0x5a660c),
        (char *)NFS4D(0x5a6621),
        (char *)NFS4D(0x5a663a),
        (char *)NFS4D(0x5a6653),
        (char *)NFS4D(0x5a666c),
        (char *)NFS4D(0x5a6685),
        (char *)NFS4D(0x5a669e),
        (char *)NFS4D(0x5a66b3),
        (char *)NFS4D(0x5a66cc),
        (char *)NFS4D(0x5a66e5),
        (char *)NFS4D(0x5a66fe),
        (char *)NFS4D(0x5a6717),
        (char *)NFS4D(0x5a6730),
        (char *)NFS4D(0x5a6749),
        (char *)NFS4D(0x5a6762),
        (char *)NFS4D(0x5a677b),
        (char *)NFS4D(0x5a6794),
        (char *)NFS4D(0x5a67ad),
        (char *)NFS4D(0x5a67c6),
        (char *)NFS4D(0x5a67df),
        (char *)NFS4D(0x5a67f8),
        (char *)NFS4D(0x5a6811),
        (char *)NFS4D(0x5a682a),
        (char *)NFS4D(0x5a6843),
        (char *)NFS4D(0x5a6858),
        (char *)NFS4D(0x5a6871),
        (char *)NFS4D(0x5a688a),
        (char *)NFS4D(0x5a68a3),
        (char *)NFS4D(0x5a68ba),
        (char *)NFS4D(0x5a68d2),
        (char *)NFS4D(0x5a68eb),
        (char *)NFS4D(0x5a6901),
        (char *)NFS4D(0x5a6916),
        (char *)NFS4D(0x5a692f),
        (char *)NFS4D(0x5a6944),
        (char *)NFS4D(0x5a695a),
        (char *)NFS4D(0x5a6973),
        (char *)NFS4D(0x5a698c),
        (char *)NFS4D(0x5a69a1),
        (char *)NFS4D(0x5a69b7),
        (char *)NFS4D(0x5a69d0),
        (char *)NFS4D(0x5a69e4),
        (char *)NFS4D(0x5a69f9),
        (char *)NFS4D(0x5a6a0f),
        (char *)NFS4D(0x5a6a24),
        (char *)NFS4D(0x5a6a3b),
        (char *)NFS4D(0x5a6a54),
        (char *)NFS4D(0x5a6a69),
        (char *)NFS4D(0x5a6a81),
        (char *)NFS4D(0x5a6a9a),
        (char *)NFS4D(0x5a6ab3),
        (char *)NFS4D(0x5a6acc),
        (char *)NFS4D(0x5a6ae5),
        (char *)NFS4D(0x5a6afe),
        (char *)NFS4D(0x5a6b13),
        (char *)NFS4D(0x5a6b2b),
        (char *)NFS4D(0x5a6b44),
        (char *)NFS4D(0x5a6b5d),
        (char *)NFS4D(0x5a6b76),
        (char *)NFS4D(0x5a6b8c),
        (char *)NFS4D(0x5a6ba5),
        (char *)NFS4D(0x5a6bbd),
        (char *)NFS4D(0x5a6bd6),
        (char *)NFS4D(0x5a6bef),
        (char *)NFS4D(0x5a6c04),
        (char *)NFS4D(0x5a6c1c),
        (char *)NFS4D(0x5a6c35),
        (char *)NFS4D(0x5a6c4d),
        (char *)NFS4D(0x5a6c61),
        (char *)NFS4D(0x5a6c78),
        (char *)NFS4D(0x5a6c90),
        (char *)NFS4D(0x5a6ca8),
        (char *)NFS4D(0x5a6cc0),
        (char *)NFS4D(0x5a6cd4),
        (char *)NFS4D(0x5a6ceb),
        (char *)NFS4D(0x5a6d03),
        (char *)NFS4D(0x5a6d1b),
        (char *)NFS4D(0x5a6d2f),
        (char *)NFS4D(0x5a6d43),
        (char *)NFS4D(0x5a6d5b),
        (char *)NFS4D(0x5a6d6f),
        (char *)NFS4D(0x5a6d86),
        (char *)NFS4D(0x5a6d9e),
        (char *)NFS4D(0x5a6db6),
        (char *)NFS4D(0x5a6dcb),
        (char *)NFS4D(0x5a6de2),
        (char *)NFS4D(0x5a6dfb),
        (char *)NFS4D(0x5a6e11),
        (char *)NFS4D(0x5a6e27),
        (char *)NFS4D(0x5a6e3d),
        (char *)NFS4D(0x5a6e56),
        (char *)NFS4D(0x5a6e6f),
        (char *)NFS4D(0x5a6e88),
        (char *)NFS4D(0x5a6ea0),
        (char *)NFS4D(0x5a6eb8),
        (char *)NFS4D(0x5a6ecd),
        (char *)NFS4D(0x5a6edf),
        (char *)NFS4D(0x5a6ef0),
        (char *)NFS4D(0x5a6f02),
        (char *)NFS4D(0x5a6f13),
        (char *)NFS4D(0x5a6f25),
        (char *)NFS4D(0x5a6f36),
        (char *)NFS4D(0x5a6f4b),
        (char *)NFS4D(0x5a6f63),
        (char *)NFS4D(0x5a6f7c),
        (char *)NFS4D(0x5a6f8e),
        (char *)NFS4D(0x5a6fa2),
        (char *)NFS4D(0x5a6fb8),
        (char *)NFS4D(0x5a6fce),
        (char *)NFS4D(0x5a6fe4),
        (char *)NFS4D(0x5a6ffa),
        (char *)NFS4D(0x5a700e),
        (char *)NFS4D(0x5a7024),
        (char *)NFS4D(0x5a703a),
        (char *)NFS4D(0x5a704c),
        (char *)NFS4D(0x5a7061),
        (char *)NFS4D(0x5a7077),
        (char *)NFS4D(0x5a708b),
        (char *)NFS4D(0x5a70a2),
        (char *)NFS4D(0x5a70ba),
        (char *)NFS4D(0x5a70d2),
        (char *)NFS4D(0x5a70ea),
        (char *)NFS4D(0x5a7102),
        (char *)NFS4D(0x5a711a),
        (char *)NFS4D(0x5a712f),
        (char *)NFS4D(0x5a7147),
        (char *)NFS4D(0x5a715b),
        (char *)NFS4D(0x5a7171),
        (char *)NFS4D(0x5a7189),
        (char *)NFS4D(0x5a719b),
        (char *)NFS4D(0x5a71ad),
        (char *)NFS4D(0x5a71c5),
        (char *)NFS4D(0x5a71dd),
        (char *)NFS4D(0x5a71f5),
        (char *)NFS4D(0x5a720d),
        (char *)NFS4D(0x5a7225),
        (char *)NFS4D(0x5a723d),
        (char *)NFS4D(0x5a7255),
        (char *)NFS4D(0x5a726d),
        (char *)NFS4D(0x5a7285),
        (char *)NFS4D(0x5a729d),
        (char *)NFS4D(0x5a72b1),
        (char *)NFS4D(0x5a72c8),
        (char *)NFS4D(0x5a72e0),
        (char *)NFS4D(0x5a72f7),
        (char *)NFS4D(0x5a730b),
        (char *)NFS4D(0x5a7324),
        (char *)NFS4D(0x5a733d),
        (char *)NFS4D(0x5a7352),
        (char *)NFS4D(0x5a736b),
        (char *)NFS4D(0x5a7384),
        (char *)NFS4D(0x5a739d),
        (char *)NFS4D(0x5a73b6),
        (char *)NFS4D(0x5a73cf),
        (char *)NFS4D(0x5a73e4),
        (char *)NFS4D(0x5a73fc),
        (char *)NFS4D(0x5a7415),
        (char *)NFS4D(0x5a742d),
        (char *)NFS4D(0x5a7445),
        (char *)NFS4D(0x5a745d),
        (char *)NFS4D(0x5a7475),
        (char *)NFS4D(0x5a748c),
        (char *)NFS4D(0x5a74a4),
        (char *)NFS4D(0x5a74bc),
        (char *)NFS4D(0x5a74d4),
        (char *)NFS4D(0x5a74ec),
        (char *)NFS4D(0x5a7504),
        (char *)NFS4D(0x5a751c),
        (char *)NFS4D(0x5a7534),
        (char *)NFS4D(0x5a754c),
        (char *)NFS4D(0x5a7560),
        (char *)NFS4D(0x5a7574),
        (char *)NFS4D(0x5a758c),
        (char *)NFS4D(0x5a75a4),
        (char *)NFS4D(0x5a75b8),
        (char *)NFS4D(0x5a75ce),
        (char *)NFS4D(0x5a75e2),
        (char *)NFS4D(0x5a75f9),
        (char *)NFS4D(0x5a7611),
        (char *)NFS4D(0x5a762a),
        (char *)NFS4D(0x5a763c),
        (char *)NFS4D(0x5a764d),
        (char *)NFS4D(0x5a765e),
        (char *)NFS4D(0x5a766f),
        (char *)NFS4D(0x5a7680),
        (char *)NFS4D(0x5a7691),
        (char *)NFS4D(0x5a76a2),
        (char *)NFS4D(0x5a76b7),
        (char *)NFS4D(0x5a76d0),
        (char *)NFS4D(0x5a76e9),
        (char *)NFS4D(0x5a7702),
        (char *)NFS4D(0x5a7714),
        (char *)NFS4D(0x5a7725),
        (char *)NFS4D(0x5a7736),
        (char *)NFS4D(0x5a7747),
        (char *)NFS4D(0x5a7758),
        (char *)NFS4D(0x5a7769),
        (char *)NFS4D(0x5a777a),
        (char *)NFS4D(0x5a7790),
        (char *)NFS4D(0x5a77a2),
        (char *)NFS4D(0x5a77b3),
        (char *)NFS4D(0x5a77c4),
        (char *)NFS4D(0x5a77d5),
        (char *)NFS4D(0x5a77e6),
        (char *)NFS4D(0x5a77f7),
        (char *)NFS4D(0x5a7808),
        (char *)NFS4D(0x5a781d),
        (char *)NFS4D(0x5a7836),
        (char *)NFS4D(0x5a7847),
        (char *)NFS4D(0x5a7858),
        (char *)NFS4D(0x5a7869),
        (char *)NFS4D(0x5a787a),
        (char *)NFS4D(0x5a788b),
        (char *)NFS4D(0x5a789c),
        (char *)NFS4D(0x5a78ad),
        (char *)NFS4D(0x5a78be),
        (char *)NFS4D(0x5a78cf),
        (char *)NFS4D(0x5a78e0),
        (char *)NFS4D(0x5a78f1),
        (char *)NFS4D(0x5a7902),
        (char *)NFS4D(0x5a7913),
        (char *)NFS4D(0x5a7924),
        (char *)NFS4D(0x5a7935),
        (char *)NFS4D(0x5a7946),
        (char *)NFS4D(0x5a7957),
        (char *)NFS4D(0x5a7968),
        (char *)NFS4D(0x5a7979),
        (char *)NFS4D(0x5a798a),
        (char *)NFS4D(0x5a799b),
        (char *)NFS4D(0x5a79ac),
        (char *)NFS4D(0x5a79bd),
        (char *)NFS4D(0x5a79ce),
        (char *)NFS4D(0x5a79df),
        (char *)NFS4D(0x5a79f0),
        (char *)NFS4D(0x5a7a01),
        (char *)NFS4D(0x5a7a12),
        (char *)NFS4D(0x5a7a23),
        (char *)NFS4D(0x5a7a34),
        (char *)NFS4D(0x5a7a45),
        (char *)NFS4D(0x5a7a56),
        (char *)NFS4D(0x5a7a67),
        (char *)NFS4D(0x5a7a78),
        (char *)NFS4D(0x5a7a89),
        (char *)NFS4D(0x5a7a9a),
        (char *)NFS4D(0x5a7aab),
        (char *)NFS4D(0x5a7abc),
        (char *)NFS4D(0x5a7acd),
        (char *)NFS4D(0x5a7ade),
        (char *)NFS4D(0x5a7aef),
        (char *)NFS4D(0x5a7b04),
        (char *)NFS4D(0x5a7b1d),
        (char *)NFS4D(0x5a7b2e),
        (char *)NFS4D(0x5a7b3f),
        (char *)NFS4D(0x5a7b50),
        (char *)NFS4D(0x5a7b61),
        (char *)NFS4D(0x5a7b72),
        (char *)NFS4D(0x5a7b83),
        (char *)NFS4D(0x5a7b94),
        (char *)NFS4D(0x5a7ba5),
        (char *)NFS4D(0x5a7bba),
        (char *)NFS4D(0x5a7bd3),
        (char *)NFS4D(0x5a7be4),
        (char *)NFS4D(0x5a7bf5),
        (char *)NFS4D(0x5a7c06),
        (char *)NFS4D(0x5a7c17),
        (char *)NFS4D(0x5a7c28),
        (char *)NFS4D(0x5a7c39),
        (char *)NFS4D(0x5a7c4a),
        (char *)NFS4D(0x5a7c5b),
        (char *)NFS4D(0x5a7c70),
        (char *)NFS4D(0x5a7c89),
        (char *)NFS4D(0x5a7c9a),
        (char *)NFS4D(0x5a7cab),
        (char *)NFS4D(0x5a7cbc),
        (char *)NFS4D(0x5a7ccd),
        (char *)NFS4D(0x5a7cde),
        (char *)NFS4D(0x5a7cef),
        (char *)NFS4D(0x5a7d00),
        (char *)NFS4D(0x5a7d11),
        (char *)NFS4D(0x5a7d26),
        (char *)NFS4D(0x5a7d3f),
        (char *)NFS4D(0x5a7d50),
        (char *)NFS4D(0x5a7d61),
        (char *)NFS4D(0x5a7d72),
        (char *)NFS4D(0x5a7d83),
        (char *)NFS4D(0x5a7d94),
        (char *)NFS4D(0x5a7da5),
        (char *)NFS4D(0x5a7db6),
        (char *)NFS4D(0x5a7dc7),
        (char *)NFS4D(0x5a7ddc),
        (char *)NFS4D(0x5a7df3),
        (char *)NFS4D(0x5a7e0a),
        (char *)NFS4D(0x5a7e1e),
        (char *)NFS4D(0x5a7e35),
        (char *)NFS4D(0x5a7e4d),
        (char *)NFS4D(0x5a7e64),
        (char *)NFS4D(0x5a7e7b),
        (char *)NFS4D(0x5a7e92),
        (char *)NFS4D(0x5a7ea9),
        (char *)NFS4D(0x5a7ec2),
        (char *)NFS4D(0x5a7edb),
        (char *)NFS4D(0x5a7ef4),
        (char *)NFS4D(0x5a7f09),
        (char *)NFS4D(0x5a7f21),
        (char *)NFS4D(0x5a7f3a),
        (char *)NFS4D(0x5a7f47),
        (char *)NFS4D(0x5a7f58),
        (char *)NFS4D(0x5a7f68),
        (char *)NFS4D(0x5a7f78),
        (char *)NFS4D(0x5a7f85),
        (char *)NFS4D(0x5a7f91),
        (char *)NFS4D(0x5a7f9e),
        (char *)NFS4D(0x5a7fa7),
        (char *)NFS4D(0x5a7fb1),
        (char *)NFS4D(0x5a7fc2),
        (char *)NFS4D(0x5a7fcc),
        (char *)NFS4D(0x5a7fd6),
        (char *)NFS4D(0x5a7fe8),
        (char *)NFS4D(0x5a7ff1),
        (char *)NFS4D(0x5a7ffa),
        (char *)NFS4D(0x5a8004),
        (char *)NFS4D(0x5a800e),
        (char *)NFS4D(0x5a8017),
        (char *)NFS4D(0x5a8021),
        (char *)NFS4D(0x5a802a),
        (char *)NFS4D(0x5a8033),
        (char *)NFS4D(0x5a803d),
        (char *)NFS4D(0x5a8047),
        (char *)NFS4D(0x5a8051),
        (char *)NFS4D(0x5a805b),
        (char *)NFS4D(0x5a8065),
        (char *)NFS4D(0x5a806f),
        (char *)NFS4D(0x5a8079),
        (char *)NFS4D(0x5a8083),
        (char *)NFS4D(0x5a808e),
        (char *)NFS4D(0x5a8099),
        (char *)NFS4D(0x5a80a4),
        (char *)NFS4D(0x5a80ad),
        (char *)NFS4D(0x5a80b7),
        (char *)NFS4D(0x5a80c1),
        (char *)NFS4D(0x5a80cb),
        (char *)NFS4D(0x5a80d5),
        (char *)NFS4D(0x5a80df),
        (char *)NFS4D(0x5a80e9),
        (char *)NFS4D(0x5a80f3),
        (char *)NFS4D(0x5a80fd),
        (char *)NFS4D(0x5a8107),
        (char *)NFS4D(0x5a8111),
        (char *)NFS4D(0x5a811b),
        (char *)NFS4D(0x5a8125),
        (char *)NFS4D(0x5a812e),
        (char *)NFS4D(0x5a8138),
        (char *)NFS4D(0x5a8142),
        (char *)NFS4D(0x5a814c),
        (char *)NFS4D(0x5a8156),
        (char *)NFS4D(0x5a8160),
        (char *)NFS4D(0x5a816a),
        (char *)NFS4D(0x5a8174),
        (char *)NFS4D(0x5a817e),
        (char *)NFS4D(0x5a8188),
        (char *)NFS4D(0x5a8191),
        (char *)NFS4D(0x5a819a),
        (char *)NFS4D(0x5a81a3),
        (char *)NFS4D(0x5a81ad),
        (char *)NFS4D(0x5a81b7),
        (char *)NFS4D(0x5a81c1),
        (char *)NFS4D(0x5a81ca),
        (char *)NFS4D(0x5a81d4),
        (char *)NFS4D(0x5a81de),
        (char *)NFS4D(0x5a81e8),
        (char *)NFS4D(0x5a81f2),
        (char *)NFS4D(0x5a81fc),
        (char *)NFS4D(0x5a8206),
        (char *)NFS4D(0x5a8210),
        (char *)NFS4D(0x5a821a),
        (char *)NFS4D(0x5a8224),
        (char *)NFS4D(0x5a822e),
        (char *)NFS4D(0x5a8238),
        (char *)NFS4D(0x5a8242),
        (char *)NFS4D(0x5a824c),
        (char *)NFS4D(0x5a8256),
        (char *)NFS4D(0x5a8260),
        (char *)NFS4D(0x5a826a),
        (char *)NFS4D(0x5a8274),
        (char *)NFS4D(0x5a827e),
        (char *)NFS4D(0x5a8288),
        (char *)NFS4D(0x5a8292),
        (char *)NFS4D(0x5a829c),
        (char *)NFS4D(0x5a82a6),
        (char *)NFS4D(0x5a82b0),
        (char *)NFS4D(0x5a82ba),
        (char *)NFS4D(0x5a82c4),
        (char *)NFS4D(0x5a82ce),
        (char *)NFS4D(0x5a82d8),
        (char *)NFS4D(0x5a82e2),
        (char *)NFS4D(0x5a82ec),
        (char *)NFS4D(0x5a82f6),
        (char *)NFS4D(0x5a8300),
        (char *)NFS4D(0x5a830a),
        (char *)NFS4D(0x5a8314),
        (char *)NFS4D(0x5a831e),
        (char *)NFS4D(0x5a8328),
        (char *)NFS4D(0x5a8332),
        (char *)NFS4D(0x5a833c),
        (char *)NFS4D(0x5a8346),
        (char *)NFS4D(0x5a8350),
        (char *)NFS4D(0x5a835a),
        (char *)NFS4D(0x5a8364),
        (char *)NFS4D(0x5a836e),
        (char *)NFS4D(0x5a8378),
        (char *)NFS4D(0x5a8382),
        (char *)NFS4D(0x5a838c),
        (char *)NFS4D(0x5a8396),
        (char *)NFS4D(0x5a83a0),
        (char *)NFS4D(0x5a83aa),
        (char *)NFS4D(0x5a83b5),
        (char *)NFS4D(0x5a83c0),
        (char *)NFS4D(0x5a83ca),
        (char *)NFS4D(0x5a83d4),
        (char *)NFS4D(0x5a83de),
        (char *)NFS4D(0x5a83e8),
        (char *)NFS4D(0x5a83f2),
        (char *)NFS4D(0x5a83fc),
        (char *)NFS4D(0x5a8406),
        (char *)NFS4D(0x5a8410),
        (char *)NFS4D(0x5a841a),
        (char *)NFS4D(0x5a8424),
        (char *)NFS4D(0x5a842e),
        (char *)NFS4D(0x5a8438),
        (char *)NFS4D(0x5a8442),
        (char *)NFS4D(0x5a844c),
        (char *)NFS4D(0x5a8456),
        (char *)NFS4D(0x5a8460),
        (char *)NFS4D(0x5a846a),
        (char *)NFS4D(0x5a8474),
        (char *)NFS4D(0x5a847e),
        (char *)NFS4D(0x5a8488),
        (char *)NFS4D(0x5a8492),
        (char *)NFS4D(0x5a849c),
        (char *)NFS4D(0x5a84a6),
        (char *)NFS4D(0x5a84b0),
        (char *)NFS4D(0x5a84bb),
        (char *)NFS4D(0x5a84c5),
        (char *)NFS4D(0x5a84d0),
        (char *)NFS4D(0x5a84d9),
        (char *)NFS4D(0x5a84e2),
        (char *)NFS4D(0x5a84ec),
        (char *)NFS4D(0x5a84f5),
        (char *)NFS4D(0x5a84fe),
        (char *)NFS4D(0x5a8508),
        (char *)NFS4D(0x5a8512),
        (char *)NFS4D(0x5a851b),
        (char *)NFS4D(0x5a8525),
        (char *)NFS4D(0x5a852f),
        (char *)NFS4D(0x5a8538),
        (char *)NFS4D(0x5a8541),
        (char *)NFS4D(0x5a854a),
        (char *)NFS4D(0x5a8553),
        (char *)NFS4D(0x5a855d),
        (char *)NFS4D(0x5a8566),
        (char *)NFS4D(0x5a856f),
        (char *)NFS4D(0x5a8579),
        (char *)NFS4D(0x5a8582),
        (char *)NFS4D(0x5a858b),
        (char *)NFS4D(0x5a8595),
        (char *)NFS4D(0x5a859e),
        (char *)NFS4D(0x5a85a7),
        (char *)NFS4D(0x5a85b1),
        (char *)NFS4D(0x5a85bb),
        (char *)NFS4D(0x5a85c5),
        (char *)NFS4D(0x5a85cf),
        (char *)NFS4D(0x5a85d8),
        (char *)NFS4D(0x5a85e2),
        (char *)NFS4D(0x5a85eb),
        (char *)NFS4D(0x5a85f4),
        (char *)NFS4D(0x5a85fe),
        (char *)NFS4D(0x5a8607),
        (char *)NFS4D(0x5a8610),
        (char *)NFS4D(0x5a861a),
        (char *)NFS4D(0x5a8624),
        (char *)NFS4D(0x5a862e),
        (char *)NFS4D(0x5a8638),
        (char *)NFS4D(0x5a8643),
        (char *)NFS4D(0x5a864d),
        (char *)NFS4D(0x5a8658),
        (char *)NFS4D(0x5a8663),
        (char *)NFS4D(0x5a866e),
        (char *)NFS4D(0x5a8679),
        (char *)NFS4D(0x5a8684),
        (char *)NFS4D(0x5a868f),
        (char *)NFS4D(0x5a869b),
        (char *)NFS4D(0x5a86a6),
        (char *)NFS4D(0x5a86b1),
        (char *)NFS4D(0x5a86bc),
        (char *)NFS4D(0x5a86c7),
        (char *)NFS4D(0x5a86d2),
        (char *)NFS4D(0x5a86dd),
        (char *)NFS4D(0x5a86e8),
        (char *)NFS4D(0x5a86f3),
        (char *)NFS4D(0x5a86fe),
        (char *)NFS4D(0x5a8709),
        (char *)NFS4D(0x5a8714),
        (char *)NFS4D(0x5a871e),
        (char *)NFS4D(0x5a8729),
        (char *)NFS4D(0x5a8734),
        (char *)NFS4D(0x5a8740),
        (char *)NFS4D(0x5a874b),
        (char *)NFS4D(0x5a8757),
        (char *)NFS4D(0x5a8762),
        (char *)NFS4D(0x5a876d),
        (char *)NFS4D(0x5a8778),
        (char *)NFS4D(0x5a8783),
        (char *)NFS4D(0x5a878e),
        (char *)NFS4D(0x5a8799),
        (char *)NFS4D(0x5a87a5),
        (char *)NFS4D(0x5a87b1),
        (char *)NFS4D(0x5a87bd),
        (char *)NFS4D(0x5a87c9),
        (char *)NFS4D(0x5a87d5),
        (char *)NFS4D(0x5a87e1),
        (char *)NFS4D(0x5a87ed),
        (char *)NFS4D(0x5a87f8),
        (char *)NFS4D(0x5a8803),
        (char *)NFS4D(0x5a880e),
        (char *)NFS4D(0x5a8819),
        (char *)NFS4D(0x5a8824),
        (char *)NFS4D(0x5a882f),
        (char *)NFS4D(0x5a883a),
        (char *)NFS4D(0x5a8845),
        (char *)NFS4D(0x5a8850),
        (char *)NFS4D(0x5a885b),
        (char *)NFS4D(0x5a8866),
        (char *)NFS4D(0x5a8871),
        (char *)NFS4D(0x5a887c),
        (char *)NFS4D(0x5a8887),
        (char *)NFS4D(0x5a8892),
        (char *)NFS4D(0x5a889d),
        (char *)NFS4D(0x5a88a9),
        (char *)NFS4D(0x5a88b5),
        (char *)NFS4D(0x5a88c1),
        (char *)NFS4D(0x5a88cd),
        (char *)NFS4D(0x5a88d9),
        (char *)NFS4D(0x5a88e6),
        (char *)NFS4D(0x5a88f2),
        (char *)NFS4D(0x5a88fe),
        (char *)NFS4D(0x5a890a),
        (char *)NFS4D(0x5a8916),
        (char *)NFS4D(0x5a8922),
        (char *)NFS4D(0x5a892e),
        (char *)NFS4D(0x5a893a),
        (char *)NFS4D(0x5a8944),
        (char *)NFS4D(0x5a894e),
        (char *)NFS4D(0x5a8958),
        (char *)NFS4D(0x5a8962),
        (char *)NFS4D(0x5a896c),
        (char *)NFS4D(0x5a8977),
        (char *)NFS4D(0x5a8980),
        (char *)NFS4D(0x5a8989),
        (char *)NFS4D(0x5a8992),
        (char *)NFS4D(0x5a899c),
        (char *)NFS4D(0x5a89a6),
        (char *)NFS4D(0x5a89b0),
        (char *)NFS4D(0x5a89ba),
        (char *)NFS4D(0x5a89c4),
        (char *)NFS4D(0x5a89ce),
        (char *)NFS4D(0x5a89d8),
        (char *)NFS4D(0x5a89e2),
        (char *)NFS4D(0x5a89ec),
        (char *)NFS4D(0x5a89f6),
        (char *)NFS4D(0x5a8a00),
        (char *)NFS4D(0x5a8a0a),
        (char *)NFS4D(0x5a8a14),
        (char *)NFS4D(0x5a8a1e),
        (char *)NFS4D(0x5a8a28),
        (char *)NFS4D(0x5a8a32),
        (char *)NFS4D(0x5a8a3c),
        (char *)NFS4D(0x5a8a46),
        (char *)NFS4D(0x5a8a50),
        (char *)NFS4D(0x5a8a5a),
        (char *)NFS4D(0x5a8a64),
        (char *)NFS4D(0x5a8a6e),
        (char *)NFS4D(0x5a8a78),
        (char *)NFS4D(0x5a8a82),
        (char *)NFS4D(0x5a8a8c),
        (char *)NFS4D(0x5a8a96),
        (char *)NFS4D(0x5a8aa0),
        (char *)NFS4D(0x5a8aaa),
        (char *)NFS4D(0x5a8ab4),
        (char *)NFS4D(0x5a8abe),
        (char *)NFS4D(0x5a8ac9),
        (char *)NFS4D(0x5a8ad4),
        (char *)NFS4D(0x5a8ade),
        (char *)NFS4D(0x5a8ae8),
        (char *)NFS4D(0x5a8af2),
        (char *)NFS4D(0x5a8afc),
        (char *)NFS4D(0x5a8b06),
        (char *)NFS4D(0x5a8b10),
        (char *)NFS4D(0x5a8b1b),
        (char *)NFS4D(0x5a8b26),
        (char *)NFS4D(0x5a8b31),
        (char *)NFS4D(0x5a8b3b),
        (char *)NFS4D(0x5a8b45),
        (char *)NFS4D(0x5a8b4f),
        (char *)NFS4D(0x5a8b59),
        (char *)NFS4D(0x5a8b63),
        (char *)NFS4D(0x5a8b6d),
        (char *)NFS4D(0x5a8b77),
        (char *)NFS4D(0x5a8b81),
        (char *)NFS4D(0x5a8b8b),
        (char *)NFS4D(0x5a8b95),
        (char *)NFS4D(0x5a8b9f),
        (char *)NFS4D(0x5a8ba9),
        (char *)NFS4D(0x5a8bb3),
        (char *)NFS4D(0x5a8bbd),
        (char *)NFS4D(0x5a8bc7),
        (char *)NFS4D(0x5a8bd1),
        (char *)NFS4D(0x5a8bdc),
        (char *)NFS4D(0x5a8be6),
        (char *)NFS4D(0x5a8bf0),
        (char *)NFS4D(0x5a8bfa),
        (char *)NFS4D(0x5a8c04),
        (char *)NFS4D(0x5a8c0e),
        (char *)NFS4D(0x5a8c19),
        (char *)NFS4D(0x5a8c23),
        (char *)NFS4D(0x5a8c2d),
        (char *)NFS4D(0x5a8c37),
        (char *)NFS4D(0x5a8c42),
        (char *)NFS4D(0x5a8c4d),
        (char *)NFS4D(0x5a8c58),
        (char *)NFS4D(0x5a8c63),
        (char *)NFS4D(0x5a8c6e),
        (char *)NFS4D(0x5a8c79),
        (char *)NFS4D(0x5a8c84),
        (char *)NFS4D(0x5a8c8f),
        (char *)NFS4D(0x5a8c9a),
        (char *)NFS4D(0x5a8ca5),
        (char *)NFS4D(0x5a8cb0),
        (char *)NFS4D(0x5a8cbb),
        (char *)NFS4D(0x5a8cc6),
        (char *)NFS4D(0x5a8cd1),
        (char *)NFS4D(0x5a8cdc),
        (char *)NFS4D(0x5a8ce7),
        (char *)NFS4D(0x5a8cf2),
        (char *)NFS4D(0x5a8cfd),
        (char *)NFS4D(0x5a8d08),
        (char *)NFS4D(0x5a8d13),
        (char *)NFS4D(0x5a8d1e),
        (char *)NFS4D(0x5a8d29),
        (char *)NFS4D(0x5a8d34),
        (char *)NFS4D(0x5a8d3f),
        (char *)NFS4D(0x5a8d4a),
        (char *)NFS4D(0x5a8d55),
        (char *)NFS4D(0x5a8d61),
        (char *)NFS4D(0x5a8d6d),
        (char *)NFS4D(0x5a8d79),
        (char *)NFS4D(0x5a8d85),
        (char *)NFS4D(0x5a8d91),
        (char *)NFS4D(0x5a8d9d),
        (char *)NFS4D(0x5a8da9),
        (char *)NFS4D(0x5a8db5),
        (char *)NFS4D(0x5a8dc1),
        (char *)NFS4D(0x5a8dcd),
        (char *)NFS4D(0x5a8dd7),
        (char *)NFS4D(0x5a8de4),
        (char *)NFS4D(0x5a8dee),
        (char *)NFS4D(0x5a8df8),
        (char *)NFS4D(0x5a8e04),
        (char *)NFS4D(0x5a8e10),
        (char *)NFS4D(0x5a8e1c),
        (char *)NFS4D(0x5a8e28),
        (char *)NFS4D(0x5a8e34),
        (char *)NFS4D(0x5a8e40),
        (char *)NFS4D(0x5a8e4c),
        (char *)NFS4D(0x5a8e58),
        (char *)NFS4D(0x5a8e64),
        (char *)NFS4D(0x5a8e71),
        (char *)NFS4D(0x5a8e7b),
        (char *)NFS4D(0x5a8e85),
        (char *)NFS4D(0x5a8e92),
        (char *)NFS4D(0x5a8e9c),
        (char *)NFS4D(0x5a8ea6),
        (char *)NFS4D(0x5a8eb1),
        (char *)NFS4D(0x5a8ebc),
        (char *)NFS4D(0x5a8ec7),
        (char *)NFS4D(0x5a8ed2),
        (char *)NFS4D(0x5a8edd),
        (char *)NFS4D(0x5a8ee8),
        (char *)NFS4D(0x5a8ef3),
        (char *)NFS4D(0x5a8efe),
        (char *)NFS4D(0x5a8f09),
        (char *)NFS4D(0x5a8f14),
        (char *)NFS4D(0x5a8f1f),
        (char *)NFS4D(0x5a8f2a),
        (char *)NFS4D(0x5a8f35),
        (char *)NFS4D(0x5a8f40),
        (char *)NFS4D(0x5a8f4b),
        (char *)NFS4D(0x5a8f56),
        (char *)NFS4D(0x5a8f61),
        (char *)NFS4D(0x5a8f6c),
        (char *)NFS4D(0x5a8f77),
        (char *)NFS4D(0x5a8f82),
        (char *)NFS4D(0x5a8f8d),
        (char *)NFS4D(0x5a8f98),
        (char *)NFS4D(0x5a8fa3),
        (char *)NFS4D(0x5a8fae),
        (char *)NFS4D(0x5a8fb9),
        (char *)NFS4D(0x5a8fc4),
        (char *)NFS4D(0x5a8fd0),
        (char *)NFS4D(0x5a8fdc),
        (char *)NFS4D(0x5a8fe8),
        (char *)NFS4D(0x5a8ff4),
        (char *)NFS4D(0x5a9000),
        (char *)NFS4D(0x5a900c),
        (char *)NFS4D(0x5a9018),
        (char *)NFS4D(0x5a9024),
        (char *)NFS4D(0x5a9030),
        (char *)NFS4D(0x5a903c),
        (char *)NFS4D(0x5a9048),
        (char *)NFS4D(0x5a9054),
        (char *)NFS4D(0x5a9060),
        (char *)NFS4D(0x5a906c),
        (char *)NFS4D(0x5a9079),
        (char *)NFS4D(0x5a9085),
        (char *)NFS4D(0x5a9091),
        (char *)NFS4D(0x5a909d),
        (char *)NFS4D(0x5a90a9),
        (char *)NFS4D(0x5a90b5),
        (char *)NFS4D(0x5a90c1),
        (char *)NFS4D(0x5a90cd),
        (char *)NFS4D(0x5a90d9),
        (char *)NFS4D(0x5a90e5),
        (char *)NFS4D(0x5a90f1),
        (char *)NFS4D(0x5a90fd),
        (char *)NFS4D(0x5a910a),
        (char *)NFS4D(0x5a9117),
        (char *)NFS4D(0x5a9124),
        (char *)NFS4D(0x5a9131),
        (char *)NFS4D(0x5a913e),
        (char *)NFS4D(0x5a914b),
        (char *)NFS4D(0x5a9158),
        (char *)NFS4D(0x5a9165),
        (char *)NFS4D(0x5a9172),
        (char *)NFS4D(0x5a917f),
        (char *)NFS4D(0x5a918c),
        (char *)NFS4D(0x5a9199),
        (char *)NFS4D(0x5a91a6),
        (char *)NFS4D(0x5a91b3),
        (char *)NFS4D(0x5a91c1),
        (char *)NFS4D(0x5a91ce),
        (char *)NFS4D(0x5a91db),
        (char *)NFS4D(0x5a91e8),
        (char *)NFS4D(0x5a91f5),
        (char *)NFS4D(0x5a9202),
        (char *)NFS4D(0x5a920f),
        (char *)NFS4D(0x5a921c),
        (char *)NFS4D(0x5a9229),
        (char *)NFS4D(0x5a9233),
        (char *)NFS4D(0x5a923d),
        (char *)NFS4D(0x5a9247),
        (char *)NFS4D(0x5a9251),
        (char *)NFS4D(0x5a925b),
        (char *)NFS4D(0x5a9265),
        (char *)NFS4D(0x5a926f),
        (char *)NFS4D(0x5a9279),
        (char *)NFS4D(0x5a9283),
        (char *)NFS4D(0x5a928d),
        (char *)NFS4D(0x5a9297),
        (char *)NFS4D(0x5a92a1),
        (char *)NFS4D(0x5a92ab),
        (char *)NFS4D(0x5a92b5),
        (char *)NFS4D(0x5a92bf),
        (char *)NFS4D(0x5a92c9),
        (char *)NFS4D(0x5a92d3),
        (char *)NFS4D(0x5a92dd),
        (char *)NFS4D(0x5a92e7),
        (char *)NFS4D(0x5a92f1),
        (char *)NFS4D(0x5a92fb),
        (char *)NFS4D(0x5a9305),
        (char *)NFS4D(0x5a930f),
        (char *)NFS4D(0x5a9319),
        (char *)NFS4D(0x5a9323),
        (char *)NFS4D(0x5a932e),
        (char *)NFS4D(0x5a9338),
        (char *)NFS4D(0x5a9342),
        (char *)NFS4D(0x5a934c),
        (char *)NFS4D(0x5a9356),
        (char *)NFS4D(0x5a9360),
        (char *)NFS4D(0x5a936a),
        (char *)NFS4D(0x5a9374),
        (char *)NFS4D(0x5a937e),
        (char *)NFS4D(0x5a9388),
        (char *)NFS4D(0x5a9392),
        (char *)NFS4D(0x5a939c),
        (char *)NFS4D(0x5a93a6),
        (char *)NFS4D(0x5a93b0),
        (char *)NFS4D(0x5a93ba),
        (char *)NFS4D(0x5a93c4),
        (char *)NFS4D(0x5a93ce),
        (char *)NFS4D(0x5a93d8),
        (char *)NFS4D(0x5a93e2),
        (char *)NFS4D(0x5a93ec),
        (char *)NFS4D(0x5a93f6),
        (char *)NFS4D(0x5a9400),
        (char *)NFS4D(0x5a940a),
        (char *)NFS4D(0x5a9414),
        (char *)NFS4D(0x5a941e),
        (char *)NFS4D(0x5a9428),
        (char *)NFS4D(0x5a9432),
        (char *)NFS4D(0x5a9440),
        (char *)NFS4D(0x5a944a),
        (char *)NFS4D(0x5a9454),
        (char *)NFS4D(0x5a945e),
        (char *)NFS4D(0x5a9468),
        (char *)NFS4D(0x5a9473),
        (char *)NFS4D(0x5a947e),
        (char *)NFS4D(0x5a9488),
        (char *)NFS4D(0x5a9492),
        (char *)NFS4D(0x5a949c),
        (char *)NFS4D(0x5a94a6),
        (char *)NFS4D(0x5a94b0),
        (char *)NFS4D(0x5a94ba),
        (char *)NFS4D(0x5a94c5),
        (char *)NFS4D(0x5a94cf),
        (char *)NFS4D(0x5a94d9),
        (char *)NFS4D(0x5a94e3),
        (char *)NFS4D(0x5a94ed),
        (char *)NFS4D(0x5a94f7)}),
    NFS4PIA({(char *)NFS4D(0x5a956c),
        (char *)NFS4D(0x5a9570),
        (char *)NFS4D(0x5a9574),
        (char *)NFS4D(0x5a9578),
        (char *)NFS4D(0x5a957c),
        (char *)NFS4D(0x5a9580)}),
    NFS4PI(NFS4D(0x89a350)),
    NFS4PI((unsigned char *)NFS4D(0x89a350)),
    0.9999847412109375,
    1.5259021893143654e-05,
    "\000\000\000\000\000\000\000\000\000\377\177\077\200\000\2007\377\377"
        "\377\377\000\000\000\000\000\000\000\000\000\000\000\000\000\300\037D"
        "\000\000\000\000\000\377\177\077\200\000\2007\377\377\377\377\000\000"
        "\000\000\000\000\200\077\000\000\000\000\000\300\037D\000\200\357C\000"
        "\377\177\077\200\000\2007\377\377\377\377\000\000\000\000\000\000\200"
        "\077\000\000\200\077\000\000\000\000\000\200\357C\000\377\177\077\200"
        "\000\2007\377\377\377\377\000\000\000\000\000\000\000\000\000\000\200"
        "\077",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\200\000\2007"
        "\000\377\177\077",
    "\000\000\000\000\000\000\000\000\200\000\2007\000\377\177\077\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\000\2007\000\377\177\077\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\200\000\2007\000\377\177\077\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\200\000\2007"
        "\000\377\177\077\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\020\000\000\000\001\000\000\000`\000\000\000\006\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000@@\000\000\000\000\000\000\000"
        "\077\000\000\000\000\000\000\000\000\000\000\000\000\315\314\314=\012"
        "\327\243<\000\000\000\000H\341z\077\000\000\000\000\000\000\000\077\000"
        "\000\200@\000\000\000\077\377\377\377\177@Pp\177\000\000\000\000\200\000"
        "\000\000\000\000\000\000\000\000zC",
    NFS4PI(NFS4D(0x87f634)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\021\000\000\000\036\000\000\000&\000\000\000\000\001\000\000\000\000"
        "\000\000\000\000@@\000\000\000A\000\000\000A\000\000\000\077\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\220\276\000\000\000\000\000"
        "\000\000\000\000\000\200\077\000\000\000\000\012\327#<\000\000\000\000"
        "\000\000\000\000\377\377\377\377\377\377\000\177\000\000\000\000\001\000"
        "\000\000\001\000\000\000\000\000\310B",
    NFS4PI(NFS4D(0x87f610)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\022\000\000\000\001\000\000\000\200\000\000\000\014\000\000\000\000\000"
        "\000\000\000\000\240@\000\000\200\077\000\000\200\077\000\000\000@\315"
        "\314L=\000\000\200\077\000\000\000\000\315\314\214\275\012\327#<\000\000"
        "\000\000H\341z\077\000\000\000\000\000\000\240@\000\000\300@\000\000\000"
        "\077\177\177\177\244\077\177\177\244\000\000\000\000\201\000\000\000\000"
        "\000\000\000\000\000\226C",
    NFS4PI(NFS4D(0x87f664)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\023\000\000\000\001\000\000\000\000\001\000\000\030\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\200\077\000\000\200\077\000\000\000@"
        "\315\314L>\315\314L={\024\256;fff\275\232\231\031>\000\000\200\07733s"
        "\077\001\000\000\000\000\000\200>\000\000\000\000\000\000\200>\377\377"
        "\377\377",
    255,
    127,
    0,
    "\000\000\000\000\000\000\000\000\000\000\000\264B",
    NFS4PI(NFS4D(0x87f67c)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\024\000\000\000\001\000\000\000\010\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\200\077\000\000\000\000\000\000\000\000\000\000\000\077"
        "\315\314\314=\315\314L=\000\000@=\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\200\077\000\000\000\000\315\314L>33\263>\000\000"
        "\200>\377\377\377\377\377\177\000\377\000\000\000\000\001\000\000\000"
        "\000\000\000\000\000\000\026C",
    NFS4PI(NFS4D(0x87f640)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\025\000\000\000\001\000\000\000\200\000\000\000\006\000\000\000\000\000"
        "\000\000\000\000@@\000\000\000\000\000\000\000\000\000\000\000\077\000"
        "\000\000\000\000\000\000\000\000\000\000\000\315\314\314=\012\327\243<"
        "\000\000\000\000H\341z\077\000\000\000\000\000\000@\077\000\000\300@\000"
        "\000\000\077\377\377\377\177@Pp\177\000\000\000\000\200\000\000\000\000"
        "\000\000\000\000\000zC",
    NFS4PI(NFS4D(0x87f634)),
    {0},
    0,
    NFS4PI(NFS4D(0x5c303c)),
    {0},
    NFS4PI(NFS4D(0x5c30cc)),
    {0},
    NFS4PI(NFS4D(0x5c315c)),
    {0},
    NFS4PI(NFS4D(0x5c31ec)),
    {0},
    NFS4PI(NFS4D(0x5c327c)),
    {0},
    NFS4PI(NFS4D(0x5c330c)),
    {1, 1, 1, 139, 141, 151},
    {15, 23, 762, 90, 17, 40, 16, 110, 558, 30, 559, 55, 0, 0, 0, 0, 762, 90, 98, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 762, 90, 17, 40, 103, 35, 102, 35, 18, 70, 19, 70},
    "hsv91\000ccor1\000fm501\000bz3r1\000p9111\000jxkr1\000ccam1\000pfir1\000"
        "mcf11\000fxr81\000ldia1\000mdb1\000\000mslk1\000ff501\000bmw51\000mclk1"
        "\000p9112\000hsv92\000ccor2\000fm502\000bz3r2\000mps3\000\000jxkr2\000cc"
        "am2\000pfir2\000mcf12\000fxr82\000ldia2\000mdb2\000\000mslk2\000ff502"
        "\000bmw52\000mclk2",
    "ccor1\000fm501\000bz3r1\000p9111\000jxkr1\000ccam1\000pfir1\000mcf11\000"
        "ldia1\000mdb1\000\000mslk1\000ff501\000bmw51\000mclk1\000p9112\000ccor2"
        "\000fm502\000bz3r2\000mps3\000\000jxkr2\000ccam2\000pfir2\000mcf12\000ld"
        "ia2\000mdb2\000\000mslk2\000ff502\000bmw52\000mclk2",
    NFS4PIA({(char *)NFS4D(0x5a9d3b),
        (char *)NFS4D(0x5a9d41),
        (char *)NFS4D(0x5a9d47),
        (char *)NFS4D(0x5a9d4d),
        (char *)NFS4D(0x5a9d53),
        (char *)NFS4D(0x5a9d59),
        (char *)NFS4D(0x5a9d5f),
        (char *)NFS4D(0x5a9d65)}),
    {1, 0, 2, 0, 1, 1, 2, 1, 0, 3, 3, 3, 0, 1, 0, 2, 1, 1, 1, 2, 3, 0, 3, 3, 1, 2, 1, 3, 2, 2, 2, 3, 0, 0, 3, 0, 2, 1, 3, 2, 2, 2, 3, 2, 0, 0, 0, 3, 1, 1, 2, 2, 1, 2, 2, 1, 0, 0, 3, 3, 1, 1, 2, 2, 1, 2, 2, 1, 3, 0, 0, 3},
    -1,
    1,
    0.0,
    0.0,
    0x3f7fff00U,
    1.5259021893143654e-05,
    {0xffffffffU},
    639.0,
    0.0,
    0x3f7fff00U,
    1.5259021893143654e-05,
    {0xffffffffU, 0x0U, 0x3f800000U},
    639.0,
    479.0,
    0x3f7fff00U,
    1.5259021893143654e-05,
    {0xffffffffU, 0x0U, 0x3f800000U, 0x3f800000U},
    0.0,
    479.0,
    0x3f7fff00U,
    1.5259021893143654e-05,
    {0xffffffffU, 0x0U, 0x0U, 0x3f800000U},
    {1},
    2,
    180,
    1,
    {1, 0, 1835890020, 121},
    4,
    4,
    4,
    4,
    0,
    {0.0},
    0.0,
    {0.0},
    {0.0},
    {0.0, 0.0, 0.0, 12.0, 3.0, 7.006492321624085e-44, 25.0, 15.0, 5.0, 2.5223372357846707e-43, 3.0, 1.7656360650492695e-43, 2.2420775429197073e-44, 0.20000000298023224, 1.793662034335766e-43, 1.401298464324817e-43, 2.0, 6.0, 1.401298464324817e-43, 20.0, 20.0, 5.0, 0.0, 0.0, 2.802596928649634e-43, 1.3452465257518244e-43, 0.30000001192092896, 1.793662034335766e-43, 1.401298464324817e-43},
    "\377\377\377\377",    NFS4PI(/* g_prof_depth */
    NFS4D(0x8c198c)),
    "12:31:00\000\000\000\000\000\000\000\000Feb 16 2001",
    NFS4PIA({0}),
    0,
    0,
    {0},
    {0},
    {0},
    0,
    0,
    0,
    0x45U,
    2,
    0,
    0,
    0,
    320,
    200,
    1,
    0,
    0,
    0,
    1,
    0,
    0,
    0,
    {0, 10, 240},
    {0, 11932},
    NFS4PI(0),
    0,
    0,
    40000,
    NFS4PI(0),
    0x0U,
    0x0U,
    0,
    {0},
    1,
    0x1U,
    0,
    {0},
    NFS4PI(0),
    0,
    0x0U,
    160,
    100,
    0,
    0,
    160,
    100,
    0,
    0,
    {0},
    0,
    0,
    {65536},
    0,
    NFS4PI(((void *)rt_stub_ret0)),
    NFS4PI(((void *)rt_stub_ret0)),
    NFS4PI(((void *)rt_stub_ret0)),
    NFS4PI(((void *)rt_stub_ret0)),
    NFS4PIA({((void *)rt_stub_ret0),
        ((void *)rt_stub_ret0),
        ((void *)rt_stub_ret0),
        ((void *)rt_stub_ret0),
        ((void *)rt_stub_ret0)}),
    NFS4PI(0),
    NFS4PI(((void *)rt_nop_stub)),
    NFS4PI(((void *)rt_nop_stub)),
    0.0,
    0.0,
    0.0,
    {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0},
    {0xf22d0e56U, 0x883126e9U, 0xc624dd2fU, 0x702c49cU, 0x9e353f7dU, 0x6fdf3b64U},
    0,
    0,
    {0},
    0,
    0,
    0,
    {0},
    0,
    {0, 1},
    "\377\377\377\377",
    NFS4PI((char *)NFS4D(0x5aa0f8)),
    1,
    0,
    0,
    {0},
    {0},
    {0},
    {0},
    {0},
    0,
    0,
    {0},
    "\000\0331234567890-=\010\011qwertyuiop[]\015\000asdfghjkl;'`\000\134zxcv"
        "bnm,./\000*\000 \000\273\274\275\276\277\300\301\302\303\304\000\000\307"
        "\310\311-\313\314\315+\317\320\321\322\323\000\000\000\207\210",
    "\000\033!@#$%^&*()_+\010\217QWERTYUIOP{}\015\000ASDFGHJKL:\042~\000|ZXCV"
        "BNM<>\077\000\000\000 \000\324\325\326\327\330\331\332\333\334\335\000"
        "\000\307\310\311-\313\314\315+\317\320\321\322\323\000\000\000\211\212",
    "\000\0331234567890-=\010\217QWERTYUIOP[]\015\000ASDFGHJKL;'`\000\134ZXCV"
        "BNM,./\000\000\000 \000\324\325\326\327\330\331\332\333\334\335\000\000"
        "\307\310\311-\313\314\315+\317\320\321\322\323\000\000\000\211\212",
    "\000\033!\000#$%\036&*()\037\263\177\011\021\027\005\022\024\031\025\011"
        "\017\020\033\035\015\000\001\023\004\006\007\010\012\013\014;,`\000\034"
        "\032\030\003\026\002\016\262<>\077\000\000\000 \000\336\337\340\341\342"
        "\343\344\345\346\347\000\000\307\310\311-\313\314\315+\317\320\321\322"
        "\323\000\000\000\213\214",
    "\000\033!@#$%^&*()_+\010\217\220\221\222\223\224\225\226\227\230\231{}"
        "\015\000\236\237\240\241\242\243\244\245\246:\042~\000|\254\255\256\257"
        "\260\261\262<>\077\000\000\000 \000\370\371\372\373\374\375\376\377\200"
        "\201\000\000\307\310\311-\313\314\315+\317\320\321\322\323\000\000\000"
        "\215\216",
    0,
    0,
    {0x0U},
    "\000\001\001\001\001\001\001\001\001\001\003\003\003\003\003\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\012\014\014"
        "\014\014\014\014\014\014\014\014\014\014\014\014\0148888888888\014\014"
        "\014\014\014\014\014XXXXXXHHHHHHHHHHHHHHHHHHHH\014\014\014\014\014\014"
        "\230\230\230\230\230\230\210\210\210\210\210\210\210\210\210\210\210\210"
        "\210\210\210\210\210\210\210\210\014\014\014\014\001",
    {0},
    NFS4PI(0),
    {0},
    NFS4PI(0),
    0x0U,
    {0},
    0x0U,
    NFS4PI(0),
    0,
    0,
    0,
    0,
    0,
    0,
    {0},
    0,
    0,
    {0},
    0x10000000U,
    "\000\000\000\000E",
    NFS4PI(0),
    {0},
    0,
    32512,
    0,
    "DLL",
    0,
    {0},
    1,
    0,
    0,
    1,
    0,
    NFS4PI(((void *)gfx_copy_row4_dword)),
    NFS4PI(((void *)bcopy_copy_dword_swapped)),
    NFS4PI(((void *)gfx_copy_row16_dword)),
    NFS4PI(((void *)gfx_copy_row16_dword)),
    NFS4PI(((void *)gfx_copy_rgb_a)),
    NFS4PI(((void *)gfx_copy_row32_dword)),
    "\000\000\000\000\002",
    NFS4PI(((void *)gfx_copy_row4_aligned)),
    NFS4PI(((void *)rt_copy_aligned_forward)),
    NFS4PI(((void *)gfx_copy_row16_aligned)),
    NFS4PI(((void *)gfx_copy_row16_aligned)),
    NFS4PI(((void *)gfx_copy_rgb_b)),
    NFS4PI(((void *)gfx_copy_row32_aligned)),
    "\000\000\000\000\002",
    NFS4PI(((void *)gfx_copy_row4_fpu)),
    NFS4PI(((void *)bcopy_copy_fpu_swapped)),
    NFS4PI(((void *)gfx_copy_row16_fpu)),
    NFS4PI(((void *)gfx_copy_row16_fpu)),
    NFS4PI(((void *)gfx_copy_rgb_c)),
    NFS4PI(((void *)gfx_copy_row32_fpu)),
    "\000\000\000\000\002",
    NFS4PI(((void *)gfx_copy_row4_mmx)),
    NFS4PI(((void *)bcopy_copy_mmx_swapped)),
    NFS4PI(((void *)gfx_copy_row16_mmx)),
    NFS4PI(((void *)gfx_copy_row16_mmx)),
    NFS4PI(((void *)gfx_copy_rgb_d)),
    NFS4PI(((void *)gfx_copy_row32_mmx)),
    "\000\000\000\000\002",
    -1,
    NFS4PIA({(unsigned int *)NFS4D(0x5c438c),
        (unsigned int *)NFS4D(0x5c43b0),
        (unsigned int *)NFS4D(0x5c43d4),
        (unsigned int *)NFS4D(0x5c43f8)}),
    NFS4PIA({((void *)gfx_merge_4bpp_nonzero),
        ((void *)gfx_copy_8bpp_skip_ff),
        ((void *)gfx_copy_16bpp_skip_zero),
        ((void *)gfx_copy_16bpp_skip_zero),
        ((void *)gfx_copy_24bpp_skip_zero),
        ((void *)gfx_copy_32bpp_skip_alpha0)}),
    {0x0U},
    0x0U,
    NFS4PI(((void *)kbd_get_char_pass)),
    0,
    0,
    0,
    NFS4PI(0),
    0,
    0,
    0x444e4957U,
    640,
    {480},
    0,
    0,
    640,
    480,
    8,
    123,
    {0},
    {655360},
    640,
    NFS4PI(0),
    NFS4PI(0),
    0,
    0x444e4957U,
    640,
    {480, 0, 0, 640, 480},
    8,
    "{\000\000\000\000\012\000\000\000\000\000\200\002",
    NFS4PI(0),
    NFS4PIA({0}),
    {0x444e4957U, 0x280U, 0x1e0U, 0x0U, 0x0U, 0x280U, 0x1e0U, 0x7b08U, 0xa0000U, 0x0U, 0x280U},
    NFS4PI(0),
    NFS4PIA({0}),
    1,
    NFS4PI(0),
    NFS4PI(((void *)sfsoft_create_font_obj)),
    NFS4PI(((void *)sfsoft_set_font_palette)),
    NFS4PI(((void *)sfsoft_free_font_obj)),
    NFS4PI(((void *)sfsoft_set_surface)),
    NFS4PI(((void *)sfsoft_draw_quads)),
    NFS4PI(((void *)sfsoft_alloc)),
    NFS4PI(((void *)sfsoft_mem_free)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\002\000\000\000\001\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\002\000\000\000\002\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000a\000"
        "\000\000\000\001",
    0x20U,
    NFS4PI(0),
    NFS4PI(0),
    "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001\001"
        "\001\001",
    NFS4PIA({((void *)blit_copy_half),
        ((void *)blit_copy_8bpp),
        ((void *)blit_copy_16bpp),
        ((void *)blit_copy_16bpp),
        ((void *)blit_copy_24bpp),
        ((void *)blit_copy_32bpp)}),
    {0},
    0,
    NFS4PI(0),
    {0x2U, 0xfe00U, 0x0U, 0x8000U, 0x3U, 0x1U, 0x0U, 0xc000U, 0x3U, 0x3ffU, 0x0U, 0xe000U, 0x4U, 0x401U, 0x0U, 0x6000U, 0x4U, 0x7ffU, 0x0U, 0x7000U, 0x5U, 0x2U, 0x0U, 0x4000U, 0x5U, 0x3feU, 0x0U, 0x4800U, 0x5U, 0x801U, 0x0U, 0x5000U, 0x5U, 0xbffU, 0x0U, 0x5800U, 0x6U, 0x3U, 0x0U, 0x2800U, 0x6U, 0x3fdU, 0x0U, 0x2c00U, 0x6U, 0xc01U, 0x0U, 0x3800U, 0x6U, 0xfffU, 0x0U, 0x3c00U, 0x6U, 0x1001U, 0x0U, 0x3000U, 0x6U, 0x13ffU, 0x0U, 0x3400U, 0x7U, 0x402U, 0x0U, 0x1800U, 0x7U, 0x7feU, 0x0U, 0x1a00U, 0x7U, 0x1401U, 0x0U, 0x1c00U, 0x7U, 0x17ffU, 0x0U, 0x1e00U, 0x7U, 0x1801U, 0x0U, 0x1400U, 0x7U, 0x1bffU, 0x0U, 0x1600U, 0x7U, 0x1c01U, 0x0U, 0x1000U, 0x7U, 0x1fffU, 0x0U, 0x1200U, 0x8U, 0x4U, 0x0U, 0xc00U, 0x8U, 0x3fcU, 0x0U, 0xd00U, 0x8U, 0x802U, 0x0U, 0x800U, 0x8U, 0xbfeU, 0x0U, 0x900U, 0x8U, 0x2001U, 0x0U, 0xe00U, 0x8U, 0x23ffU, 0x0U, 0xf00U, 0x8U, 0x2401U, 0x0U, 0xa00U, 0x8U, 0x27ffU, 0x0U, 0xb00U, 0x9U, 0x5U, 0x0U, 0x2600U, 0x9U, 0x3fbU, 0x0U, 0x2680U, 0x9U, 0x6U, 0x0U, 0x2100U, 0x9U, 0x3faU, 0x0U, 0x2180U, 0x9U, 0x403U, 0x0U, 0x2500U, 0x9U, 0x7fdU, 0x0U, 0x2580U, 0x9U, 0xc02U, 0x0U, 0x2400U, 0x9U, 0xffeU, 0x0U, 0x2480U, 0x9U, 0x2801U, 0x0U, 0x2700U, 0x9U, 0x2bffU, 0x0U, 0x2780U, 0x9U, 0x2c01U, 0x0U, 0x2300U, 0x9U, 0x2fffU, 0x0U, 0x2380U, 0x9U, 0x3001U, 0x0U, 0x2200U, 0x9U, 0x33ffU, 0x0U, 0x2280U, 0x9U, 0x3401U, 0x0U, 0x2000U, 0x9U, 0x37ffU, 0x0U, 0x2080U, 0xbU, 0x7U, 0x0U, 0x280U, 0xbU, 0x3f9U, 0x0U, 0x2a0U, 0xbU, 0x404U, 0x0U, 0x300U, 0xbU, 0x7fcU, 0x0U, 0x320U, 0xbU, 0x803U, 0x0U, 0x2c0U, 0xbU, 0xbfdU, 0x0U, 0x2e0U, 0xbU, 0x1002U, 0x0U, 0x3c0U, 0xbU, 0x13feU, 0x0U, 0x3e0U, 0xbU, 0x1402U, 0x0U, 0x240U, 0xbU, 0x17feU, 0x0U, 0x260U, 0xbU, 0x3801U, 0x0U, 0x380U, 0xbU, 0x3bffU, 0x0U, 0x3a0U, 0xbU, 0x3c01U, 0x0U, 0x340U, 0xbU, 0x3fffU, 0x0U, 0x360U, 0xbU, 0x4001U, 0x0U, 0x200U, 0xbU, 0x43ffU, 0x0U, 0x220U, 0xdU, 0x8U, 0x0U, 0x1d0U, 0xdU, 0x3f8U, 0x0U, 0x1d8U, 0xdU, 0x9U, 0x0U, 0x180U, 0xdU, 0x3f7U, 0x0U, 0x188U, 0xdU, 0xaU, 0x0U, 0x130U, 0xdU, 0x3f6U, 0x0U, 0x138U, 0xdU, 0xbU, 0x0U, 0x100U, 0xdU, 0x3f5U, 0x0U, 0x108U, 0xdU, 0x405U, 0x0U, 0x1b0U, 0xdU, 0x7fbU, 0x0U, 0x1b8U, 0xdU, 0x804U, 0x0U, 0x140U, 0xdU, 0xbfcU, 0x0U, 0x148U, 0xdU, 0xc03U, 0x0U, 0x1c0U, 0xdU, 0xffdU, 0x0U, 0x1c8U, 0xdU, 0x1003U, 0x0U, 0x120U, 0xdU, 0x13fdU, 0x0U, 0x128U, 0xdU, 0x1802U, 0x0U, 0x1e0U, 0xdU, 0x1bfeU, 0x0U, 0x1e8U, 0xdU, 0x1c02U, 0x0U, 0x150U, 0xdU, 0x1ffeU, 0x0U, 0x158U, 0xdU, 0x2002U, 0x0U, 0x110U, 0xdU, 0x23feU, 0x0U, 0x118U, 0xdU, 0x4401U, 0x0U, 0x1f0U, 0xdU, 0x47ffU, 0x0U, 0x1f8U, 0xdU, 0x4801U, 0x0U, 0x1a0U, 0xdU, 0x4bffU, 0x0U, 0x1a8U, 0xdU, 0x4c01U, 0x0U, 0x190U, 0xdU, 0x4fffU, 0x0U, 0x198U, 0xdU, 0x5001U, 0x0U, 0x170U, 0xdU, 0x53ffU, 0x0U, 0x178U, 0xdU, 0x5401U, 0x0U, 0x160U, 0xdU, 0x57ffU, 0x0U, 0x168U},
    {0x6U, 0xcU, 0x0U, 0xd000U, 0x6U, 0x3f4U, 0x0U, 0xd400U, 0x6U, 0xdU, 0x0U, 0xc800U, 0x6U, 0x3f3U, 0x0U, 0xcc00U, 0x6U, 0xeU, 0x0U, 0xc000U, 0x6U, 0x3f2U, 0x0U, 0xc400U, 0x6U, 0xfU, 0x0U, 0xb800U, 0x6U, 0x3f1U, 0x0U, 0xbc00U, 0x6U, 0x406U, 0x0U, 0xb000U, 0x6U, 0x7faU, 0x0U, 0xb400U, 0x6U, 0x407U, 0x0U, 0xa800U, 0x6U, 0x7f9U, 0x0U, 0xac00U, 0x6U, 0x805U, 0x0U, 0xa000U, 0x6U, 0xbfbU, 0x0U, 0xa400U, 0x6U, 0xc04U, 0x0U, 0x9800U, 0x6U, 0xffcU, 0x0U, 0x9c00U, 0x6U, 0x1403U, 0x0U, 0x9000U, 0x6U, 0x17fdU, 0x0U, 0x9400U, 0x6U, 0x2402U, 0x0U, 0x8800U, 0x6U, 0x27feU, 0x0U, 0x8c00U, 0x6U, 0x2802U, 0x0U, 0x8000U, 0x6U, 0x2bfeU, 0x0U, 0x8400U, 0x6U, 0x5801U, 0x0U, 0xf800U, 0x6U, 0x5bffU, 0x0U, 0xfc00U, 0x6U, 0x5c01U, 0x0U, 0xf000U, 0x6U, 0x5fffU, 0x0U, 0xf400U, 0x6U, 0x6001U, 0x0U, 0xe800U, 0x6U, 0x63ffU, 0x0U, 0xec00U, 0x6U, 0x6401U, 0x0U, 0xe000U, 0x6U, 0x67ffU, 0x0U, 0xe400U, 0x6U, 0x6801U, 0x0U, 0xd800U, 0x6U, 0x6bffU, 0x0U, 0xdc00U, 0x7U, 0x10U, 0x0U, 0x7c00U, 0x7U, 0x3f0U, 0x0U, 0x7e00U, 0x7U, 0x11U, 0x0U, 0x7800U, 0x7U, 0x3efU, 0x0U, 0x7a00U, 0x7U, 0x12U, 0x0U, 0x7400U, 0x7U, 0x3eeU, 0x0U, 0x7600U, 0x7U, 0x13U, 0x0U, 0x7000U, 0x7U, 0x3edU, 0x0U, 0x7200U, 0x7U, 0x14U, 0x0U, 0x6c00U, 0x7U, 0x3ecU, 0x0U, 0x6e00U, 0x7U, 0x15U, 0x0U, 0x6800U, 0x7U, 0x3ebU, 0x0U, 0x6a00U, 0x7U, 0x16U, 0x0U, 0x6400U, 0x7U, 0x3eaU, 0x0U, 0x6600U, 0x7U, 0x17U, 0x0U, 0x6000U, 0x7U, 0x3e9U, 0x0U, 0x6200U, 0x7U, 0x18U, 0x0U, 0x5c00U, 0x7U, 0x3e8U, 0x0U, 0x5e00U, 0x7U, 0x19U, 0x0U, 0x5800U, 0x7U, 0x3e7U, 0x0U, 0x5a00U, 0x7U, 0x1aU, 0x0U, 0x5400U, 0x7U, 0x3e6U, 0x0U, 0x5600U, 0x7U, 0x1bU, 0x0U, 0x5000U, 0x7U, 0x3e5U, 0x0U, 0x5200U, 0x7U, 0x1cU, 0x0U, 0x4c00U, 0x7U, 0x3e4U, 0x0U, 0x4e00U, 0x7U, 0x1dU, 0x0U, 0x4800U, 0x7U, 0x3e3U, 0x0U, 0x4a00U, 0x7U, 0x1eU, 0x0U, 0x4400U, 0x7U, 0x3e2U, 0x0U, 0x4600U, 0x7U, 0x1fU, 0x0U, 0x4000U, 0x7U, 0x3e1U, 0x0U, 0x4200U, 0x8U, 0x20U, 0x0U, 0x3000U, 0x8U, 0x3e0U, 0x0U, 0x3100U, 0x8U, 0x21U, 0x0U, 0x2e00U, 0x8U, 0x3dfU, 0x0U, 0x2f00U, 0x8U, 0x22U, 0x0U, 0x2c00U, 0x8U, 0x3deU, 0x0U, 0x2d00U, 0x8U, 0x23U, 0x0U, 0x2a00U, 0x8U, 0x3ddU, 0x0U, 0x2b00U, 0x8U, 0x24U, 0x0U, 0x2800U, 0x8U, 0x3dcU, 0x0U, 0x2900U, 0x8U, 0x25U, 0x0U, 0x2600U, 0x8U, 0x3dbU, 0x0U, 0x2700U, 0x8U, 0x26U, 0x0U, 0x2400U, 0x8U, 0x3daU, 0x0U, 0x2500U, 0x8U, 0x27U, 0x0U, 0x2200U, 0x8U, 0x3d9U, 0x0U, 0x2300U, 0x8U, 0x28U, 0x0U, 0x2000U, 0x8U, 0x3d8U, 0x0U, 0x2100U, 0x8U, 0x408U, 0x0U, 0x3e00U, 0x8U, 0x7f8U, 0x0U, 0x3f00U, 0x8U, 0x409U, 0x0U, 0x3c00U, 0x8U, 0x7f7U, 0x0U, 0x3d00U, 0x8U, 0x40aU, 0x0U, 0x3a00U, 0x8U, 0x7f6U, 0x0U, 0x3b00U, 0x8U, 0x40bU, 0x0U, 0x3800U, 0x8U, 0x7f5U, 0x0U, 0x3900U, 0x8U, 0x40cU, 0x0U, 0x3600U, 0x8U, 0x7f4U, 0x0U, 0x3700U, 0x8U, 0x40dU, 0x0U, 0x3400U, 0x8U, 0x7f3U, 0x0U, 0x3500U, 0x8U, 0x40eU, 0x0U, 0x3200U, 0x8U, 0x7f2U, 0x0U, 0x3300U, 0x9U, 0x40fU, 0x0U, 0x1300U, 0x9U, 0x7f1U, 0x0U, 0x1380U, 0x9U, 0x410U, 0x0U, 0x1200U, 0x9U, 0x7f0U, 0x0U, 0x1280U, 0x9U, 0x411U, 0x0U, 0x1100U, 0x9U, 0x7efU, 0x0U, 0x1180U, 0x9U, 0x412U, 0x0U, 0x1000U, 0x9U, 0x7eeU, 0x0U, 0x1080U, 0x9U, 0x1803U, 0x0U, 0x1400U, 0x9U, 0x1bfdU, 0x0U, 0x1480U, 0x9U, 0x2c02U, 0x0U, 0x1a00U, 0x9U, 0x2ffeU, 0x0U, 0x1a80U, 0x9U, 0x3002U, 0x0U, 0x1900U, 0x9U, 0x33feU, 0x0U, 0x1980U, 0x9U, 0x3402U, 0x0U, 0x1800U, 0x9U, 0x37feU, 0x0U, 0x1880U, 0x9U, 0x3802U, 0x0U, 0x1700U, 0x9U, 0x3bfeU, 0x0U, 0x1780U, 0x9U, 0x3c02U, 0x0U, 0x1600U, 0x9U, 0x3ffeU, 0x0U, 0x1680U, 0x9U, 0x4002U, 0x0U, 0x1500U, 0x9U, 0x43feU, 0x0U, 0x1580U, 0x9U, 0x6c01U, 0x0U, 0x1f00U, 0x9U, 0x6fffU, 0x0U, 0x1f80U, 0x9U, 0x7001U, 0x0U, 0x1e00U, 0x9U, 0x73ffU, 0x0U, 0x1e80U, 0x9U, 0x7401U, 0x0U, 0x1d00U, 0x9U, 0x77ffU, 0x0U, 0x1d80U, 0x9U, 0x7801U, 0x0U, 0x1c00U, 0x9U, 0x7bffU, 0x0U, 0x1c80U, 0x9U, 0x7c01U, 0x0U, 0x1b00U, 0x9U, 0x7fffU, 0x0U, 0x1b80U},
    {8, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58, 26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83},
    450,
    100,
    {0},
    0,
    {0},
    400,
    0,
    0,
    NFS4PI(0),
    0,
    NFS4PIA({((void *)netconn_add_registration),
        ((void *)netconn_remove_registration),
        ((void *)netconn_cb_557950),
        ((void *)netconn_provider_query_48),
        ((void *)netconn_provider_query_4c_scaled),
        ((void *)netconn_receive_dispatch),
        ((void *)netconn_send_with_backoff)}),
    {258, 429},
    NFS4PI((char *)NFS4D(0x5aa2a4)),
    "\340\302\036\022\236I\317\021\255\034\000 \257\323\275\077",
    NFS4PI(((void *)sock_wsa_startup)),
    NFS4PI(((void *)sock_wsa_cleanup)),
    NFS4PI(((void *)ipx_create_socket_object)),
    NFS4PIA({((void *)sock_destroy),
        ((void *)ipx_get_field_38),
        ((void *)ipx_start_advertise_for_conn),
        ((void *)ipx_stop_advertise),
        ((void *)ipx_set_advert_name_and_broadcast),
        ((void *)ipx_cb_557c50),
        ((void *)ipx_parse_address),
        ((void *)ipx_format_address),
        ((void *)ipx_address_equal),
        ((void *)sock_get_local_addr),
        ((void *)sock_cb_queue_empty),
        ((void *)sock_cb_queue_count)}),
    NFS4PIA({((void *)sock_queue_send),
        ((void *)sock_dequeue_recv),
        ((void *)sock_flush_recv),
        ((void *)sock_set_idle_callback)}),
    0,
    0,
    "\001",
    NFS4PI(((void *)tcp_connect)),
    NFS4PI(((void *)tcp_send_message)),
    NFS4PI(((void *)tcp_send_queue_empty)),
    {0},
    NFS4PI(((void *)tcp_disconnect)),
    "\001",
    NFS4PI(((void *)tcp_drv_ret1)),
    NFS4PI(((void *)tcp_open_session)),
    NFS4PI(((void *)tcp_close_session)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_netconn_open)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_return_zero)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI((char *)NFS4D(0x5aa2a8)),
    "\200\340\204\367]W\320\021\236V\000\240$\316+\263",
    NFS4PI(((void *)tcp_startup)),
    NFS4PI(((void *)tcp_shutdown)),
    NFS4PI(((void *)tcp_listener_create)),
    NFS4PI(((void *)tcp_listener_destroy)),
    NFS4PI(((void *)tcp_get_listener_port)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_drv_ret0)),
    NFS4PI(((void *)tcp_resolve_host)),
    NFS4PI(((void *)tcp_format_address)),
    NFS4PI(((void *)tcp_address_equal)),
    NFS4PI(((void *)tcp_get_local_address)),
    {0},
    NFS4PI(((void *)tcp_set_send_idle_callback)),
    0,
    {0, 0, 1480941348, 1380998979, 9252, 603979776, 1129858399, 1599230047, 1162170950, 9252, 603979776, 1129858399, 1599230047, 1380930628, 9252, 603979776, 1129858399, 1599230047, 1480937030, 2368579, 0, 1684103716, 1668834655, 1769238629, 606367343, 0, 2019894272, 1953523043, 611217257, 36},
    0,
    0,
    NFS4PI(((void *)vid_inc_counter)),
    1,
    NFS4PI(0),
    {-1, 122, 123, 126, 120, 127, 125, -1, -1},
    {0, 4, 8, 15, 16, 24, 32, 16, 8},
    {8, 0, 7, 0, 1, 1, 2, 1, 6},
    4,
    NFS4PIA({((void *)thfont_create_texture),
        ((void *)thfont_update_texture),
        ((void *)thfont_mem_free),
        ((void *)thrash_bind_texture),
        ((void *)thrash_draw_quadmesh_scaled),
        ((void *)thrash_font_alloc),
        ((void *)thfont_mem_free)}),
    "\010\000\000\000\001",
    0,
    0,
    0,
    NFS4PI(0),
    "\000\000\000\000\000\250\000\250\000\000\250\250\250\000\000\250\000\250"
        "\250T\000\250\250\250TTTTT\374T\374TT\374\374\374TT\374T\374\374\374T"
        "\374\374\374\374\374\374\334\334\334\314\314\314\300\300\300\260\260\260"
        "\244\244\244\230\230\230\210\210\210|||ppp```TTTHHH888,,,   \374\330\330"
        "\374\270\270\374\234\234\374||\374\134\134\374@@\374  \374\000\000\344"
        "\000\000\314\000\000\264\000\000\234\000\000\204\000\000p\000\000X\000"
        "\000@\000\000\374\350\330\374\334\300\374\324\254\374\310\224\374\300"
        "\200\374\270h\374\254T\374\244<\374\234(\340\210 \304x\034\250d\024\220T"
        "\020t@\010X0\004@ \000\374\374\330\374\374\270\374\374\234\374\374|\374"
        "\370\134\374\364@\374\364 \374\364\000\344\330\000\314\300\000\264\244"
        "\000\234\214\000\204t\000lX\000T@\000@(\000\370\374\330\364\374\270\350"
        "\374\234\340\374|\320\374\134\304\374@\264\374 \240\374\000\220\344\000"
        "\200\314\000t\264\000`\234\000P\204\000Dp\0004X\000(@\000\330\374\330"
        "\234\374\234\220\354\220\204\340\204x\320xp\304ld\270dX\250XP\234LD\220@"
        "8\2004,t,$h \030X\024\014L\010\004@\000\330\374\374\270\374\374\234\374"
        "\374|\374\370\134\374\374@\374\374 \374\374\000\374\374\000\344\344\000"
        "\314\314\000\264\264\000\234\234\000\204\204\000pp\000XX\000@@\330\354"
        "\374\270\340\374\234\324\374|\310\374\134\274\374@\260\374\000\234\374"
        "\000\214\344\000\200\320\000t\274\000d\250\000X\220\000L|\000<h\0000T"
        "\000$@\330\330\374\270\274\374\234\234\374|\200\374\134`\374@@\374\000"
        "\004\374\000\000\344\000\000\320\000\000\274\000\000\250\000\000\220\000"
        "\000|\000\000h\000\000T\000\000@\360\330\374\344\270\374\330\234\374\320"
        "|\374\310\134\374\274@\374\264 \374\250\000\374\230\000\344\200\000\314t"
        "\000\264`\000\234P\000\204D\000p4\000X(\000@\374\330\374\374\270\374\374"
        "\234\374\374|\374\374\134\374\374@\374\374 \374\340\000\344\314\000\314"
        "\270\000\270\244\000\244\220\000\220|\000|h\000hT\000T@\000@\374\350\334"
        "\360\324\304\344\304\254\330\264\230\314\240\200\300\220l\264\200T\254p@"
        "\234d8\214\1344\200T,pL(`@ T8\034D0\0248(\020\374\330\314\370\314\270"
        "\364\300\250\360\264\224\354\250\204\350\234t\344\224d\340\214X\330\200L"
        "\324x@\310l4\300`,\264T$\250H\034\234<\024\2240\014\000\000\000\010\010"
        "\010\020\020\020\030\030\030   (((000888@@@HHHPPPXXX```hhhpppxxx\200\200"
        "\200\210\210\210\220\220\220\230\230\230\240\240\240\250\250\250\260\260"
        "\260\270\270\270\300\300\300\310\310\310\320\320\320\330\330\330\340\340"
        "\340\350\350\350\360\360\360\377\377\377",
    0,
    "\001\002\003\004\005\006\007\010\011\012\013\014\000+\016\017\020\021"
        "\022\023\024\025\026\027\030\031)\032\034\036\037 !\042#$%&'(\033,-./012"
        "345\0009\000QIRSHKMPGOJFGHI7KLMNOPQ\000R\000S\000WX\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000;<=>\077@ABCD\000\000\000\000*:\0008"
        "\035",
    0,
    12,
    0,
    {0x6a09e6U, 0x4afb0dU, 0x3504f3U, 0x257d86U, 0x1a827aU, 0x12bec3U, 0xd413dU, 0x95f62U, 0x6a09eU, 0x4afb1U, 0x3504fU, 0x257d8U, 0x1a828U, 0x12becU, 0xd414U, 0x95f6U, 0x6a0aU, 0x4afbU, 0x3505U, 0x257eU, 0x1a82U, 0x12bfU, 0xd41U, 0x95fU, 0x6a1U, 0x4b0U, 0x350U, 0x258U, 0x1a8U, 0x12cU, 0xd4U, 0x96U, 0x6aU},
    {0x98U, 0xd7U, 0x130U, 0x1aeU, 0x260U, 0x35cU, 0x4c1U, 0x6b9U, 0x981U, 0xd71U, 0x1303U, 0x1ae3U, 0x2606U, 0x35c5U, 0x4c0bU, 0x6b8bU, 0x9816U, 0xd715U, 0x1302cU, 0x1ae2aU, 0x26058U, 0x35c54U, 0x4c0b0U, 0x6b8a8U, 0x98161U, 0xd7151U, 0x1302c2U, 0x1ae2a2U, 0x260583U, 0x35c544U, 0x4c0b06U, 0x6b8a88U, 0x98160cU},
    "\000\300h!\242\332\017\311\377\077",
    -1,
    {0},
    {0},
    NFS4PIA({((void *)modem_connect),
        ((void *)modem_link_cancel),
        ((void *)modem_link_poll),
        ((void *)modem_link_tx_free),
        ((void *)modem_link_rx_count),
        ((void *)modem_link_read),
        ((void *)modem_link_write)}),
    {0},
    NFS4PIA({((void *)serial_link_connect),
        ((void *)serial_link_close),
        ((void *)serial_link_poll),
        ((void *)serial_link_tx_free),
        ((void *)serial_link_rx_count),
        ((void *)serial_link_read),
        ((void *)serial_link_write)}),
    {0},
    0,
    NFS4PIA({((void *)fillspan_4bpp),
        ((void *)fillspan_8bpp),
        ((void *)fillspan_16bpp),
        ((void *)fillspan_16bpp),
        ((void *)fillspan_24bpp),
        ((void *)fillspan_32bpp)}),
    {0x0U},
    0,
    {0x0U, 0xffffffffU},
    NFS4PI(((void *)0x560afcUL)),
    NFS4PI(((void *)0x560b04UL)),
    NFS4PIA({((void *)0x560b04UL),
        ((void *)0x560b08UL),
        ((void *)0x560b10UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL),
        ((void *)0x560b04UL)}),
    {0},
    {0},
    {0},
    {0},
    NFS4PI(NFS4D(0x5aa9d8)),
    NFS4PI(NFS4D(0x5aa9dc)),
    NFS4PI(NFS4D(0x5aa9e4)),
    NFS4PI(NFS4D(0x5aa9ec)),
    NFS4PI(NFS4D(0x5aa9f4)),
    {0},
    NFS4PI(((void *)0x562b6bUL)),
    NFS4PI(((void *)0x562b6bUL)),
    NFS4PI(((void *)0x562b6bUL)),
    NFS4PI(((void *)0x562b6bUL)),
    "\000\000\000\000\000\000\000\240\002@\000\000\000\000\000\000\000\310"
        "\005@\000\000\000\000\000\000@\234\014@\000\000\000\000\000 \274\276\031"
        "@\000\000\000\004\277\311\033\2164@\236\265p+\250\255\305\235i@\325\246"
        "\317\377I\037x\302\323@\340\214\351\200\311G\272\223\250A\216\336\371"
        "\235\373\353~\252QC\307\221\016\246\256\240\031\343\243F\027\014u\201"
        "\206uv\311HM\345]=\305];\213\236\222Z\233\227 \212\002R`\304%u\000\000"
        "\000\000\000\000\000\200\377\177",
    {0},
    NFS4PI(((void *)0x563790UL)),
    {0},
    {0},
    "\377\377\377\177\177",
    {0},
    {0},
    {0},
    0x0U,
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    "\000\000\000\000\001",
    NFS4PI(0),
    0,
    {0},
    "\000\001\001\002\003\003\004\004\005\006\006\007\010\010\011\012\012\013"
        "\013\014\015\015\016\017\017\020\020\021\022\022\023\024\024\025\026\026"
        "\027\027\030\031\031\032\033\033\034\034\035\036\036\037\037 !!\042\042#"
        "$$%&&''())**+,,--../001123344556778899::;<<==>>\077\077@AABBCCDDEEFFGGHH"
        "IJJKKLLMMNNOOPPQQRRSSTTTUUVVWWXXYYZZ[[[\134\134]]^^__```aabbcccddeefffgg"
        "hhhiijjjkklllmmnnnoopppqqqrrssstttuuvvvwwwxxxyyyzzz{{{|||}}}~~~\177\177"
        "\177\200\200",
    "\000\001\002\002\003\004\004\005\006\007\007\010\011\011\012\013\014\014"
        "\015\016\016\017\020\021\021\022\023\024\024\025\026\027\027\030\031\032"
        "\032\033\034\035\036\036\037 !!\042#$%%&'())*+,--./012234567789:;<==>"
        "\077@ABCCDEFGHIJKKLMNOPQRSTUVVWXYZ[\134]^_`abcdefghijkllmnopqrstuwxyz{|}"
        "~\177\200\201\202\203\204\205\206\207\210\211\212\213\214\216\217\220"
        "\221\222\223\224\225\226\227\230\232\233\234\235\236\237\240\241\243\244"
        "\245\246\247\250\251\253\254\255\256\257\260\262\263\264\265\266\267\271"
        "\272\273\274\275\277\300\301\302\304\305\306\307\310\312\313\314\315\317"
        "\320\321\322\324\325\326\330\331\332\333\335\336\337\341\342\343\345\346"
        "\347\350\352\353\354\356\357\360\362\363\365\366\367\371\372\373\375\376"
        "\377",
    {0},
    0.007874014787375927,
    {0, 41, 81, 122, 163, 204, 244, 285, 326, 367, 407, 448, 489, 529, 570, 610, 651, 692, 732, 773, 813, 854, 894, 935, 975, 1015, 1056, 1096, 1136, 1177, 1217, 1257, 1297, 1337, 1377, 1417, 1457, 1497, 1537, 1577, 1617, 1656, 1696, 1736, 1775, 1815, 1854, 1894, 1933, 1973, 2012, 2051, 2090, 2129, 2168, 2207, 2246, 2285, 2324, 2363, 2401, 2440, 2478, 2517, 2555, 2594, 2632, 2670, 2708, 2746, 2784, 2822, 2860, 2897, 2935, 2973, 3010, 3047, 3085, 3122, 3159, 3196, 3233, 3270, 3307, 3344, 3380, 3417, 3453, 3490, 3526, 3562, 3599, 3635, 3670, 3706, 3742, 3778, 3813, 3849, 3884, 3920, 3955, 3990, 4025, 4060, 4095, 4129, 4164, 4199, 4233, 4267, 4302, 4336, 4370, 4404, 4438, 4471, 4505, 4539, 4572, 4605, 4639, 4672, 4705, 4738, 4771, 4803, 4836, 4869, 4901, 4933, 4966, 4998, 5030, 5062, 5094, 5125, 5157, 5188, 5220, 5251, 5282, 5313, 5344, 5375, 5406, 5437, 5467, 5498, 5528, 5559, 5589, 5619, 5649, 5679, 5708, 5738, 5768, 5797, 5826, 5856, 5885, 5914, 5943, 5972, 6000, 6029, 6058, 6086, 6114, 6142, 6171, 6199, 6227, 6254, 6282, 6310, 6337, 6365, 6392, 6419, 6446, 6473, 6500, 6527, 6554, 6580, 6607, 6633, 6660, 6686, 6712, 6738, 6764, 6790, 6815, 6841, 6867, 6892, 6917, 6943, 6968, 6993, 7018, 7043, 7068, 7092, 7117, 7141, 7166, 7190, 7214, 7238, 7262, 7286, 7310, 7334, 7358, 7381, 7405, 7428, 7451, 7475, 7498, 7521, 7544, 7566, 7589, 7612, 7635, 7657, 7679, 7702, 7724, 7746, 7768, 7790, 7812, 7834, 7856, 7877, 7899, 7920, 7942, 7963, 7984, 8005, 8026, 8047, 8068, 8089, 8110, 8131, 8151, 8172, 8192, 8192},
    0x0U,
    0x0U,
    0x0U,
    0x0U,
    {0x0U, 0x1010900U, 0x504060bU, 0x3020505U, 0x907ffffU, 0xff010806U},
    {0, 402, 804, 1206, 1608, 2010, 2412, 2814, 3215, 3617, 4018, 4420, 4821, 5222, 5622, 6023, 6423, 6823, 7223, 7623, 8022, 8421, 8819, 9218, 9616, 10013, 10410, 10807, 11204, 11600, 11995, 12390, 12785, 13179, 13573, 13966, 14359, 14751, 15142, 15533, 15923, 16313, 16702, 17091, 17479, 17866, 18253, 18638, 19024, 19408, 19792, 20175, 20557, 20938, 21319, 21699, 22078, 22456, 22833, 23210, 23586, 23960, 24334, 24707, 25079, 25450, 25820, 26189, 26557, 26925, 27291, 27656, 28020, 28383, 28745, 29105, 29465, 29824, 30181, 30538, 30893, 31247, 31600, 31952, 32302, 32651, 32999, 33346, 33692, 34036, 34379, 34721, 35061, 35400, 35738, 36074, 36409, 36743, 37075, 37406, 37736, 38064, 38390, 38716, 39039, 39361, 39682, 40002, 40319, 40636, 40950, 41263, 41575, 41885, 42194, 42501, 42806, 43110, 43412, 43712, 44011, 44308, 44603, 44897, 45189, 45480, 45768, 46055, 46340, 46624, 46906, 47186, 47464, 47740, 48015, 48288, 48558, 48828, 49095, 49360, 49624, 49886, 50145, 50403, 50659, 50914, 51166, 51416, 51665, 51911, 52155, 52398, 52639, 52877, 53114, 53348, 53581, 53811, 54040, 54266, 54491, 54713, 54933, 55152, 55368, 55582, 55794, 56004, 56212, 56417, 56621, 56822, 57022, 57219, 57414, 57606, 57797, 57986, 58172, 58356, 58538, 58718, 58895, 59070, 59243, 59414, 59583, 59749, 59913, 60075, 60235, 60392, 60547, 60700, 60850, 60998, 61144, 61288, 61429, 61568, 61705, 61839, 61971, 62100, 62228, 62353, 62475, 62596, 62714, 62829, 62942, 63053, 63162, 63268, 63371, 63473, 63571, 63668, 63762, 63854, 63943, 64030, 64114, 64197, 64276, 64353, 64428, 64501, 64571, 64638, 64703, 64766, 64826, 64884, 64939, 64992, 65043, 65091, 65136, 65179, 65220, 65258, 65294, 65327, 65358, 65386, 65412, 65436, 65457, 65475, 65491, 65505, 65516, 65524, 65531, 65534, 65536},
    "\024\000\000\000\001\000\000\000\002\000\000\000\002\000\000\000\003\000"
        "\000\000\002",    NFS4PI(/* g_rt_max_handles */
    NFS4D(0x5c6c8c)),
    {0},    /* g_rt_handle_table */
    "\000\000\000\000\000\000\000\200\001\002\004\010\020 @\200",    /* g_rt_handle_count */
    14336,
    NFS4PI(0),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\030\000"
        "\030\000\000\000\000\020 \000 \017 \000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\004\010\017\030\001\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\020"
        "\000\000\000\000\000\000\000\000\000\000\020\001\004\010\000 \017\030",
    {0, 1},
    NFS4PI((unsigned char *)NFS4D(0xa1133c)),
    NFS4PIA({((void *)img_copy_row4),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_4_to_16),
        ((void *)pix_row_4_to_16),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_4_to_16),
        ((void *)pix_row_pack_8_to_4),
        ((void *)img_copy_row8),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_8_to_24_pal),
        ((void *)pix_row_8_to_32_pal),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_1555_to_565),
        ((void *)pix_row_1555_to_565),
        ((void *)img_copy_row16),
        ((void *)pix_row_1555_to_565),
        ((void *)pix_row_1555_to_565),
        ((void *)pix_row_1555_to_8888_keyed),
        ((void *)pix_row_1555_to_8888_keyed),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_565_to_8),
        ((void *)pix_row_565_to_8),
        ((void *)pix_row_565_to_1555),
        ((void *)img_copy_row16),
        ((void *)pix_row_565_to_24),
        ((void *)pix_row_565_to_8888_keyed),
        ((void *)pix_row_1555_to_4444_keyed),
        ((void *)pix_row_565_to_1555),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_copy_24),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_8888_to_565_keyed),
        ((void *)pix_row_8888_to_565_keyed),
        ((void *)pix_row_8888_to_1555_keyed),
        ((void *)pix_row_8888_to_565_keyed),
        ((void *)pix_row_32_to_24),
        ((void *)img_copy_row32),
        ((void *)pix_row_8888_to_4444),
        ((void *)pix_row_8888_to_1555_keyed),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)img_copy_row16),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)img_copy_row16)}),
    NFS4PIA({((void *)img_copy_row4),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_4_to_16),
        ((void *)pix_row_4_to_16),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_unpack_4_to_8),
        ((void *)pix_row_4_to_16),
        ((void *)pix_row_pack_8_to_4),
        ((void *)img_copy_row8),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_8_to_24_pal),
        ((void *)pix_row_8_to_32_pal),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_8_to_16_pal),
        ((void *)pix_row_1555_to_565),
        ((void *)pix_row_1555_to_565),
        ((void *)img_copy_row16),
        ((void *)pix_row_1555_to_565),
        ((void *)pix_row_1555_to_565),
        ((void *)pix_row_1555_to_8888_keyed),
        ((void *)pix_row_1555_to_8888_keyed),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_565_to_8),
        ((void *)pix_row_565_to_8),
        ((void *)pix_row_565_to_1555),
        ((void *)img_copy_row16),
        ((void *)pix_row_565_to_24),
        ((void *)pix_row_565_to_8888_keyed),
        ((void *)pix_row_1555_to_4444_keyed),
        ((void *)pix_row_565_to_1555),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_copy_24),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_24_to_8888),
        ((void *)pix_row_8888_to_565),
        ((void *)pix_row_8888_to_565),
        ((void *)pix_row_8888_to_1555),
        ((void *)pix_row_8888_to_565),
        ((void *)pix_row_32_to_24),
        ((void *)img_copy_row32),
        ((void *)pix_row_8888_to_4444),
        ((void *)pix_row_8888_to_1555),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_4444_to_8888),
        ((void *)img_copy_row16),
        ((void *)pix_row_4444_to_8888),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)pix_row_swap_rb_1555),
        ((void *)img_copy_row16)}),
    "z{~x{{{~z{~x\177}m~xx~xx}}B{{~x\177}m~}}}}\177}}}xx~x\177}m~}}}}}}m}~~~~"
        "~~~B@\201I\201g\201\224\201\220\201\223\201\225\201f\201i\201j\201\226"
        "\201{\201C\201|\201D\201^\201O\202P\202Q\202R\202S\202T\202U\202V\202W"
        "\202X\202F\201G\201\203\201\201\201\204\201H\201\227\201`\202a\202b\202c"
        "\202d\202e\202f\202g\202h\202i\202j\202k\202l\202m\202n\202o\202p\202q"
        "\202r\202s\202t\202u\202v\202w\202x\202y\202m\201_\201n\201\252\201Q\201"
        "e\201\201\202\202\202\203\202\204\202\205\202\206\202\207\202\210\202"
        "\211\202\212\202\213\202\214\202\215\202\216\202\217\202\220\202\221\202"
        "\222\202\223\202\224\202\225\202\226\202\227\202\230\202\231\202\232\202"
        "o\201b\201p\201`\201\246\201Stack Overflow!\015\012",
    {0},
    0,
    {0},
    {0},
    {0x0U},
    {0x0U},
    NFS4PI(0),
    0,
    0x0U,
    0,
    {0},
    {0},
    {0},
    0,
    NFS4PI(0),
    0x0U,
    0x0U,
    0x0U,
    0x0U,
    1518500250,
    0.5411961078643799,
    1.3065630197525024,
    0.3826834261417389,
    6755399441055744.0,
    {0},
    {0},
    {8192, 5906, 6270, 6967, 8192, 10426, 15137, 29692, 5906, 4258, 4520, 5023, 5906, 7517, 10913, 21407, 6270, 4520, 4799, 5332, 6270, 7980, 11585, 22725, 6967, 5023, 5332, 5925, 6967, 8867, 12873, 25251, 8192, 5906, 6270, 6967, 8192, 10426, 15137, 29692, 10426, 7517, 7980, 8867, 10426, 13270, 19266, 37791, 15137, 10913, 11585, 12873, 15137, 19266, 27969, 54864, 29692, 21407, 22725, 25251, 29692, 37791, 54864, 107619},
    {0, 32, 4, 8, 36, 64, 96, 68, 40, 12, 16, 44, 72, 100, 128, 160, 132, 104, 76, 48, 20, 24, 52, 80, 108, 136, 164, 192, 224, 196, 168, 140, 112, 84, 56, 28, 60, 88, 116, 144, 172, 200, 228, 232, 204, 176, 148, 120, 92, 124, 152, 180, 208, 236, 240, 212, 184, 156, 188, 216, 244, 248, 220, 252, 2147483647, 1431655765, 1073741823, 858993459, 715827882, 613566756, 536870911, 477218588, 429496729, 390451572, 357913941, 330382099, 306783378, 286331153, 268435455, 252645135, 238609294, 226050910, 214748364, 204522252, 195225786, 186737708, 178956970, 171798691, 165191049, 159072862, 153391689, 148102320, 143165576, 138547332, 134217727, 130150524, 126322567, 122713351, 119304647},
    0x1U,
    0,
    0,
    {0},
    NFS4PI(((void *)sess_open)),
    NFS4PI(((void *)sess_close)),
    NFS4PI(((void *)sess_enumerate)),
    NFS4PI(((void *)sess_connect_request)),
    NFS4PI(((void *)sess_query_host)),
    NFS4PI(((void *)sess_create_host)),
    NFS4PI(((void *)sess_set_session_info)),
    NFS4PI(((void *)sess_stop_host)),
    NFS4PI(((void *)sess_resume_host)),
    NFS4PI(((void *)sess_destroy_host)),
    NFS4PI(((void *)sess_join_host)),
    NFS4PI(((void *)sess_remove_member)),
    NFS4PI(((void *)sess_init_timeouts)),
    NFS4PI(((void *)sess_cb_ret0)),
    NFS4PI(((void *)sess_dispatch_packet)),
    NFS4PI(((void *)sess_cb_ret1)),
    NFS4PI(((void *)sess_send_raw)),
    NFS4PIA(0),
    NFS4PIA(0),
    NFS4PI(0),
    NFS4PI(((void *)0x5727c0UL)),
    {0, 49345, 49537, 320, 49921, 960, 640, 49729, 50689, 1728, 1920, 51009, 1280, 50625, 50305, 1088, 52225, 3264, 3456, 52545, 3840, 53185, 52865, 3648, 2560, 51905, 52097, 2880, 51457, 2496, 2176, 51265, 55297, 6336, 6528, 55617, 6912, 56257, 55937, 6720, 7680, 57025, 57217, 8000, 56577, 7616, 7296, 56385, 5120, 54465, 54657, 5440, 55041, 6080, 5760, 54849, 53761, 4800, 4992, 54081, 4352, 53697, 53377, 4160, 61441, 12480, 12672, 61761, 13056, 62401, 62081, 12864, 13824, 63169, 63361, 14144, 62721, 13760, 13440, 62529, 15360, 64705, 64897, 15680, 65281, 16320, 16000, 65089, 64001, 15040, 15232, 64321, 14592, 63937, 63617, 14400, 10240, 59585, 59777, 10560, 60161, 11200, 10880, 59969, 60929, 11968, 12160, 61249, 11520, 60865, 60545, 11328, 58369, 9408, 9600, 58689, 9984, 59329, 59009, 9792, 8704, 58049, 58241, 9024, 57601, 8640, 8320, 57409, 40961, 24768, 24960, 41281, 25344, 41921, 41601, 25152, 26112, 42689, 42881, 26432, 42241, 26048, 25728, 42049, 27648, 44225, 44417, 27968, 44801, 28608, 28288, 44609, 43521, 27328, 27520, 43841, 26880, 43457, 43137, 26688, 30720, 47297, 47489, 31040, 47873, 31680, 31360, 47681, 48641, 32448, 32640, 48961, 32000, 48577, 48257, 31808, 46081, 29888, 30080, 46401, 30464, 47041, 46721, 30272, 29184, 45761, 45953, 29504, 45313, 29120, 28800, 45121, 20480, 37057, 37249, 20800, 37633, 21440, 21120, 37441, 38401, 22208, 22400, 38721, 21760, 38337, 38017, 21568, 39937, 23744, 23936, 40257, 24320, 40897, 40577, 24128, 23040, 39617, 39809, 23360, 39169, 22976, 22656, 38977, 34817, 18624, 18816, 35137, 19200, 35777, 35457, 19008, 19968, 36545, 36737, 20288, 36097, 19904, 19584, 35905, 17408, 33985, 34177, 17728, 34561, 18368, 18048, 34369, 33281, 17088, 17280, 33601, 16640, 33217, 32897, 16448},
    0,
    NFS4PI((char *)NFS4D(0x5aacb0)),
    NFS4PIA({NFS4D(0x5aacb8),
        NFS4D(0x5aacbc),
        NFS4D(0x5aacc0),
        NFS4D(0x5aacc4),
        NFS4D(0x5aaccc),
        NFS4D(0x5aacd0),
        NFS4D(0x5aacd4),
        NFS4D(0x5aacdc),
        NFS4D(0x5aace0),
        NFS4D(0x5aace4),
        NFS4D(0x5aacf0),
        NFS4D(0x5aacf4),
        NFS4D(0x5aacf8),
        NFS4D(0x5aad00),
        NFS4D(0x5aad04),
        NFS4D(0x5aad08),
        NFS4D(0x5aad18),
        NFS4D(0x5aad1c),
        NFS4D(0x5aad20),
        NFS4D(0x5aad2c),
        NFS4D(0x5aad30),
        NFS4D(0x5aad34),
        NFS4D(0x5aad2c),
        NFS4D(0x5aad30),
        NFS4D(0x5aad44),
        NFS4D(0x5aad4c),
        NFS4D(0x5aad50),
        NFS4D(0x5aad54),
        NFS4D(0x5aad60),
        NFS4D(0x5aad64),
        NFS4D(0x5aad68),
        NFS4D(0x5aad78),
        NFS4D(0x5aad80),
        NFS4D(0x5aad84),
        NFS4D(0x5aad94),
        NFS4D(0x5aad9c),
        NFS4D(0x5aada0),
        NFS4D(0x5aadb4),
        NFS4D(0x5aadbc),
        NFS4D(0x5aadc0),
        NFS4D(0x5aadd4),
        NFS4D(0x5aaddc),
        NFS4D(0x5aade0),
        NFS4D(0x5aadf8),
        NFS4D(0x5aae00),
        NFS4D(0x5aae04),
        NFS4D(0x5aae14),
        NFS4D(0x5aae1c),
        NFS4D(0x5aae20),
        NFS4D(0x5aae34),
        NFS4D(0x5aae3c),
        NFS4D(0x5aae40),
        NFS4D(0x5aae54),
        NFS4D(0x5aae5c),
        NFS4D(0x5aae60),
        NFS4D(0x5aae78),
        NFS4D(0x5aae80),
        NFS4D(0x5aae84),
        NFS4D(0x5aae94),
        NFS4D(0x5aae9c)}),
    NFS4PI(0),
    NFS4PI(0),
    20,
    0,
    0,
    NFS4PI(0),
    NFS4PI(0),
    {300, 600, 1200, 1800, 2000, 2400, 3600, 4800, 7200, 9600, 14400, 19200, 28800, 57600, 115200, 230400},
    1,
    "\005",
    NFS4PI(((void *)pktlink_open)),
    NFS4PI(((void *)pktlink_send)),
    NFS4PI(((void *)pktlink_can_send)),
    NFS4PI(((void *)pktlink_keepalive_tick)),
    NFS4PI(((void *)pktlink_close)),
    1,
    {0},
    NFS4PI(((void *)pktrel_open)),
    NFS4PI(((void *)pktrel_send)),
    NFS4PI(((void *)pktrel_can_send)),
    NFS4PI(((void *)pktrel_keepalive_tick)),
    NFS4PI(((void *)pktrel_close)),
    NFS4PI(((void *)pal_nop)),
    NFS4PI(((void *)pal_nop)),
    NFS4PI(((void *)pal_nop)),
    "\000\000\000\000\000\000\000\0000123456789abcdef\000\000\000\000\001\000"
        "\000\000\000\000\001\0000123456789abcdefghijklmnopqrstuvwxyz",
    NFS4PI(((void *)0x578960UL)),
    NFS4PI(((void *)0x578960UL)),
    "0123456789abcdefghijklmnopqrstuvwxyz\000\000\000\0000123456789abcdefghij"
        "klmnopqrstuvwxyz",
    NFS4PI(((void *)0x579250UL)),
    NFS4PI(((void *)0x579250UL)),
    {4735},
    "\200\200\200\200\200\200\200\200",
    {0.007874014787375927},
    {0x0U},
    0x0U,
    0x0U,
    {0x0U},
    "\000\000\000\000\000\000p\077\000\000\346\077\000\000\304\077",
    "\000\000\000\000\000\000\000\000\000\000P\277\000\000\134\277",
    {0, 15728640, 30211888, 25755428},
    {0, 240, -13631028, -14417528},
    {0},
    {0},
    0.0,
    "\000\000@\077",
    "\000\000@\077",
    0.0,
    {0},
    {0},
    "\000\000\000\077",
    "\000\000\000\077",
    "\232\231\031\077",
    "\232\231\031\077",
    "\000\001\002\003\004\005\006\007\010\011\012\013\014\015\016\017\020\021"
        "\022\023\024\025\026\027\030\031\032\033\034\035\036\037 !\042#$%&'()*+,"
        "-./0123456789:;<=>\077@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\134]^_`abcdefghijklmn"
        "opqrstuvwxyz{|}~\177\200\201\202\203\204\205\206\207\210\211\212\213\214"
        "\215\216\217\220\221\222\223\224\225\226\227\230\231\232\233\234\235\236"
        "\237\240\241\242\243\244\245\246\247\250\251\252\253\254\255\256\257\260"
        "\261\262\263\264\265\266\267\270\271\272\273\274\275\276\277\300\301\302"
        "\303\304\305\306\307\310\311\312\313\314\315\316\317\320\321\322\323\324"
        "\325\326\327\330\331\332\333\334\335\336\337\340\341\342\343\344\345\346"
        "\347\350\351\352\353\354\355\356\357\360\361\362\363\364\365\366\367\370"
        "\371\372\373\374\375\376\377\000\000\000\000\000\000\000\000\002\000\000"
        "\000\001\000\000\000\003\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000"
        "\000\005\000\000\000\011\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000EST\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000EDT",
    NFS4PI(NFS4D(0x5c7cf8)),
    NFS4PI(NFS4D(0x5c7d79)),
    "PF\000\000\001\000\000\000\020\016\000\000\001\000\000\000\000\000\000"
        "\000$_RTARCTOR$$\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\020\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\001\002\004\010\020 @\200\376\375\373\367\357"
        "\337\277\177\001",
    0xf4U,
    NFS4PIA({((void *)plat_call_timer_dispatch),
        ((void *)win_get_hwnd),
        ((void *)win_msg_handler_set),
        ((void *)win_msg_handler_find),
        ((void *)plat_com_set_interface),
        ((void *)plat_lock_toggle),
        ((void *)plat_output_message),
        ((void *)plat_call_mode2_handler)}),
    0,
    {0},
    NFS4PI(0),
    "\377\377\377\377",
    "\377\377\377\377\001\000\000\000\377\377\377\377\002\000\000\000\377\377"
        "\377\377\001\000\000\000\377\377\377\377\002\000\000\000\035\000\000\300"
        "\002\000\000\000:\001\000\300\002\000\000\000\005\000\000\300\002\000"
        "\000\000:\001\000\300\002\000\000\000:\001\000\300\001\000\000\000\377"
        "\377\377\377\001\000\000\000\377\377\377\377\001\000\000\000\377\377\377"
        "\377\002\000\000\000\224\000\000\300\001\000\000\000\225\000\000\300\000"
        "\000\000\000\001",
    {0},
    1.0,
    1.5257999621098861e-05,
    {0},
    {0},
    1.0,
    1.5257999621098861e-05,
    {0},
    {0},
    NFS4PI(NFS4D(0x5ab568)),
    NFS4PI(NFS4D(0x5ab56d)),
    NFS4PI(NFS4D(0x5ab572)),
    NFS4PI(NFS4D(0x5ab577)),
    NFS4PI(NFS4D(0x5ab57b)),
    NFS4PI(NFS4D(0x5ab580)),
    NFS4PI(NFS4D(0x5ab585)),
    NFS4PI(NFS4D(0x5ab589)),
    NFS4PI(NFS4D(0x5ab58f)),
    NFS4PI(NFS4D(0x5ab594)),
    NFS4PI(NFS4D(0x5ab598)),
    NFS4PI(NFS4D(0x5ab59e)),
    NFS4PI(NFS4D(0x5ab5a4)),
    NFS4PI(NFS4D(0x5ab5aa)),
    NFS4PI(NFS4D(0x5ab5af)),
    NFS4PI(NFS4D(0x5ab5b5)),
    NFS4PI(NFS4D(0x5ab5b9)),
    NFS4PI(NFS4D(0x5ab5bd)),
    NFS4PI(NFS4D(0x5ab5c1)),
    NFS4PI(NFS4D(0x5ab5c4)),
    NFS4PI(NFS4D(0x5ab5c7)),
    NFS4PI(NFS4D(0x5ab5ca)),
    NFS4PI(NFS4D(0x5ab5ce)),
    NFS4PI(((void *)0x5896f4UL)),
    NFS4PI(((void *)0x5897e0UL)),
    NFS4PI(((void *)0x587510UL)),
    NFS4PI(((void *)0x587578UL)),
    {0},
    {0x0U, 0x1U, 0x3U, 0x7U, 0xfU, 0x1fU, 0x3fU, 0x7fU, 0xffU},
    {0.0, -0.9967759847640991, -0.990327000617981, -0.983879029750824, -0.9774309992790222, -0.970982015132904, -0.9645339846611023, -0.9580850005149841, -0.9516370296478271, -0.9307540059089661, -0.9049599766731262, -0.8791670203208923, -0.8533729910850525, -0.8275790214538574, -0.8017860054969788, -0.7759919762611389},
    {-0.7501980066299438, -0.7244049906730652, -0.6986110210418701, -0.6706349849700928, -0.619047999382019, -0.5674600005149841, -0.5158730149269104, -0.4642859995365143, -0.41269800066947937, -0.36111098527908325, -0.3095239996910095, -0.2579370141029358, -0.20634900033473969, -0.15476199984550476, -0.10317499935626984, -0.051587000489234924, 0.0, 0.051587000489234924, 0.10317499935626984, 0.15476199984550476, 0.20634900033473969, 0.2579370141029358, 0.3095239996910095, 0.36111098527908325, 0.41269800066947937, 0.4642859995365143, 0.5158730149269104, 0.5674600005149841, 0.619047999382019, 0.6706349849700928, 0.6986110210418701, 0.7244049906730652, 0.7501980066299438, 0.7759919762611389, 0.8017860054969788, 0.8275790214538574, 0.8533729910850525, 0.8791670203208923, 0.9049599766731262, 0.9307540059089661, 0.9516370296478271, 0.9580850005149841, 0.9645339846611023, 0.970982015132904, 0.9774309992790222, 0.983879029750824, 0.990327000617981, 0.9967759847640991},
    "\004\006\005\011\004\006\005\015\004\006\005\012\004\006\005\021\004\006"
        "\005\011\004\006\005\016\004\006\005\012\004\006\005\025\004\006\005\011"
        "\004\006\005\015\004\006\005\012\004\006\005\022\004\006\005\011\004\006"
        "\005\016\004\006\005\012\004\006\005\031\004\006\005\011\004\006\005\015"
        "\004\006\005\012\004\006\005\021\004\006\005\011\004\006\005\016\004\006"
        "\005\012\004\006\005\026\004\006\005\011\004\006\005\015\004\006\005\012"
        "\004\006\005\022\004\006\005\011\004\006\005\016\004\006\005\012\004\006"
        "\005\000\004\006\005\011\004\006\005\015\004\006\005\012\004\006\005\021"
        "\004\006\005\011\004\006\005\016\004\006\005\012\004\006\005\025\004\006"
        "\005\011\004\006\005\015\004\006\005\012\004\006\005\022\004\006\005\011"
        "\004\006\005\016\004\006\005\012\004\006\005\032\004\006\005\011\004\006"
        "\005\015\004\006\005\012\004\006\005\021\004\006\005\011\004\006\005\016"
        "\004\006\005\012\004\006\005\026\004\006\005\011\004\006\005\015\004\006"
        "\005\012\004\006\005\022\004\006\005\011\004\006\005\016\004\006\005\012"
        "\004\006\005\002\004\013\007\017\004\014\010\023\004\013\007\020\004\014"
        "\010\027\004\013\007\017\004\014\010\024\004\013\007\020\004\014\010\033"
        "\004\013\007\017\004\014\010\023\004\013\007\020\004\014\010\030\004\013"
        "\007\017\004\014\010\024\004\013\007\020\004\014\010\001\004\013\007\017"
        "\004\014\010\023\004\013\007\020\004\014\010\027\004\013\007\017\004\014"
        "\010\024\004\013\007\020\004\014\010\034\004\013\007\017\004\014\010\023"
        "\004\013\007\020\004\014\010\030\004\013\007\017\004\014\010\024\004\013"
        "\007\020\004\014\010\003\004\013\007\017\004\014\010\023\004\013\007\020"
        "\004\014\010\027\004\013\007\017\004\014\010\024\004\013\007\020\004\014"
        "\010\033\004\013\007\017\004\014\010\023\004\013\007\020\004\014\010\030"
        "\004\013\007\017\004\014\010\024\004\013\007\020\004\014\010\001\004\013"
        "\007\017\004\014\010\023\004\013\007\020\004\014\010\027\004\013\007\017"
        "\004\014\010\024\004\013\007\020\004\014\010\034\004\013\007\017\004\014"
        "\010\023\004\013\007\020\004\014\010\030\004\013\007\017\004\014\010\024"
        "\004\013\007\020\004\014\010\003",
    {1, 8, 0, 1, 7, 0, 0, 8, 0, 0, 7, 0, 0, 2, 0, 0, 2, -1082130432, 0, 2, 1065353216, 0, 3, -1082130432, 0, 3, 1065353216, 1, 4, -1073741824, 1, 4, 1073741824, 1, 3, -1073741824, 1, 3, 1073741824, 1, 5, -1069547520, 1, 5, 1077936128, 1, 4, -1069547520, 1, 4, 1077936128, 1, 6, -1065353216, 1, 6, 1082130432, 1, 5, -1065353216, 1, 5, 1082130432, 1, 7, -1063256064, 1, 7, 1084227584, 1, 6, -1063256064, 1, 6, 1084227584, 1, 8, -1061158912, 1, 8, 1086324736, 1, 7, -1061158912, 1, 7, 1086324736},
    NFS4PI(NFS4D(0x5ab634)),
    NFS4PI(NFS4D(0x5ab641)),
    NFS4PI(NFS4D(0x5ab656)),
    NFS4PI(NFS4D(0x5ab66b)),
    NFS4PI(NFS4D(0x5ab681)),
    NFS4PI(NFS4D(0x5ab69c)),
    NFS4PI(((void *)0x589894UL)),
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
        "\000\000\000\000\000\000\000\000\000\000\000\010\010\010\010\010\010\010"
        "\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010"
        "\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010"
        "\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010\010"
        "\010\010\000\010\014\014\014\014\014\014\014\014\014\014\014\014\014\014"
        "\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\010"
        "\012\012\012\012\012\011\011\011\011\011\011\011\011\011\011\011\011\011"
        "\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011"
        "\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011\011"
        "\011\011\011\011\011\011\011\011\011\014\014\014\014\014\014\014\014\014"
        "\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014"
        "\014\014\000\000\000\000\000@",
    NFS4PI(((void *)netmenu_set_flag_ptr)),
    "\000 ",
    NFS4PI(((void *)0x562b50UL)),
    "\000 ",
    NFS4PI(((void *)0x547149UL)),
    "\000\001",
    NFS4PI(((void *)0x547172UL)),
    "\000\002",
    NFS4PI(((void *)0x56374cUL)),
    "\000 ",
    NFS4PI(((void *)0x56ea00UL)),
    "\000\012",
    NFS4PI(((void *)0x573760UL)),
    "\000\013",
    NFS4PI(((void *)0x55a4f4UL)),
    "\000 ",
    NFS4PI(((void *)0x56ce40UL)),
    "\000 ",
    NFS4PI(((void *)0x57f9b8UL)),
    "\000 ",
    NFS4PI(((void *)0x578af0UL)),
    "\000\003",
    NFS4PI(((void *)0x579280UL)),
    "\000 ",
    NFS4PI(((void *)0x5816c0UL)),
    "\000\001",
    NFS4PI(((void *)0x547173UL)),
    "\000 ",
    NFS4PI(((void *)0x56eaa0UL)),
    "\000`",
    NFS4PI(((void *)0x559858UL)),
    "\000 ",
    NFS4PI(((void *)0x560de0UL)),
    "\000\037",
    NFS4PI(((void *)0x56983cUL)),
    "\000 ",
    NFS4PI(((void *)0x57fa9cUL)),
    "\000\012",
    NFS4PI(((void *)0x57811cUL)),
    {0},
    "`+\035o\240\325\317\021\277\307DEST",
    "\202\346DY.\311\317\021\277\307DEST\000\000 \034T\0233\216\320\021\232"
        "\320\000\240\311\240n5!\034T\0233\216\320\021\232\320\000\240\311\240n5+"
        "\034T\0233\216\320\021\232\320\000\240\311\240n5\042\034T\0233\216\320"
        "\021\232\320\000\240\311\240n5#\034T\0233\216\320\021\232\320\000\240"
        "\311\240n5$\034T\0233\216\320\021\232\320\000\240\311\240n5%\034T\0233"
        "\216\320\021\232\320\000\240\311\240n5&\034T\0233\216\320\021\232\320"
        "\000\240\311\240n5'\034T\0233\216\320\021\232\320\000\240\311\240n5(\034"
        "T\0233\216\320\021\232\320\000\240\311\240n5)\034T\0233\216\320\021\232"
        "\320\000\240\311\240n5*\034T\0233\216\320\021\232\320\000\240\311\240n5",
    "\340\363\246\263C+\317\021\242\336\000\252\000\2713V",
    "\000N\004\332\262i\320\021\241\325\000\252\000\270\337\273\342\002m\243"
        "\363\311\317\021\277\307DEST\000\000\341\002m\243\363\311\317\021\277"
        "\307DEST\000\000\340\002m\243\363\311\317\021\277\307DEST",
    "\205X\200W\354n\317\021\224A\250#\003\301\016'\362\002m\243\363\311\317"
        "\021\277\307DEST\000\000\344\002m\243\363\311\317\021\277\307DEST\000"
        "\000\343\002m\243\363\311\317\021\277\307DEST\000\000\365\002m\243\363"
        "\311\317\021\277\307DEST\000\000\364\002m\243\363\311\317\021\277\307DES"
        "T",
    "TAPI32.DLL",
    "lineAccept\000\000lineAddProvider\000lineAddProviderA\000\000\000\000lin"
        "eAddProviderW\000\000\000\000lineAddToConference\000lineAgentSpecific",
    "lineAnswer",
    "lineBlindTransfer\000\000\000lineBlindTransferA\000\000lineBlindTransfer"
        "W",
    "lineClose\000\000\000lineCompleteCall\000\000\000\000lineCompleteTransfe"
        "r\000\000\000\000lineConfigDialog\000\000\000\000lineConfigDialogA\000"
        "\000\000lineConfigDialogW\000\000\000lineConfigDialogEdit\000\000\000"
        "\000lineConfigDialogEditA\000\000\000lineConfigDialogEditW\000\000\000li"
        "neConfigProvider",
    "lineDeallocateCall\000\000lineDevSpecific\000lineDevSpecificFeature\000"
        "\000lineDial\000\000\000\000lineDialA\000\000\000lineDialW",
    "lineDrop\000\000\000\000lineForward\000lineForwardA\000\000\000\000lineF"
        "orwardW\000\000\000\000lineGatherDigits\000\000\000\000lineGatherDigitsA"
        "\000\000\000lineGatherDigitsW\000\000\000lineGenerateDigits\000\000lineG"
        "enerateDigitsA\000lineGenerateDigitsW\000lineGenerateTone\000\000\000"
        "\000lineGetAddressCaps\000\000lineGetAddressCapsA\000lineGetAddressCapsW"
        "\000lineGetAddressID\000\000\000\000lineGetAddressIDA\000\000\000lineGet"
        "AddressIDW\000\000\000lineGetAddressStatus\000\000\000\000lineGetAddress"
        "StatusA\000\000\000lineGetAddressStatusW\000\000\000lineGetAgentActivity"
        "ListA\000\000\000lineGetAgentActivityListW\000\000\000lineGetAgentCapsA"
        "\000\000\000lineGetAgentCapsW\000\000\000lineGetAgentGroupListA\000\000l"
        "ineGetAgentGroupListW\000\000lineGetAgentStatusA\000lineGetAgentStatusW"
        "\000lineGetAppPriority\000\000lineGetAppPriorityA\000lineGetAppPriorityW"
        "\000lineGetCallInfo\000lineGetCallInfoA\000\000\000\000lineGetCallInfoW"
        "\000\000\000\000lineGetCallStatus\000\000\000lineGetConfRelatedCalls\000"
        "lineGetCountry\000\000lineGetCountryA\000lineGetCountryW",
    "lineGetDevCaps\000\000lineGetDevCapsA\000lineGetDevCapsW",
    "lineGetDevConfig\000\000\000\000lineGetDevConfigA\000\000\000lineGetDevC"
        "onfigW\000\000\000lineGetNewCalls\000lineGetIcon\000lineGetIconA\000\000"
        "\000\000lineGetIconW",
    "lineGetID\000\000\000lineGetIDA\000\000lineGetIDW",
    "lineGetLineDevStatus\000\000\000\000lineGetLineDevStatusA\000\000\000lin"
        "eGetLineDevStatusW\000\000\000lineGetMessage\000\000lineGetNumRings\000l"
        "ineGetProviderList\000lineGetProviderListA\000\000\000\000lineGetProvide"
        "rListW\000\000\000\000lineGetRequest\000\000lineGetRequestA\000lineGetRe"
        "questW\000lineGetStatusMessages\000\000\000lineGetTranslateCaps\000\000"
        "\000\000lineGetTranslateCapsA\000\000\000lineGetTranslateCapsW\000\000"
        "\000lineHandoff\000lineHandoffA\000\000\000\000lineHandoffW\000\000\000"
        "\000lineHold",
    "lineInitialize",
    "lineInitializeExA\000\000\000lineInitializeExW",
    "lineMakeCall\000\000\000\000lineMakeCallA\000\000\000lineMakeCallW\000"
        "\000\000lineMonitorDigits\000\000\000lineMonitorMedia\000\000\000\000lin"
        "eMonitorTones",
    "lineNegotiateAPIVersion\000lineNegotiateExtVersion",
    "lineOpen\000\000\000\000lineOpenA\000\000\000lineOpenW\000\000\000linePa"
        "rk\000\000\000\000lineParkA\000\000\000lineParkW\000\000\000linePickup"
        "\000\000linePickupA\000linePickupW\000linePrepareAddToConference\000\000"
        "linePrepareAddToConferenceA\000linePrepareAddToConferenceW\000lineProxyM"
        "essage\000\000\000\000lineProxyResponse\000\000\000lineRedirect\000\000"
        "\000\000lineRedirectA\000\000\000lineRedirectW\000\000\000lineRegisterRe"
        "questRecipient\000\000\000\000lineReleaseUserUserInfo\000lineRemoveFromC"
        "onference\000\000\000\000lineRemoveProvider\000\000lineSecureCall\000"
        "\000lineSendUserUserInfo\000\000\000\000lineSetAgentActivity\000\000\000"
        "\000lineSetAgentGroup\000\000\000lineSetAgentState\000\000\000lineSetApp"
        "Priority\000\000lineSetAppPriorityA\000lineSetAppPriorityW\000lineSetApp"
        "Specific\000\000lineSetCallData\000lineSetCallParams\000\000\000lineSetC"
        "allPrivilege\000\000\000\000lineSetCallQualityOfService\000lineSetCallTr"
        "eatment\000\000\000\000lineSetCurrentLocation",
    "lineSetDevConfig",
    "lineSetDevConfigA\000\000\000lineSetDevConfigW\000\000\000lineSetLineDev"
        "Status\000\000\000\000lineSetMediaControl\000lineSetMediaMode\000\000"
        "\000\000lineSetNumRings",
    "lineSetStatusMessages\000\000\000lineSetTerminal\000lineSetTollList\000l"
        "ineSetTollListA\000\000\000\000lineSetTollListW\000\000\000\000lineSetup"
        "Conference\000lineSetupConferenceA\000\000\000\000lineSetupConferenceW"
        "\000\000\000\000lineSetupTransfer\000\000\000lineSetupTransferA\000\000l"
        "ineSetupTransferW",
    "lineShutdown\000\000\000\000lineSwapHold",
    "lineTranslateAddress\000\000\000\000lineTranslateAddressA\000\000\000lin"
        "eTranslateAddressW\000\000\000lineTranslateDialog\000lineTranslateDialog"
        "A\000\000\000\000lineTranslateDialogW\000\000\000\000lineUncompleteCall"
        "\000\000lineUnhold\000\000lineUnpark\000\000lineUnparkA\000lineUnparkW"
        "\000phoneClose\000\000phoneConfigDialog\000\000\000phoneConfigDialogA"
        "\000\000phoneConfigDialogW\000\000phoneDevSpecific\000\000\000\000phoneG"
        "etButtonInfo\000\000phoneGetButtonInfoA\000phoneGetButtonInfoW\000phoneG"
        "etData\000\000\000\000phoneGetDevCaps\000phoneGetDevCapsA\000\000\000"
        "\000phoneGetDevCapsW\000\000\000\000phoneGetDisplay\000phoneGetGain\000"
        "\000\000\000phoneGetHookSwitch\000\000phoneGetIcon\000\000\000\000phoneG"
        "etIconA\000\000\000phoneGetIconW\000\000\000phoneGetID\000\000phoneGetID"
        "A\000phoneGetIDW\000phoneGetLamp\000\000\000\000phoneGetMessage\000phone"
        "GetRing\000\000\000\000phoneGetStatus\000\000phoneGetStatusA\000phoneGet"
        "StatusW\000phoneGetStatusMessages\000\000phoneGetVolume\000\000phoneInit"
        "ialize\000phoneInitializeExA\000\000phoneInitializeExW\000\000phoneNegot"
        "iateAPIVersion\000\000\000\000phoneNegotiateExtVersion\000\000\000\000ph"
        "oneOpen\000\000\000phoneSetButtonInfo\000\000phoneSetButtonInfoA\000phon"
        "eSetButtonInfoW\000phoneSetData\000\000\000\000phoneSetDisplay\000phoneS"
        "etGain\000\000\000\000phoneSetHookSwitch\000\000phoneSetLamp\000\000\000"
        "\000phoneSetRing\000\000\000\000phoneSetStatusMessages\000\000phoneSetVo"
        "lume\000\000phoneShutdown\000\000\000tapiGetLocationInfo\000tapiGetLocat"
        "ionInfoA\000\000\000\000tapiGetLocationInfoW\000\000\000\000tapiRequestD"
        "rop\000tapiRequestMakeCall\000tapiRequestMakeCallA\000\000\000\000tapiRe"
        "questMakeCallW\000\000\000\000tapiRequestMediaCall\000\000\000\000tapiRe"
        "questMediaCallA\000\000\000tapiRequestMediaCallW",
    "\000\000\000\000\000\000\360\077\000\000\000\000\000\000\360\277",
    NFS4PIA({((void *)0x579460UL),
        ((void *)0x57946bUL),
        ((void *)0x579478UL),
        ((void *)0x57948bUL),
        ((void *)0x5794a0UL),
        ((void *)0x5794b3UL),
        ((void *)0x5794c8UL),
        ((void *)0x5794dbUL)}),
    "5\302h!\242\332\017\311\000@",
    "5\302h!\242\332\017\311\377\077",
    "\000\000\200A",
    "\000\000\200=",
    "\250\252\252\252\252\252\252\252\375\277",
    "n-\314\314\314\314\314\314\374\077",
    "\222H\371A\222$I\222\374\277",
    "\222\305\354\315\2278\216\343\373\077",
    "\335]b\301{\301-\272\373\277",
    "TH\216\307\307w\200\234\373\077",
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\0007N\357g"
        "\271\335\252\377\372\077\000\000\000\000\000\0003n{a\325\324\255\376\373"
        "\077\000\000\000\000\000\0005\021\330r^\332\313\275\374\077\000\000\000"
        "\000\000\000\025\353\006d\311\257\333\372\374\077\000\000\000\000\000"
        "\000j^^\077\270\271\023\233\375\077\000\000\000\000\000\000t\204\367&"
        "\017\312\260\267\375\077\000\000\000\000\000\000\266\345\037a\036v'\323"
        "\375\077\000\000\000\000\000\000E{\332\015+8c\355\375\077\000\000\000"
        "\000\000\000*~\206\331\246\364+\203\376\077\000\000\000\000\000\000\233"
        "\237\365\367^]\000\217\376\077\000\000\000\000\000\000 \332\275q\346\200"
        "/\232\376\077\000\000\000\000\000\000$\011\3674\031}\274\244\376\077\000"
        "\000\000\000\000\000\200\300\330\2648L\254\256\376\077\000\000\000\000"
        "\000\000t\2361\302+>\005\270\376\077\000\000\000\000\000\000AfR\254\270"
        "\205\316\300\376\077\000\000\000\000\000\0005\302h!\242\332\017\311\376"
        "\077\000\000\000\000\000\000\000\001\000\000\004\000\000\007\000\000\012"
        "\000\000\015\000\000\000\000p\077\000\000\210\077\000\000\000_",
    NFS4PIA({((void *)0x58211dUL),
        ((void *)0x582123UL),
        ((void *)0x582128UL),
        ((void *)0x58212eUL),
        ((void *)0x582133UL),
        ((void *)0x582139UL),
        ((void *)0x58213fUL),
        ((void *)0x582145UL),
        ((void *)0x58214bUL),
        ((void *)0x582167UL),
        ((void *)0x58216cUL),
        ((void *)0x582182UL),
        ((void *)0x582187UL),
        ((void *)0x5821a3UL),
        ((void *)0x5821b3UL),
        ((void *)0x5821c7UL),
        ((void *)0x5821d7UL),
        ((void *)0x5821f7UL),
        ((void *)0x5821fcUL),
        ((void *)0x582216UL),
        ((void *)0x58221bUL),
        ((void *)0x58223bUL),
        ((void *)0x58224fUL),
        ((void *)0x582267UL),
        ((void *)0x58227bUL),
        ((void *)0x58229bUL),
        ((void *)0x5822a0UL),
        ((void *)0x5822baUL),
        ((void *)0x5822bfUL),
        ((void *)0x5822dfUL),
        ((void *)0x5822f3UL),
        ((void *)0x58230bUL),
        ((void *)0x58231fUL),
        ((void *)0x58233fUL),
        ((void *)0x582344UL),
        ((void *)0x58235eUL),
        ((void *)0x582363UL),
        ((void *)0x582383UL),
        ((void *)0x582397UL),
        ((void *)0x5823afUL),
        ((void *)0x5823c3UL),
        ((void *)0x5823e3UL),
        ((void *)0x5823e8UL),
        ((void *)0x582402UL),
        ((void *)0x582407UL),
        ((void *)0x582427UL),
        ((void *)0x58243bUL),
        ((void *)0x582453UL),
        ((void *)0x582467UL),
        ((void *)0x582487UL),
        ((void *)0x58248cUL),
        ((void *)0x5824a6UL),
        ((void *)0x5824abUL),
        ((void *)0x5824cbUL),
        ((void *)0x5824dfUL),
        ((void *)0x5824f7UL),
        ((void *)0x58250bUL),
        ((void *)0x58252bUL),
        ((void *)0x582530UL),
        ((void *)0x58254aUL),
        ((void *)0x58254fUL),
        ((void *)0x58256fUL),
        ((void *)0x582583UL),
        ((void *)0x58259bUL)}),
    {0},
    {0},
    0,
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    0,
    {0},
    {0},
    {0},
    {0},
    0,
    {0},
    {0},
    {0},
    {0},
    /* the .bss, 0x5cb000-0xa1e400, is only in the block */
};
