/* seg439: CRC16 used by the packet-framing modules. */
#include "nfs4.h"


/* table-driven reflected CRC16, seed 0xfbea, over len bytes */
/* 0x574a60 */
unsigned int crc16_calc(unsigned char *buf, int len)
{
    unsigned char *end = buf + len;
    unsigned int crc = 0xfbea;

    for (; buf < end; buf++)
        crc = (crc >> 8) ^ (&crc16_table)[(crc & 0xff) ^ *buf];
    return crc;
}
