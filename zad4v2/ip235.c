/**************************************************************/
/* ip235.c - obsluga modulu Acromag IP235                     */
/*                                                            */
/* Jak dziala "tryb ciagly z przerwaniem":                    */
/* IP235 w trybie 101 (continuous) NIE zglasza przerwan,      */
/* a przerwanie jest tylko w trybie 100 (jedno przejscie      */
/* przez pamiec + przerwanie). Dlatego uzywamy trybu 100,     */
/* a w funkcji obslugi przerwania od razu wpisujemy Start     */
/* Convert - modul leci od nowa. Daje to ciagly sinus i       */
/* przerwanie po kazdej serii 2048 probek. Na styku serii     */
/* moze byc mala przerwa (czas reakcji na przerwanie).        */
/**************************************************************/
#include <stddef.h>
#include <math.h>
#include <unistd.h>
#include "ip235.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/**************************************************************/
/*int32_t ip235_init(ip235_t *, avme9660_t *, int, uint8_t);  */
/* Opis: sprawdza ID modulu, robi reset programowy, wpisuje   */
/*       wektor przerwania. Wyjscia DAC = 0 V.                */
/* Parametry wejsciowe:                                       */
/* - avme9660_t * - karta bazowa;                             */
/* - int - slot modulu;                                       */
/* - uint8_t - wektor przerwania;                             */
/* Parametry wyjsciowe:                                       */
/* - ip235_t * - wypelniona struktura modulu;                 */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS lub kod bledu;                          */
/**************************************************************/
int32_t ip235_init(ip235_t *dac, avme9660_t *car, int slot, uint8_t vector)
{
    uint8_t manuf, model;

    if (dac == NULL || car == NULL)
        return TSI148_ERROR_INVALID_PARAM;
    if (avme9660_ip_check(car, slot, &manuf, &model) != TSI148_SUCCESS ||
        manuf != 0xA3 || (model != 0x12 && model != 0x13))
        return TSI148_ERROR_NOT_FOUND;                 /* 0xA3 Acromag, 0x12/0x13 IP235 */

    dac->io        = avme9660_ip_io(car, slot);
    dac->car       = car;
    dac->slot      = slot;
    dac->nch       = (model == 0x12) ? 8 : 4;
    dac->vector    = vector;
    dac->channel   = 0;
    dac->periods   = 1;
    dac->freq_real = 0.0;
    dac->running   = 0;
    dac->irq_count = 0;

    vme_wr16(dac->io, IP235_CTRL, IP235_CTRL_RESET);
    usleep(1000);
    vme_wr8(dac->io, IP235_IVEC, vector);
    return TSI148_SUCCESS;
}

/* wybiera prescaler i timer tak, zeby presc*timer bylo jak najblizej ticks */
static void ip235_pick_timer(double ticks, uint8_t *presc, uint16_t *timer)
{
    double best_err = 1e30;
    int p;

    for (p = IP235_PRESC_MIN; p <= 255; p++) {
        double t = floor(ticks / p + 0.5);
        double err;
        if (t < 1.0 || t > 65535.0)
            continue;
        err = fabs(p * t - ticks);
        if (err < best_err) {
            best_err = err;
            *presc = (uint8_t)p;
            *timer = (uint16_t)t;
        }
    }
}

