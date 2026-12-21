/* seg441: modem AT command layer over the serial port (init, dial, hangup, auto-answer, answer, result parsing). */
#include "nfs4.h"
#include <string.h>
#include <stdlib.h>

/* ---- globals (unnamed in nfs4_globals.h) ---- */
/* {text, alt text, code string} x DAT_5c79a0, 12 bytes each: pointer words of the data block, by their block
   address (PSLOT_DATA: their place in the mirror, spec R09b) */
#define RESULT_TABLE    ((char *)NFS4_BLK(DAT_005c78a8))
#define RES_WORD(a)     (*(char **)PSLOT_DATA(a))
#define RES_TEXT(k)     RES_WORD(RESULT_TABLE + (k) * 12)
#define RES_ALT(k, i)   RES_WORD(RESULT_TABLE + (k) * 12 + (i) * 4)
#define RES_CODE(k)     RES_WORD(RESULT_TABLE + (k) * 12 + 8)

/* modem_init: reset string, then the init string. */
/* 0x574c60 */
void modem_init(int port)
{
    modem_send_init(port, "ATZS7=60S11=55");
}

/* modem_send_init: send cmd, wait for the result, then "ATE1Q0X4" and wait again. Returns the
   result code, or -2 if a command was not echoed. */
/* 0x574c70 */
int modem_send_init(int port, char *cmd)
{
    int r;

    if (modem_send_command(port, cmd, 0) == 0)
        return -2;
    r = modem_wait_response(port, g_timer_rate_hz * 2);
    if (r != 0)
        return r;
    if (modem_send_command(port, "ATE1Q0X4", 0) == 0)
        return -2;
    return modem_wait_response(port, g_timer_rate_hz * 2);
}

/* modem_hangup_574cd0: "ATH0" and wait for the result (2 s); -2 if not echoed. */
/* 0x574cd0 */
int modem_hangup_574cd0(int port)
{
    if (modem_send_command(port, "ATH0", 0) == 0)
        return -2;
    return modem_wait_response(port, g_timer_rate_hz * 2);
}

/* modem_send_atd_number: hang up, then send "ATD"+number without waiting for the result. */
/* 0x574d10 */
void modem_send_atd_number(int port, char *number)
{
    char buf[80];

    modem_hangup_574cd0(port);
    strcpy(buf, "ATD");
    strcat(buf, number);
    modem_send_command(port, buf, 1);
}

/* modem_dial_574d80: hang up, then send prefix + ("T" tone | "P" pulse) + number. */
/* 0x574d80 */
void modem_dial_574d80(int port, char *number, char *prefix, int tone)
{
    char buf[80];

    modem_hangup_574cd0(port);
    strcpy(buf, prefix);
    strcat(buf, tone == 0 ? "P" : "T");
    strcat(buf, number);
    modem_send_command(port, buf, 1);
}

/* modem_send_atd_wait: hang up, send "ATD" and wait for the result (2 s). */
/* 0x574e20 */
void modem_send_atd_wait(int port)
{
    modem_hangup_574cd0(port);
    modem_send_command(port, "ATD", 0);
    modem_wait_response(port, g_timer_rate_hz * 2);
}

/* modem_set_auto_answer: hang up, then "ATS0=1". */
/* 0x574e50 */
void modem_set_auto_answer(int port)
{
    modem_hangup_574cd0(port);
    modem_send_command(port, "ATS0=1", 1);
}

/* modem_answer: write "ATA\r" straight to the serial port. */
/* 0x574e70 */
void modem_answer(int port)
{
    serial_write(port, 4, (unsigned char *)"ATA\r");
}

/* modem_poll_result: short (1/4 s) wait for a result; 0/2/-1 -> 0, other codes below 10 (except 1, 5) -> 4. */
/* 0x574e90 */
int modem_poll_result(int port)
{
    int r = modem_wait_response(port, g_timer_rate_hz / 4);

    if (r == 0 || r == 2 || r == -1)
        return 0;
    if (r != 1 && r != 5 && r < 10)
        return 4;
    return r;
}

/* modem_wait_response: read the modem's reply byte by byte (control chars become '_') and match it
   against the result table (text, then alternate text). Returns the atoi() of the matched entry's
   code string, a numeric result (digits form) clamped to -1/1.., -1 on timeout, -3 on abort. */
