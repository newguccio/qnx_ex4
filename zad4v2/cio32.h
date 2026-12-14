/**************************************************************/
/* cio32.h - modul IP ATC-CIO32 (2 x Zilog Z8536)             */
/* Uzywany jest tylko uklad Z8536 nr 1 (porty A, B, E).       */
/*   Port A  - wyjscie, logika odwrocona                      */
/*   Port B  - wejscie (PB4 jest wyjsciem timera 1)           */
/*   Timer 1 - fala prostokatna na PB4 + przerwanie           */
/**************************************************************/
#ifndef CIO32_H
#define CIO32_H

#include <stdint.h>
#include <pthread.h>
#include "avme9660.h"

/* zegar PCLK ukladu Z8536 na module - zakladamy zegar IP 8 MHz.
   Sprawdz na swojej karcie i ewentualnie zmien. */
#define CIO32_PCLK_HZ        8000000UL

/* ---- rejestry dostepne bezposrednio (I/O space modulu) ---- */
#define CIO_PEDR   0x01   /* Z8536#1 port C (zlacze: port E) */
#define CIO_PBDR   0x03   /* Z8536#1 port B                  */
#define CIO_PADR   0x05   /* Z8536#1 port A                  */
#define CIO_CTRL1  0x07   /* Z8536#1 rejestr wskaznika       */

/* ---- rejestry wewnetrzne Z8536 (przez wskaznik) ---- */
#define Z_MICR     0x00   /* Master Interrupt Control        */
#define Z_MCCR     0x01   /* Master Configuration Control    */
#define Z_CTVEC    0x04   /* Counter/Timer vector            */
#define Z_CT1_CS   0x0A   /* C/T1 Command and Status         */
#define Z_CT1_TC_H 0x16   /* C/T1 time constant MSB          */
#define Z_CT1_TC_L 0x17   /* C/T1 time constant LSB          */
#define Z_CT1_MODE 0x1C   /* C/T1 mode specification         */
#define Z_PA_MODE  0x20
#define Z_PA_POL   0x22   /* data path polarity (1=odwrocona)*/
#define Z_PA_DIR   0x23   /* data direction (1=wejscie)      */
#define Z_PA_SIO   0x24
#define Z_PB_MODE  0x28
#define Z_PB_POL   0x2A
#define Z_PB_DIR   0x2B
#define Z_PB_SIO   0x2C

/* bity MICR */
#define Z_MICR_MIE    0x80
#define Z_MICR_RESET  0x01
/* bity MCCR */
#define Z_MCCR_PBE    0x80
#define Z_MCCR_CT1E   0x40
#define Z_MCCR_PAE    0x04
/* bity C/T mode */
#define Z_CTM_CSC     0x80   /* praca ciagla                   */
#define Z_CTM_EOE     0x40   /* wyjscie na pin (C/T1 -> PB4)   */
#define Z_CTM_SQUARE  0x02   /* fala prostokatna               */
/* C/T command & status: bity 7..5 to komenda, GCB=bit2, TCB=bit1.
   UWAGA: GCB jest zapisywany przy kazdym zapisie, wiec zawsze
   trzeba go podawac = 1, inaczej timer stanie. */
#define Z_CS_GCB          0x04
#define Z_CS_TCB          0x02
#define Z_CS_CLR_IP_IUS   0x20   /* 001 */
#define Z_CS_SET_IE       0xC0   /* 110 */
#define Z_CS_CLR_IE       0xE0   /* 111 */

#define CIO32_PB_TIMER_PIN 0x10  /* PB4 = wyjscie C/T1 */

/* ---- struktura opisujaca modul CIO-32 ---- */
typedef struct {
    volatile uint8_t *io;        /* I/O space modulu (z karty bazowej) */
    avme9660_t *car;             /* karta bazowa                        */
    int      slot;               /* slot na karcie bazowej              */
    uint8_t  vector;             /* wektor przerwania timera            */
    uint16_t tc;                 /* wpisana stala czasowa               */
    double   freq_real;          /* faktyczna czestotliwosc [Hz]        */
    volatile uint32_t irq_count; /* licznik przerwan od timera          */
    pthread_mutex_t lock;        /* chroni pare zapisow wskaznik+dane   */
} cio32_t;

int32_t cio32_init(cio32_t *cio, avme9660_t *car, int slot, uint8_t vector);
void    cio32_port_a_write(cio32_t *cio, uint8_t value);
uint8_t cio32_port_b_read(cio32_t *cio);
int32_t cio32_timer1_set_freq(cio32_t *cio, double freq_hz);
void    cio32_timer1_start(cio32_t *cio);
void    cio32_timer1_stop(cio32_t *cio);
void    cio32_irq_handler(void *arg);
void    cio32_close(cio32_t *cio);
uint8_t cio32_read_reg(cio32_t *cio, uint8_t reg);   /* diagnostyka */

#endif
