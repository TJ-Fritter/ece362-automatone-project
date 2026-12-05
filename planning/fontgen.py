
import pygame as pg


r"""
NUL     SPACE   @       `
SOH     !       A       a
STX     "       B       b
ETX     #       C       c
EOT     $       D       d
ENQ     %       E       e
ACK     &       F       f
BEL     '       G       g
BS      (       H       h
HT      )       I       i
LF      *       J       j
VT      +       K       k
FF      ,       L       l
CR      -       M       m
SO      .       N       n
SI      /       O       o
DLE     0       P       p
DC1     1       Q       q
DC2     2       R       r
DC3     3       S       s
DC4     4       T       t
NAK     5       U       u
SYN     6       V       v
ETB     7       W       w
CAN     8       X       x
EM      9       Y       y
SUB     :       Z       z
ESC     ;       [       {
FS      <       \       |
GS      =       ]       }
RS      >       ^       ~
US      ?       _       DEL
"""
OUTPUTFILE = "include/font.h"
FONT = BOLDFONT = LARGEFONT = "dejavusansmono"
pg.font.init()

if not pg.font.match_font(FONT):
    FONT = "Arial"
    print("Font not found")

f24w = []
f24 = 0
n = 0
for c in " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~":
    x = 1
    while True:
        f = pg.font.SysFont(FONT, x)
        if f.size(c)[1] > 24:
            f = pg.font.SysFont(FONT, x-1)
            s = f.render(c, False, pg.Color(255, 255, 255), pg.Color(0, 0, 0))
            s0 = pg.Surface((s.get_width(), 24))
            s0.blit(s, (0, 0))
            s = s0
            f24w.append(s.get_width())
            for y in range(s.get_height()):
                for x in range(s.get_width()):
                    if s.get_at((x, y)) == pg.Color(255, 255, 255):
                        f24 |= (1<<n)
                    n += 1
            if y != 23:
                n += x
            break
        x += 1

f28bw = []
f28b = 0
n = 0
for c in " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~":
    x = 1
    while True:
        f = pg.font.SysFont(BOLDFONT, x, True)
        if f.size(c)[1] > 28:
            f = pg.font.SysFont(BOLDFONT, x-1, True)
            s = f.render(c, False, pg.Color(255, 255, 255), pg.Color(0, 0, 0))
            s0 = pg.Surface((s.get_width(), 28))
            s0.blit(s, (0, 0))
            s = s0
            f28bw.append(s.get_width())
            for y in range(s.get_height()):
                for x in range(s.get_width()):
                    if s.get_at((x, y)) == pg.Color(255, 255, 255):
                        f28b |= (1<<n)
                    n += 1
            break
        x += 1

x = 1
while True:
    f = pg.font.SysFont(LARGEFONT, x)
    if sum(f.size(c)[0] for c in "Gb0") > 188:
        x -= 1
        break
    x += 1
f = pg.font.SysFont(LARGEFONT, x)
flw = []
flh = []
for c in " #0123456789ABCDEFGb":
    flw.append(f.size(c)[0])
    flh.append(f.size(c)[1])
flw = max(flw)
flh = max(flh)
fl = 0
n = 0
for c in " #0123456789ABCDEFGb":
    s = f.render(c, False, pg.Color(255, 255, 255), pg.Color(0, 0, 0))
    s0 = pg.Surface((flw, flh))
    s0.blit(s, (0, 0))
    s = s0
    # flw.append(s.get_width())
    for y in range(s.get_height()):
        for x in range(s.get_width()):
            
            if s.get_at((x, y)) == pg.Color(255, 255, 255):
                fl |= (1<<n)
            elif (y > 0 and s.get_at((x, y-1)) == pg.Color(255, 255, 255)
                  or y < s.get_height()-1 and s.get_at((x, y+1)) == pg.Color(255, 255, 255)
                  or x > 0 and s.get_at((x-1, y)) == pg.Color(255, 255, 255)
                  or x < s.get_width()-1 and s.get_at((x+1, y)) == pg.Color(255, 255, 255)):
                fl |= (2<<n)
            n += 2

with open(OUTPUTFILE, "wt") as file:

    file.write("""
#ifndef FONT_9274658291
#define FONT_9274658291

#include "pico/stdlib.h"

/*
FONT and FONT_BOLD
ASCII 32-126
 !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~
FONT_LARGE
ASCII 32, 35, 48-57, 65-90, & 98
 #0123456789ABCDEFGb
*/

const uint8_t FONT_HEIGHT = 24;
const uint8_t FONT_WIDTHS[] = { """)

    file.write(f"{f24w[0]}")
    for x in f24w[1:]:
        file.write(f", {x}")
    
    file.write(""" };
const uint8_t FONT[] = { """)

    file.write(f"0x{f24 & 0xFF:02X}")
    for i in range(1, f24.bit_length() // 8):
        file.write(f", 0x{(f24>>(8*i)) & 0xFF:02X}")
    
    file.write(""" };

const uint8_t FONT_BOLD_HEIGHT = 28;
const uint8_t FONT_BOLD_WIDTHS[] = { """)

    file.write(f"{f28bw[0]}")
    for x in f28bw[1:]:
        file.write(f", {x}")

    file.write(""" };
const uint8_t FONT_BOLD[] = { """)

    file.write(f"0x{f28b & 0xFF:02X}")
    for i in range(1, f28b.bit_length() // 8):
        file.write(f", 0x{(f28b>>(8*i)) & 0xFF:02X}")

    file.write(""" };

const uint8_t FONT_LARGE_HEIGHT = """)

    file.write(f"{flh}")

    file.write(""";
const uint8_t FONT_LARGE_WIDTH = """)

    # file.write(f"{flw[0]}")
    # for x in flw[1:]:
    #     file.write(f", {x}")
    file.write(f"{flw}")

    file.write(""";
const uint8_t FONT_LARGE[] = { """)

    file.write(f"0x{fl & 0xFF:02X}")
    for i in range(1, fl.bit_length() // 8):
        file.write(f", 0x{(fl>>(8*i)) & 0xFF:02X}")

    file.write(""" };

#endif
""")