/**************************************************************/
/*int32_t ip235_set_sine(ip235_t *, int, double, double);     */
/* Opis: liczy i laduje sinus do pamieci przebiegow kanalu,   */
/*       pozostale kanaly dostaja 0 (0 V), ustawia timer.     */
/*       W 2048 probkach miesci sie k pelnych okresow (k      */
/*       calkowite, wiec przebieg jest ciagly na styku), k    */
/*       dobierane tak, zeby odstep probek byl >= 10 us.      */
/*       f = k / (2048 * T),  T = presc * timer / 8 MHz.      */
/*       Zakres: ok. 0.01 Hz .. ok. 12 kHz (min. 8 probek na  */
/*       okres).                                              */
/* Parametry wejsciowe:                                       */
/* - int - kanal 0..nch-1;                                    */
/* - double - czestotliwosc sinusa w Hz;                      */
/* - double - amplituda w V (zakres +/-10 V);                 */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS lub TSI148_ERROR_INVALID_PARAM;                      */
/**************************************************************/
int32_t ip235_set_sine(ip235_t *dac, int channel, double freq_hz,
                       double ampl_v)
{
    double ticks, amp_cnt, best_err = 1e30;
    int kmin, kmax, k, ch, i;
    uint8_t  p;
    uint16_t t;

    if (channel < 0 || channel >= dac->nch || freq_hz <= 0.0 ||
        ampl_v <= 0.0 || ampl_v > IP235_RANGE_V)
        return TSI148_ERROR_INVALID_PARAM;

    /* najmniejsze k, przy ktorym odstep probek T >= 10 us */
    kmin = (int)ceil(IP235_TICKS_MIN * IP235_WM_SIZE * freq_hz / IP235_CLK_HZ);
    if (kmin < 1)
        kmin = 1;
    if (kmin > IP235_WM_SIZE / 8)
        return TSI148_ERROR_INVALID_PARAM;                 /* za duza czestotliwosc */
    if (IP235_CLK_HZ * kmin / (IP235_WM_SIZE * freq_hz) > 255.0 * 65535.0)
        return TSI148_ERROR_INVALID_PARAM;                 /* za mala czestotliwosc */

    /* prescaler i timer sa calkowite, wiec sprawdzamy kilka k
       (kmin..kmin*8) i bierzemy to, ktore daje najmniejszy blad */
    kmax = kmin * 8;
    if (kmax > IP235_WM_SIZE / 8)
        kmax = IP235_WM_SIZE / 8;
    dac->presc = 0;
    for (k = kmin; k <= kmax; k++) {
        double f, err;
        ticks = IP235_CLK_HZ * k / (IP235_WM_SIZE * freq_hz);
        if (ticks > 255.0 * 65535.0)
            break;
        p = 0;
        ip235_pick_timer(ticks, &p, &t);
        if (p == 0)
            continue;
        f = IP235_CLK_HZ * k / (IP235_WM_SIZE * (double)p * t);
        err = fabs(f - freq_hz);
        if (err < best_err * 0.999) {         /* przy remisie mniejsze k */
            best_err     = err;
            dac->presc   = p;
            dac->timer   = t;
            dac->periods = k;
            dac->freq_real = f;
        }
    }
    if (dac->presc == 0)
        return TSI148_ERROR_INVALID_PARAM;

    dac->channel = channel;
    k = dac->periods;

    /* ladowanie pamieci (tryb wylaczony, auto-inkrementacja adresu) */
    amp_cnt = ampl_v / IP235_RANGE_V * 32767.0;
    for (ch = 0; ch < dac->nch; ch++) {
        vme_wr16(dac->io, IP235_CTRL, IP235_CTRL_CH(ch) | IP235_CTRL_AUTOINC);
        vme_wr16(dac->io, IP235_WM_ADDR, 0);
        for (i = 0; i < IP235_WM_SIZE; i++) {
            int16_t s = 0;                    /* kod BTC: 0 = 0 V */
            if (ch == channel)
                s = (int16_t)floor(amp_cnt *
                        sin(2.0 * M_PI * k * i / IP235_WM_SIZE) + 0.5);
            vme_wr16(dac->io, IP235_WM_DATA, (uint16_t)s);
        }
    }

    vme_wr16(dac->io, IP235_PRESC, dac->presc);
    vme_wr16(dac->io, IP235_TIMER, dac->timer);
    return TSI148_SUCCESS;
}

/**************************************************************/
/*void ip235_start(ip235_t *);                                */
/* Opis: wlacza przerwanie modulu w karcie bazowej (INTREQ0), */
/*       ustawia tryb "1 przejscie + przerwanie" i startuje.  */
/**************************************************************/
void ip235_start(ip235_t *dac)
{
    avme9660_irq_clear(dac->car, dac->slot, 0);
    avme9660_irq_enable(dac->car, dac->slot, 0);

    dac->running = 1;
    vme_wr16(dac->io, IP235_CTRL,
             IP235_CTRL_MODE(IP235_MODE_CYCLE_IRQ) | IP235_CTRL_TRIG_ALL);
    vme_wr16(dac->io, IP235_START, 0x0001);
}

/**************************************************************/
/*void ip235_stop(ip235_t *);                                 */
/* Opis: konczy generacje, ustawia 0 V na wszystkich kanalach */
/*       (tryb "single z rejestrow DAC" z zerami).            */
/**************************************************************/
void ip235_stop(ip235_t *dac)
{
    int ch;

    dac->running = 0;
    avme9660_irq_disable(dac->car, dac->slot, 0);
    avme9660_irq_clear(dac->car, dac->slot, 0);

    vme_wr16(dac->io, IP235_CTRL, IP235_CTRL_MODE(IP235_MODE_SINGLE_DAC));
    for (ch = 0; ch < dac->nch; ch++)
        vme_wr16(dac->io, IP235_DAC(ch), 0);
    vme_wr16(dac->io, IP235_START, 0x0001);
}

/**************************************************************/
/*void ip235_irq_handler(void *);                             */
/* Opis: funkcja obslugi przerwania "koniec serii danych".    */
/*       Rejestrowana przez [ZAD3] Tsi148_IRQ_Connect().      */
/*       IP235 sam zdejmuje zgloszenie przy IACK (ROAK),      */
/*       karta bazowa wymaga skasowania bitu pending (RORA).  */
/*       Jesli generacja trwa - startuje kolejna serie.       */
/* Parametry wejsciowe:                                       */
/* - void * - wskaznik na ip235_t;                            */
/**************************************************************/
void ip235_irq_handler(void *arg)
{
    ip235_t *dac = (ip235_t *)arg;

    dac->irq_count++;
    if (dac->running)
        vme_wr16(dac->io, IP235_START, 0x0001);
    avme9660_irq_clear(dac->car, dac->slot, 0);
}
