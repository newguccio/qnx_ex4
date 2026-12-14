/**************************************************************/
/* vme_mock_zad23.c                                           */
/* MOCK zadan 2 i 3 (funkcje z vme_api.h).                    */
/* Zamiast okna VME jest tablica 64 KB (cala przestrzen A16)  */
/* z wpisanymi ID PROM kart, a zamiast przerwan watek, ktory  */
/* co jakis czas wola zarejestrowane funkcje obslugi.         */
/* Odczyty "rejestrow" (np. port B) nie maja tu sensu - mock  */
/* sprawdza tylko przeplyw programu.                          */
/**************************************************************/
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "vme_api.h"

/* te same wartosci co w test_zad4.c */
#define MOCK_CARRIER_BASE  0x0000
#define MOCK_SLOT_CIO32    0
#define MOCK_SLOT_IP235    1
#define MOCK_VEC_CIO32     0x60
#define MOCK_VEC_IP235     0x61
#define MOCK_IRQ_LEVEL     2

static uint8_t sim_a16[0x10000];

static struct {
    vme_irq_handler_t handler;
    void *arg;
} irq_tab[8][256];

static uint8_t   irq_level_on[8];
static pthread_t irq_tid;
static volatile int irq_run;

static void mock_put_id(int slot, uint8_t manuf, uint8_t model)
{
    uint8_t *id = &sim_a16[MOCK_CARRIER_BASE + slot * 0x100 + 0x80];
    id[0x01] = 'I'; id[0x03] = 'P'; id[0x05] = 'A'; id[0x07] = 'C';
    id[0x09] = manuf;
    id[0x0B] = model;
}

/* [ZAD2] MOCK */
int32_t Tsi148_Master_Window_A16(Tsi148_Device *dev, uint32_t window,
                                 uint32_t vme_addr, uint32_t size,
                                 volatile uint8_t **virt)
{
    if (dev == NULL || virt == NULL || window > 7 ||
        vme_addr + size > sizeof(sim_a16))
        return TSI148_ERROR_INVALID_PARAM;

    memset(sim_a16, 0, sizeof(sim_a16));
    mock_put_id(MOCK_SLOT_CIO32, 0x11, 0x00);   /* ALPHI CIO-32    */
    mock_put_id(MOCK_SLOT_IP235, 0xA3, 0x12);   /* Acromag IP235-8 */

    *virt = &sim_a16[vme_addr];
    printf("[MOCK ZAD2] okno %u A16: VME 0x%04X, %u B\n",
           (unsigned)window, (unsigned)vme_addr, (unsigned)size);
    return TSI148_SUCCESS;
}

/* [ZAD2] MOCK */
int32_t Tsi148_Master_Window_Close(Tsi148_Device *dev, uint32_t window)
{
    (void)dev;
    printf("[MOCK ZAD2] zamkniecie okna %u\n", (unsigned)window);
    return TSI148_SUCCESS;
}

/* [ZAD3] MOCK */
int32_t Tsi148_IRQ_Connect(Tsi148_Device *dev, uint8_t level, uint8_t vector,
                           vme_irq_handler_t handler, void *arg)
{
    (void)dev;
    if (level < 1 || level > 7)
        return TSI148_ERROR_INVALID_PARAM;
    irq_tab[level][vector].handler = handler;
    irq_tab[level][vector].arg = arg;
    return TSI148_SUCCESS;
}

/* [ZAD3] MOCK */
int32_t Tsi148_IRQ_Enable(Tsi148_Device *dev, uint8_t level)
{
    (void)dev;
    if (level < 1 || level > 7) return TSI148_ERROR_INVALID_PARAM;
    irq_level_on[level] = 1;
    return TSI148_SUCCESS;
}

/* [ZAD3] MOCK */
int32_t Tsi148_IRQ_Disable(Tsi148_Device *dev, uint8_t level)
{
    (void)dev;
    if (level < 1 || level > 7) return TSI148_ERROR_INVALID_PARAM;
    irq_level_on[level] = 0;
    return TSI148_SUCCESS;
}

static void mock_fire(uint8_t level, uint8_t vector)
{
    if (irq_level_on[level] && irq_tab[level][vector].handler)
        irq_tab[level][vector].handler(irq_tab[level][vector].arg);
}

static void *mock_irq_thread(void *p)
{
    int n = 0;
    (void)p;
    while (irq_run) {
        usleep(10000);                                   /* 10 ms  */
        mock_fire(MOCK_IRQ_LEVEL, MOCK_VEC_CIO32);
        if (++n % 20 == 0)
            mock_fire(MOCK_IRQ_LEVEL, MOCK_VEC_IP235);   /* 200 ms */
    }
    return NULL;
}

/* [ZAD3] MOCK */
int32_t Tsi148_IRQ_Thread_Start(Tsi148_Device *dev)
{
    (void)dev;
    irq_run = 1;
    if (pthread_create(&irq_tid, NULL, mock_irq_thread, NULL) != 0)
        return TSI148_ERROR_GENERIC;
    printf("[MOCK ZAD3] watek przerwan uruchomiony\n");
    return TSI148_SUCCESS;
}

/* [ZAD3] MOCK */
void Tsi148_IRQ_Thread_Stop(Tsi148_Device *dev)
{
    (void)dev;
    if (irq_run) {
        irq_run = 0;
        pthread_join(irq_tid, NULL);
    }
}
