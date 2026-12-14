/**************************************************************/
/* ip235.h - modul IP Acromag IP235 (8/4 x DAC 16-bit)        */
/* Generacja sinusa z pamieci przebiegow (2048 probek/kanal). */
/**************************************************************/
#ifndef IP235_H
#define IP235_H

#include <stdint.h>
#include "avme9660.h"

/* ---- rejestry (offset w I/O space modulu, dostep 16-bit) ---- */
#define IP235_CTRL       0x00   /* Control Register                */
#define IP235_PRESC      0x02   /* Timer Prescaler (mlodszy bajt)  */
#define IP235_TIMER      0x04   /* Conversion Timer                */
#define IP235_WM_DATA    0x06   /* Waveform Memory Data            */
#define IP235_WM_ADDR    0x08   /* Waveform Memory Address         */
#define IP235_START      0x0E   /* Start Convert (bit 0)           */
#define IP235_DAC(ch)    (0x10 + 2 * (ch))
#define IP235_IVEC       0x21   /* Interrupt Vector (8-bit, odd)   */

/* ---- bity rejestru Control ---- */
#define IP235_CTRL_CH(ch)      ((uint16_t)((ch) & 0x7))
#define IP235_CTRL_AUTOINC     0x0010
#define IP235_CTRL_TRIG_ALL    0x0000   /* ext + soft + timer          */
#define IP235_CTRL_MODE(m)     ((uint16_t)(((m) & 0x7) << 8))
#define IP235_MODE_OFF         0
#define IP235_MODE_SINGLE_DAC  1
#define IP235_MODE_CYCLE_IRQ   4        /* 1 przejscie + przerwanie    */
#define IP235_MODE_CONTINUOUS  5        /* ciagle, ale BEZ przerwania  */
#define IP235_CTRL_RESET       0x8000

#define IP235_WM_SIZE    2048
#define IP235_CLK_HZ     8000000.0
#define IP235_PRESC_MIN  53
#define IP235_TICKS_MIN  80             /* 10 us - pelna dokladnosc    */
#define IP235_RANGE_V    10.0           /* zworki J1..J8: +/-10 V      */

/* ---- struktura opisujaca modul IP235 ---- */
typedef struct {
    volatile uint8_t *io;        /* I/O space modulu                     */
    avme9660_t *car;             /* karta bazowa                         */
    int      slot;
    int      nch;                /* 8 lub 4 kanaly (z ID PROM)           */
    uint8_t  vector;             /* wektor przerwania                    */
    int      channel;            /* kanal z sinusem                      */
    int      periods;            /* ile okresow sinusa w 2048 probkach   */
    uint8_t  presc;              /* wpisany prescaler                    */
    uint16_t timer;              /* wpisany conversion timer             */
    double   freq_real;          /* faktyczna czestotliwosc sinusa [Hz]  */
    volatile int      running;   /* 1 = handler wznawia generacje        */
    volatile uint32_t irq_count; /* licznik serii (przerwan)             */
} ip235_t;

int32_t ip235_init(ip235_t *dac, avme9660_t *car, int slot, uint8_t vector);
int32_t ip235_set_sine(ip235_t *dac, int channel, double freq_hz,
                       double ampl_v);
void    ip235_start(ip235_t *dac);
void    ip235_stop(ip235_t *dac);
void    ip235_irq_handler(void *arg);

#endif
