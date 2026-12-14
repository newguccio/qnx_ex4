/**************************************************************/
/* cio32.c - obsluga modulu ATC-CIO32 (Z8536 nr 1)            */
/**************************************************************/
#include <stddef.h>
#include "cio32.h"

/* zapis rejestru wewnetrznego Z8536: najpierw wskaznik, potem dane.
   Mutex, bo watek przerwan tez pisze do C/T1 przez ten sam wskaznik. */
static void z_write(cio32_t *cio, uint8_t reg, uint8_t val)
{
    pthread_mutex_lock(&cio->lock);
    vme_wr8(cio->io, CIO_CTRL1, reg);
    vme_wr8(cio->io, CIO_CTRL1, val);
    pthread_mutex_unlock(&cio->lock);
}

static uint8_t z_read(cio32_t *cio, uint8_t reg)
{
    uint8_t v;
    pthread_mutex_lock(&cio->lock);
    vme_wr8(cio->io, CIO_CTRL1, reg);
    v = vme_rd8(cio->io, CIO_CTRL1);
    pthread_mutex_unlock(&cio->lock);
    return v;
}

/**************************************************************/
/*int32_t cio32_init(cio32_t *, avme9660_t *, int, uint8_t);  */
/* Opis: reset Z8536 nr 1 i konfiguracja:                     */
/*       port A - 8 wyjsc, logika odwrocona,                  */
/*       port B - wejscia (PB4 wyjscie timera 1),             */
/*       timer 1 - ciagla fala prostokatna, wyjscie na PB4.   */
/*       Timer nie jest jeszcze uruchomiony - najpierw        */
/*       cio32_timer1_set_freq(), potem cio32_timer1_start(). */
/* Parametry wejsciowe:                                       */
/* - avme9660_t * - karta bazowa;                             */
/* - int - slot modulu (AVME_SLOT_A..D);                      */
/* - uint8_t - wektor przerwania timera;                      */
/* Parametry wyjsciowe:                                       */
/* - cio32_t * - wypelniona struktura modulu;                 */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS lub kod bledu;                          */
/**************************************************************/
int32_t cio32_init(cio32_t *cio, avme9660_t *car, int slot, uint8_t vector)
{
    uint8_t manuf;

    if (cio == NULL || car == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (avme9660_ip_check(car, slot, &manuf, NULL) != TSI148_SUCCESS || manuf != 0x11)
        return TSI148_ERROR_NOT_FOUND;                  /* 0x11 = ALPHI */

    cio->io        = avme9660_ip_io(car, slot);
    cio->car       = car;
    cio->slot      = slot;
    cio->vector    = vector;
    cio->tc        = 0;
    cio->freq_real = 0.0;
    cio->irq_count = 0;
    pthread_mutex_init(&cio->lock, NULL);

    /* reset: odczyt CTRL -> stan 0, MICR=RESET, potem dowolny zapis z D0=0 */
    (void)vme_rd8(cio->io, CIO_CTRL1);
    vme_wr8(cio->io, CIO_CTRL1, Z_MICR);
    vme_wr8(cio->io, CIO_CTRL1, Z_MICR_RESET);
    vme_wr8(cio->io, CIO_CTRL1, 0x00);

    /* port A: bit port, odwrocona polaryzacja, wszystko wyjscia */
    z_write(cio, Z_PA_MODE, 0x00);
    z_write(cio, Z_PA_POL,  0xFF);
    z_write(cio, Z_PA_DIR,  0x00);
    z_write(cio, Z_PA_SIO,  0x00);

    /* port B: bit port, normalna polaryzacja, wejscia oprocz PB4 */
    z_write(cio, Z_PB_MODE, 0x00);
    z_write(cio, Z_PB_POL,  0x00);
    z_write(cio, Z_PB_DIR,  (uint8_t)~CIO32_PB_TIMER_PIN);
    z_write(cio, Z_PB_SIO,  0x00);

    /* timer 1: praca ciagla, wyjscie na PB4, fala prostokatna */
    z_write(cio, Z_CT1_MODE, Z_CTM_CSC | Z_CTM_EOE | Z_CTM_SQUARE);
    z_write(cio, Z_CTVEC, vector);

    /* wlaczenie portow A, B i timera 1 (dopiero po konfiguracji) */
    z_write(cio, Z_MCCR, Z_MCCR_PBE | Z_MCCR_CT1E | Z_MCCR_PAE);

    /* globalne wlaczenie przerwan ukladu */
    z_write(cio, Z_MICR, Z_MICR_MIE);

    cio32_port_a_write(cio, 0x00);            /* stan poczatkowy wyjsc */
    return TSI148_SUCCESS;
}

/**************************************************************/
/*void cio32_port_a_write(cio32_t *, uint8_t);                */
/* Opis: wpisuje wartosc na port A. Odwrocenie logiki robi    */
/*       sam Z8536 (rejestr polaryzacji), wiec bit=1 daje     */
/*       na pinie stan niski.                                 */
/**************************************************************/
void cio32_port_a_write(cio32_t *cio, uint8_t value)
{
    vme_wr8(cio->io, CIO_PADR, value);
}

/**************************************************************/
/*uint8_t cio32_port_b_read(cio32_t *);                       */
/* Opis: czyta stan wejsc portu B (bit PB4 to wyjscie timera, */
/*       jest maskowany na 0).                                */
/**************************************************************/
uint8_t cio32_port_b_read(cio32_t *cio)
{
    return vme_rd8(cio->io, CIO_PBDR) & (uint8_t)~CIO32_PB_TIMER_PIN;
}

/**************************************************************/
/*int32_t cio32_timer1_set_freq(cio32_t *, double);           */
/* Opis: ustawia czestotliwosc fali prostokatnej timera 1.    */
/*       Timer liczy PCLK/2, a fala prostokatna to 2 pelne    */
/*       odliczenia, wiec f = PCLK / (4 * TC).                */
/*       Dla PCLK=8MHz: zakres ok. 30.5 Hz .. 2 MHz.          */
/*       Przerwanie jest przy kazdym zejsciu do 0, czyli      */
/*       2 razy na okres.                                     */
/* Parametry wejsciowe:                                       */
/* - double - zadana czestotliwosc w Hz;                      */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS lub TSI148_ERROR_INVALID_PARAM (poza zakresem);      */
/**************************************************************/
int32_t cio32_timer1_set_freq(cio32_t *cio, double freq_hz)
{
    double tc;

    if (freq_hz <= 0.0)
        return TSI148_ERROR_INVALID_PARAM;

    tc = (double)CIO32_PCLK_HZ / (4.0 * freq_hz) + 0.5;
    if (tc < 1.0 || tc > 65536.0)
        return TSI148_ERROR_INVALID_PARAM;

    cio->tc = (uint16_t)((uint32_t)tc & 0xFFFF);  /* 65536 zapisuje sie jako 0 */
    cio->freq_real = (double)CIO32_PCLK_HZ / (4.0 * (uint32_t)tc);

    z_write(cio, Z_CT1_TC_H, (uint8_t)(cio->tc >> 8));
    z_write(cio, Z_CT1_TC_L, (uint8_t)(cio->tc & 0xFF));
    return TSI148_SUCCESS;
}

/**************************************************************/
/*void cio32_timer1_start(cio32_t *);                         */
/* Opis: wlacza przerwanie w karcie bazowej i w timerze, po   */
/*       czym uruchamia timer (gate + trigger).               */
/*       Z8536 nr 1 zglasza przerwania na INTREQ0.            */
/**************************************************************/
void cio32_timer1_start(cio32_t *cio)
{
    avme9660_irq_clear(cio->car, cio->slot, 0);
    avme9660_irq_enable(cio->car, cio->slot, 0);
    z_write(cio, Z_CT1_CS, Z_CS_CLR_IP_IUS | Z_CS_GCB);
    z_write(cio, Z_CT1_CS, Z_CS_SET_IE | Z_CS_GCB | Z_CS_TCB);
}

/**************************************************************/
/*void cio32_timer1_stop(cio32_t *);                          */
/* Opis: zatrzymuje timer (GCB=0) i wylacza jego przerwania.  */
/**************************************************************/
void cio32_timer1_stop(cio32_t *cio)
{
    z_write(cio, Z_CT1_CS, Z_CS_CLR_IE);           /* GCB=0 -> stop */
    z_write(cio, Z_CT1_CS, Z_CS_CLR_IP_IUS);
    avme9660_irq_disable(cio->car, cio->slot, 0);
    avme9660_irq_clear(cio->car, cio->slot, 0);
}

/**************************************************************/
/*void cio32_irq_handler(void *);                             */
/* Opis: funkcja obslugi przerwania od timera 1. Rejestrowana */
/*       przez [ZAD3] Tsi148_IRQ_Connect() i wolana z watku   */
/*       obslugi przerwan po IACK (wektor = cio->vector).     */
/*       Kasuje IP/IUS w Z8536 (GCB=1 zeby timer dalej szedl) */
/*       oraz bit pending w karcie bazowej (RORA).            */
/* Parametry wejsciowe:                                       */
/* - void * - wskaznik na cio32_t;                            */
/**************************************************************/
void cio32_irq_handler(void *arg)
{
    cio32_t *cio = (cio32_t *)arg;

    cio->irq_count++;
    z_write(cio, Z_CT1_CS, Z_CS_CLR_IP_IUS | Z_CS_GCB);
    avme9660_irq_clear(cio->car, cio->slot, 0);
}

/**************************************************************/
/*void cio32_close(cio32_t *);                                */
/* Opis: zatrzymuje timer, zeruje port A, wylacza uklad.      */
/**************************************************************/
void cio32_close(cio32_t *cio)
{
    cio32_timer1_stop(cio);
    cio32_port_a_write(cio, 0x00);
    z_write(cio, Z_MICR, 0x00);
    z_write(cio, Z_MCCR, 0x00);
    pthread_mutex_destroy(&cio->lock);
}

/* z_read zostawiony do diagnostyki (np. odczyt statusu C/T1) */
uint8_t cio32_read_reg(cio32_t *cio, uint8_t reg)
{
    return z_read(cio, reg);
}
