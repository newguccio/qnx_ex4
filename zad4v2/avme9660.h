/**************************************************************/
/* avme9660.h                                                 */
/* Karta bazowa (carrier) Acromag AVME9630/9660.              */
/* Karta siedzi w przestrzeni VME A16 i zajmuje 1 KB.         */
/**************************************************************/
#ifndef AVME9660_H
#define AVME9660_H

#include <stdint.h>
#include "vme_api.h"

/* ---- mapa pamieci karty (offset od adresu bazowego) ---- */
#define AVME_SLOT_SIZE       0x100   /* kazdy slot IP to 256 B         */
#define AVME_IO_OFF          0x000   /* przestrzen I/O modulu IP       */
#define AVME_ID_OFF          0x080   /* ID PROM modulu IP              */

#define AVME_STATUS          0x0C1   /* Carrier Board Status Register  */
#define AVME_INT_LEVEL       0x0C3   /* Interrupt Level Register       */
#define AVME_IP_ERROR        0x0C5   /* IP Error Register              */
#define AVME_MEM_ENABLE      0x0C7   /* IP Memory Enable Register      */
#define AVME_INT_ENABLE      0x0E1   /* IP Interrupt Enable Register   */
#define AVME_INT_PENDING     0x0E3   /* IP Interrupt Pending Register  */
#define AVME_INT_CLEAR       0x0E5   /* IP Interrupt Clear Register    */

/* bity rejestru Status */
#define AVME_ST_ACE          0x80    /* auto clear interrupt enable    */
#define AVME_ST_SWRESET      0x10    /* software reset                 */
#define AVME_ST_GIE          0x08    /* global interrupt enable        */
#define AVME_ST_GIP          0x04    /* global interrupt pending       */

#define AVME_SLOT_A 0
#define AVME_SLOT_B 1
#define AVME_SLOT_C 2
#define AVME_SLOT_D 3

/* ---- dostep do rejestrow przez okno VME ----
   Rejestry 8-bit: zawsze nieparzyste adresy, dostep bajtowy.
   Rejestry 16-bit: VME jest big-endian, x86 little-endian, a Tsi148
   zachowuje adresy bajtow - wiec przy dostepie 16-bit trzeba zamienic
   bajty. Jesli w ZAD2 wlaczyles sprzetowa zamiane, skompiluj z
   -DVME_NO_SWAP. */
#ifdef VME_NO_SWAP
#define VME_SWAP16(x) ((uint16_t)(x))
#else
#define VME_SWAP16(x) ((uint16_t)((((x) & 0xFF) << 8) | (((x) >> 8) & 0xFF)))
#endif

static inline void vme_wr8(volatile uint8_t *b, uint32_t off, uint8_t v)
{
    b[off] = v;
}
static inline uint8_t vme_rd8(volatile uint8_t *b, uint32_t off)
{
    return b[off];
}
static inline void vme_wr16(volatile uint8_t *b, uint32_t off, uint16_t v)
{
    *(volatile uint16_t *)(b + off) = VME_SWAP16(v);
}
static inline uint16_t vme_rd16(volatile uint8_t *b, uint32_t off)
{
    uint16_t v = *(volatile uint16_t *)(b + off);
    return VME_SWAP16(v);
}

/* ---- struktura opisujaca karte bazowa ---- */
typedef struct {
    volatile uint8_t *base;     /* adres wirtualny karty (okno A16 + jumper J1) */
    uint16_t vme_base;          /* adres VME A16 ustawiony zworkami J1          */
    uint8_t  irq_level;         /* poziom przerwan VME (wspolny dla wszystkich IP) */
} avme9660_t;

int32_t avme9660_init(avme9660_t *car, volatile uint8_t *a16_virt,
                      uint16_t vme_base);
volatile uint8_t *avme9660_ip_io(avme9660_t *car, int slot);
int32_t avme9660_ip_check(avme9660_t *car, int slot,
                          uint8_t *manuf, uint8_t *model);
void    avme9660_soft_reset(avme9660_t *car);
int32_t avme9660_irq_level(avme9660_t *car, uint8_t level);
void    avme9660_irq_global(avme9660_t *car, int on);
void    avme9660_irq_enable(avme9660_t *car, int slot, int req);
void    avme9660_irq_disable(avme9660_t *car, int slot, int req);
void    avme9660_irq_clear(avme9660_t *car, int slot, int req);
uint8_t avme9660_irq_pending(avme9660_t *car);

#endif
