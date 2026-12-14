/**************************************************************/
/* test_zad4.c - program testowy zadania 4                    */
/*                                                            */
/* Uzycie:  ./test_zad4 [f_timer_Hz] [f_sinus_Hz] [czas_s]    */
/* Domyslnie: timer 1000 Hz, sinus 50 Hz, 10 s.               */
/*                                                            */
/* Konfiguracja sprzetu (zmien pod swoje stanowisko):         */
/*  - karta AVME9660 pod VME A16 0x0000 (zworki J1),          */
/*  - CIO-32 w slocie A, IP235 w slocie B,                    */
/*  - przerwania na poziomie 2 VME.                           */
/* Program trzeba uruchomic jako root (mapowanie pamieci).    */
/**************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include "vme_api.h"          /* [ZAD1] tsi148_api.h + [ZAD2], [ZAD3] */
#include "avme9660.h"
#include "cio32.h"
#include "ip235.h"

#define A16_WINDOW        0          /* numer okna OUTBOUND w Tsi148 */
#define CARRIER_VME_BASE  0x0000
#define SLOT_CIO32        AVME_SLOT_A
#define SLOT_IP235        AVME_SLOT_B
#define IRQ_LEVEL         2
#define VEC_CIO32         0x60
#define VEC_IP235         0x61
#define SINE_CHANNEL      0
#define SINE_AMPL_V       5.0

static volatile int stop_req = 0;
static void on_sigint(int s) { (void)s; stop_req = 1; }

int main(int argc, char *argv[])
{
    Tsi148_Device dev;
    volatile uint8_t *a16;
    avme9660_t car;
    cio32_t    cio;
    ip235_t    dac;
    uint32_t   irq;
    double f_timer = (argc > 1) ? atof(argv[1]) : 1000.0;
    double f_sine  = (argc > 2) ? atof(argv[2]) : 50.0;
    int    secs    = (argc > 3) ? atoi(argv[3]) : 10;
    uint8_t led = 0x01;
    int t;
    int window_open = 0, cards_ok = 0, irq_thread = 0;

    signal(SIGINT, on_sigint);

    /* ===== [ZAD1] znalezienie i zmapowanie mostka Tsi148 ===== */
    Tsi148_Init(&dev);                                                  /* [ZAD1] */
    if (Tsi148_Find_Device(&dev) != TSI148_SUCCESS) {                   /* [ZAD1] */
        printf("Blad: nie znaleziono Tsi148\n");
        return 1;
    }
    if (Tsi148_Get_IRQ(&dev, &irq) != TSI148_SUCCESS) {                 /* [ZAD1] */
        printf("Blad: brak IRQ dla Tsi148\n");
        goto koniec;
    }
    if (Tsi148_Map(&dev) != TSI148_SUCCESS) {                           /* [ZAD1] */
        printf("Blad: mapowanie CRG\n");
        goto koniec;
    }
    printf("Tsi148: PCI IRQ = %u\n", (unsigned)irq);

    /* ===== [ZAD2] kanal Master na cala przestrzen A16 ===== */
    if (Tsi148_Master_Window_A16(&dev, A16_WINDOW, 0x0000, 0x10000,
                                 &a16) != TSI148_SUCCESS) {             /* [ZAD2] */
        printf("Blad: okno A16\n");
        goto koniec;
    }
    window_open = 1;

    /* ===== ZAD4: karta bazowa i moduly ===== */
    if (avme9660_init(&car, a16, CARRIER_VME_BASE) != TSI148_SUCCESS) {
        printf("Blad: AVME9660\n");
        goto koniec;
    }
    if (cio32_init(&cio, &car, SLOT_CIO32, VEC_CIO32) != TSI148_SUCCESS) {
        printf("Blad: brak CIO-32 w slocie %c\n", 'A' + SLOT_CIO32);
        goto koniec;
    }
    if (ip235_init(&dac, &car, SLOT_IP235, VEC_IP235) != TSI148_SUCCESS) {
        printf("Blad: brak IP235 w slocie %c\n", 'A' + SLOT_IP235);
        cio32_close(&cio);
        goto koniec;
    }
    cards_ok = 1;
    printf("Karty OK: CIO-32 w slocie %c, IP235-%d w slocie %c\n",
           'A' + SLOT_CIO32, dac.nch, 'A' + SLOT_IP235);

    /* ===== przerwania: karta bazowa (ZAD4) + Tsi148 (ZAD3) ===== */
    avme9660_irq_global(&car, 0);
    avme9660_irq_level(&car, IRQ_LEVEL);

    Tsi148_IRQ_Connect(&dev, IRQ_LEVEL, VEC_CIO32, cio32_irq_handler, &cio); /* [ZAD3] */
    Tsi148_IRQ_Connect(&dev, IRQ_LEVEL, VEC_IP235, ip235_irq_handler, &dac); /* [ZAD3] */
    Tsi148_IRQ_Enable(&dev, IRQ_LEVEL);                                      /* [ZAD3] */
    if (Tsi148_IRQ_Thread_Start(&dev) != TSI148_SUCCESS) {                   /* [ZAD3] */
        printf("Blad: watek przerwan\n");
        goto koniec;
    }
    irq_thread = 1;
    avme9660_irq_global(&car, 1);

    /* ===== CIO-32: timer 1 ===== */
    if (cio32_timer1_set_freq(&cio, f_timer) != TSI148_SUCCESS) {
        printf("Blad: czestotliwosc timera poza zakresem\n");
        goto koniec;
    }
    printf("Timer1: zadane %.2f Hz, ustawione %.2f Hz (TC=%u)\n",
           f_timer, cio.freq_real, (unsigned)cio.tc);
    cio32_timer1_start(&cio);

    /* ===== IP235: sinus ===== */
    if (ip235_set_sine(&dac, SINE_CHANNEL, f_sine, SINE_AMPL_V) != TSI148_SUCCESS) {
        printf("Blad: czestotliwosc sinusa poza zakresem\n");
        goto koniec;
    }
    printf("Sinus: kanal %d, zadane %.3f Hz, ustawione %.3f Hz "
           "(%d okr./seria, presc=%u, timer=%u)\n",
           SINE_CHANNEL, f_sine, dac.freq_real, dac.periods,
           (unsigned)dac.presc, (unsigned)dac.timer);
    ip235_start(&dac);

    /* ===== petla: port A (biegnace swiatlo), port B, liczniki ===== */
    for (t = 0; t < secs * 2 && !stop_req; t++) {
        cio32_port_a_write(&cio, led);
        printf("t=%4.1fs  PA=0x%02X  PB=0x%02X  IRQ timer=%u  IRQ DAC=%u\n",
               t * 0.5, (unsigned)led, (unsigned)cio32_port_b_read(&cio),
               (unsigned)cio.irq_count, (unsigned)dac.irq_count);
        led = (uint8_t)((led << 1) | (led >> 7));
        usleep(500000);
    }

koniec:     /* sprzatanie - tu trafia program na koncu i po bledzie */
    if (cards_ok) {
        ip235_stop(&dac);
        cio32_close(&cio);
        avme9660_irq_global(&car, 0);
    }
    if (irq_thread) {
        Tsi148_IRQ_Disable(&dev, IRQ_LEVEL);                            /* [ZAD3] */
        Tsi148_IRQ_Thread_Stop(&dev);                                   /* [ZAD3] */
    }
    if (window_open)
        Tsi148_Master_Window_Close(&dev, A16_WINDOW);                   /* [ZAD2] */
    Tsi148_Close(&dev);                                                 /* [ZAD1] */
    printf("Koniec.\n");
    return 0;
}