/* 0x574ee0 */
int modem_wait_response(int port, int timeout)
{
    char buf[44];
    int deadline, n = 0, isdig, pass, k, v, off;
    char *last = 0, *first = 0;
    unsigned int abort_bit;

    last = buf - 1;
    first = 0;
    if (g_poll_ticks == 0)
        g_poll_ticks = g_timer_rate_hz / 4;
    g_last_msg = 0;
    deadline = g_ticks + timeout;
    for (;;) {
        if (g_ticks >= deadline || g_serial_flag != 0)
            break;
        if (serial_read_timeout(port, 1, (unsigned char *)buf + n, 1) != 0) {
            unsigned char ch = (unsigned char)buf[n];
            last++;
            n++;
            if (ch < 0x20) {
                buf[n - 1] = '_';
                isdig = 0;
            } else if (ch < 0x30 || ch > 0x39) {
                isdig = 0;
            } else {
                isdig = 1;
            }
            if (first == 0 && isdig != 0)
                first = last;
            buf[n] = 0;
            for (pass = 0, off = 0; off < 8; off += 4, pass++) {
                for (k = g_result_count - 1; k >= 0; k--) {
                    if (strstr(buf, RES_WORD(RESULT_TABLE + k * 12 + off)) != 0) {
                        g_result_alt_used = g_result_alt_used | (pass > 0);
                        if (thread_is_current(0) == 0) {
                            thread_sleep(g_poll_ticks);
                        } else if ((int)timer_run_ticks(g_poll_ticks) < 0) {
                            g_serial_flag = 1;
                            return -3;
                        }
                        g_last_msg = RES_TEXT(k);
                        return atoi(RES_CODE(k));
                    }
                }
            }
            if (first != 0 && isdig == 0 && g_result_alt_used != 0) {
                v = atoi(first);
                if (v < 10) {
                    if (v < 0) {
                        v = -1;
                        goto done_numeric;
                    }
                } else {
                    v = 1;
                }
                g_last_msg = RES_TEXT(k);   /* k is -1 here: reads the dword before the table (original quirk) */
done_numeric:
                if (thread_is_current(0) == 0) {
                    thread_sleep(g_poll_ticks);
                } else if ((int)timer_run_ticks(g_poll_ticks) < 0) {
                    g_serial_flag = 1;
                    return -3;
                }
                return v;
            }
        }
        if (thread_is_current(0) != 0) {
            abort_bit = timer_dispatch(0) < 0 ? 1 : 0;
        } else {
            thread_sleep(0);
            abort_bit = 0;
        }
        g_serial_flag |= abort_bit;
        if (n >= 0x29)
            break;
    }
    return g_serial_flag != 0 ? -3 : -1;
}

/* modem_send_command: write cmd + "\r" and wait (1/5 s) until the modem echoes cmd. Commands over
   49 chars are refused. Returns 1 if echoed. */
/* 0x5751a0 */
int modem_send_command(int port, char *cmd, int flush)
{
    int len = (int)strlen(cmd);
    int i, deadline, t;

    g_echo_match = 0;
    if (len > 0x31)
        return 0;
    if (flush != 0)
        serial_flush_tx(port);
    if (g_serial_flag != 0) {
        g_serial_flag = 1;
        return 0;
    }
    t = thread_is_current(0);
    if (t == 0) {
        thread_sleep(g_timer_rate_hz / 10);
    } else if ((int)timer_run_ticks(g_timer_rate_hz / 10) < 0) {
        g_serial_flag = 1;
        return 0;
    }
    serial_flush_rx(port);
    serial_write(port, len, (unsigned char *)cmd);
    serial_write(port, 1, (unsigned char *)"\r");
    i = 0;
    deadline = g_ticks + g_timer_rate_hz / 5;
    while (g_ticks < deadline && g_echo_match == 0 && g_serial_flag == 0) {
        i += serial_read_timeout(port, 1, (unsigned char *)(&g_echo_buf) + i, 1);
        (&g_echo_buf)[i] = 0;
        g_echo_match = strstr((&g_echo_buf), cmd);
    }
    return g_echo_match != 0;
}

/* modem_enter_command_mode: guard time, "+++", guard time, the attention string, then "AT" must be
   answered with OK (0). Returns 1 on success. */
/* 0x5752e0 */
int modem_enter_command_mode(int port)
{
    int t;

    if (g_poll_ticks == 0)
        g_poll_ticks = g_timer_rate_hz / 4;
    if (g_serial_flag != 0) {
        g_serial_flag = 1;
        return 0;
    }
    t = (g_timer_rate_hz * 3) / 2;
    if (thread_is_current(0) == 0) {
        thread_sleep(t);
    } else if ((int)timer_run_ticks(t) < 0) {
        g_serial_flag = 1;
        return 0;
    }
    serial_write(port, 3, (unsigned char *)"+++");
    if (g_serial_flag != 0) {
        g_serial_flag = 1;
        return 0;
    }
    t = (g_timer_rate_hz * 3) / 2;
    if (thread_is_current(0) == 0) {
        thread_sleep(t);
    } else if ((int)timer_run_ticks(t) < 0) {
        g_serial_flag = 1;
        return 0;
    }
    serial_write(port, (int)strlen(g_cmd_attn), (unsigned char *)g_cmd_attn);
    if (g_serial_flag != 0) {
        g_serial_flag = 1;
        return 0;
    }
    if (thread_is_current(0) == 0) {
        thread_sleep(g_poll_ticks);
    } else if ((int)timer_run_ticks(g_poll_ticks) < 0) {
        g_serial_flag = 1;
        return 0;
    }
    serial_flush_rx(port);
    if (modem_send_command(port, "AT", 0) != 0 && modem_wait_response(port, g_timer_rate_hz * 2) == 0)
        return 1;
    return 0;
}

/* modem_send_atm0: "ATM0" (speaker off) and wait for the result (2 s). */
/* 0x575470 */
void modem_send_atm0(int port)
{
    modem_send_command(port, "ATM0", 0);
    modem_wait_response(port, g_timer_rate_hz * 2);
}
