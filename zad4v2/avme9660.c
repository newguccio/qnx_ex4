/**************************************************************/
/* avme9660.c - obsluga karty bazowej AVME9630/9660           */
/**************************************************************/
#include <stddef.h>
#include <unistd.h>
#include "avme9660.h"

/**************************************************************/
/*int32_t avme9660_init(avme9660_t *, volatile uint8_t *,     */
/*                      uint16_t);                            */
/* Opis: wypelnia strukture karty i robi reset programowy.    */
/*       Przerwania karty zostaja wylaczone (GIE=0, poziom 0).*/
/* Parametry wejsciowe:                                       */
/* - volatile uint8_t * - adres wirtualny poczatku okna A16   */
/*   (z [ZAD2] Tsi148_Master_Window_A16,  okno od VME 0x0000); */
/* - uint16_t - adres bazowy karty ze zworek J1 (co 0x400);   */
/* Parametry wyjsciowe:                                       */
/* - avme9660_t * - wypelniona struktura karty;               */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS lub TSI148_ERROR_INVALID_PARAM;                      */
/**************************************************************/
int32_t avme9660_init(avme9660_t *car, volatile uint8_t *a16_virt,
                      uint16_t vme_base)
{
    if (car == NULL || a16_virt == NULL || (vme_base & 0x3FF) != 0)
        return TSI148_ERROR_INVALID_PARAM;

    car->base      = a16_virt + vme_base;
    car->vme_base  = vme_base;
    car->irq_level = 0;

    avme9660_soft_reset(car);
    vme_wr8(car->base, AVME_INT_ENABLE, 0x00);   /* wszystkie IP wylaczone */
    vme_wr8(car->base, AVME_INT_CLEAR,  0xFF);   /* skasuj zalegle         */
    return TSI148_SUCCESS;
}

/**************************************************************/
/*volatile uint8_t *avme9660_ip_io(avme9660_t *, int);        */
/* Opis: zwraca adres wirtualny przestrzeni I/O modulu IP     */
/*       w danym slocie (A=0 .. D=3).                         */
/* Wartosc zwracana:                                          */
/* - volatile uint8_t * - adres lub NULL przy zlym slocie;    */
/**************************************************************/
volatile uint8_t *avme9660_ip_io(avme9660_t *car, int slot)
{
    if (slot < 0 || slot > 3)
        return NULL;
    return car->base + slot * AVME_SLOT_SIZE + AVME_IO_OFF;
}

/**************************************************************/
/*int32_t avme9660_ip_check(avme9660_t *, int, uint8_t *,     */
/*                          uint8_t *);                       */
/* Opis: czyta ID PROM modulu i sprawdza napis "IPAC".        */
/* Parametry wyjsciowe:                                       */
/* - uint8_t * - kod producenta (0x11 ALPHI, 0xA3 Acromag);   */
/* - uint8_t * - kod modelu (IP235-8 = 0x12);                 */
/* Wartosc zwracana:                                          */
/* - int32_t - TSI148_SUCCESS, TSI148_ERROR_NOT_FOUND (brak modulu);           */
/**************************************************************/
int32_t avme9660_ip_check(avme9660_t *car, int slot,
                          uint8_t *manuf, uint8_t *model)
{
    volatile uint8_t *id;

    if (slot < 0 || slot > 3)
        return TSI148_ERROR_INVALID_PARAM;
    id = car->base + slot * AVME_SLOT_SIZE + AVME_ID_OFF;

    if (vme_rd8(id, 0x01) != 'I' || vme_rd8(id, 0x03) != 'P' ||
        vme_rd8(id, 0x05) != 'A' || vme_rd8(id, 0x07) != 'C')
        return TSI148_ERROR_NOT_FOUND;

    if (manuf) *manuf = vme_rd8(id, 0x09);
    if (model) *model = vme_rd8(id, 0x0B);
    return TSI148_SUCCESS;
}

/**************************************************************/
/*void avme9660_soft_reset(avme9660_t *);                     */
/* Opis: reset programowy karty i wszystkich modulow IP       */
/*       (bit 4 rejestru Status, impuls 1 us).                */
/**************************************************************/
void avme9660_soft_reset(avme9660_t *car)
{
    vme_wr8(car->base, AVME_STATUS, AVME_ST_SWRESET);
    usleep(1000);
}

/**************************************************************/
/*int32_t avme9660_irq_level(avme9660_t *, uint8_t);          */
/* Opis: ustawia poziom IRQ VME (1..7, 0 = brak), na ktorym   */
/*       karta zglasza przerwania od WSZYSTKICH modulow IP.   */
/**************************************************************/
int32_t avme9660_irq_level(avme9660_t *car, uint8_t level)
{
    if (level > 7)
        return TSI148_ERROR_INVALID_PARAM;
    vme_wr8(car->base, AVME_INT_LEVEL, level);
    car->irq_level = level;
    return TSI148_SUCCESS;
}

/**************************************************************/
/*void avme9660_irq_global(avme9660_t *, int);                */
/* Opis: wlacza (on=1) / wylacza (on=0) bit GIE.              */
/**************************************************************/
void avme9660_irq_global(avme9660_t *car, int on)
{
    vme_wr8(car->base, AVME_STATUS, on ? AVME_ST_GIE : 0x00);
}

/**************************************************************/
/*void avme9660_irq_enable / _disable / _clear                */
/*                       (avme9660_t *, int slot, int req);   */
/* Opis: operacje na bicie przerwania danego modulu.          */
/*       Numer bitu = slot*2 + req (req: 0=INTREQ0, 1=INTREQ1)*/
/**************************************************************/
void avme9660_irq_enable(avme9660_t *car, int slot, int req)
{
    uint8_t v = vme_rd8(car->base, AVME_INT_ENABLE);
    vme_wr8(car->base, AVME_INT_ENABLE, v | (1u << (slot * 2 + req)));
}

void avme9660_irq_disable(avme9660_t *car, int slot, int req)
{
    uint8_t v = vme_rd8(car->base, AVME_INT_ENABLE);
    vme_wr8(car->base, AVME_INT_ENABLE, v & ~(1u << (slot * 2 + req)));
}

void avme9660_irq_clear(avme9660_t *car, int slot, int req)
{
    /* RORA - przerwanie trwa, dopoki nie skasujemy bitu pending */
    vme_wr8(car->base, AVME_INT_CLEAR, (uint8_t)(1u << (slot * 2 + req)));
}

/**************************************************************/
/*uint8_t avme9660_irq_pending(avme9660_t *);                 */
/* Opis: zwraca rejestr IP Interrupt Pending.                 */
/**************************************************************/
uint8_t avme9660_irq_pending(avme9660_t *car)
{
    return vme_rd8(car->base, AVME_INT_PENDING);
}
