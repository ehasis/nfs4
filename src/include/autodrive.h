/* autodrive.h: the game's AI drives the player's car (spec A02, src/runtime/autodrive.c). */
#ifndef AUTODRIVE_H
#define AUTODRIVE_H

/* seg141 replay_record_player_input, after ctrlpoll_fetch_remote_state: may replace the player's input bytes */
void autodrive_input(int player);

/* seg036 carsetup_set_update_callbacks, at its end (car: Car *) */
void autodrive_car_setup(void *car);

/* the platform: 0 off, 1 the car is an AI racer, 2 the AI plans and a controller drives (spec A02) */
void autodrive_set_mode(int mode);
int autodrive_get_mode(void);
/* any thread (the SDL key Pause/Break): the driver off if on, on (the configured mode, else 2) if off; done by the
   game's thread at the player's next tick */
void autodrive_toggle(void);
/* the controller of mode 2, "name=value;..." (autodrive.c, ad_tune) */
void autodrive_tune(const char *spec);
void autodrive_set_probe(int on);       /* headless: the probe of spec A02 T01 */

/* one line in the platform's log (headless.c: nfs4_headless.log; sdl_plat.c: nfs4_sdl.log) */
void autodrive_log(const char *fmt, ...);

#endif
