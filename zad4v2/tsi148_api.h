#ifndef TSI148_API_H
#define TSI148_API_H

#include <stdint.h>
#include <stddef.h>
#include <hw/pci.h>

/**************************************************************/
/* Definicje identyfikatorów i rozmiarów urz¹dzenia TSI148.   */
/**************************************************************/

/* Identyfikator producenta urz¹dzenia TSI148. */
#define TSI148_VENDOR_ID          0x10E3U

/* Identyfikator urz¹dzenia TSI148. */
#define TSI148_DEVICE_ID          0x0148U

/* Rozmiar obszaru pamiêci CRG (Configuration Register Group). */
#define TSI148_CRG_SIZE            0x1000U

/**************************************************************/
/* Przesuniêcia rejestrów w przestrzeni konfiguracyjnej PCI.  */
/**************************************************************/

/* Offset rejestru zawieraj¹cego identyfikatory producenta i urz¹dzenia. */
#define TSI148_PCI_VENDOR_DEVICE   0x00U

/* Offset rejestru konfiguracji polecenia i statusu PCI. */
#define TSI148_PCI_COMMAND_STATUS  0x04U

/* Offset dolnej czêœci 64-bitowego adresu bazowego MBAR. */
#define TSI148_PCI_MBARL           0x10U

/* Offset górnej czêœci 64-bitowego adresu bazowego MBAR. */
#define TSI148_PCI_MBARU           0x14U

/* Offset rejestru konfiguracji przerwañ PCI. */
#define TSI148_PCI_INTERRUPT       0x3CU

/**************************************************************/
/* Przesuniêcia obszarów rejestrów wewn¹trz przestrzeni CRG.  */
/**************************************************************/

/* Pocz¹tek obszaru PCFS. */
#define TSI148_CRG_PCFS            0x000U

/* Pocz¹tek obszaru LCSR. */
#define TSI148_CRG_LCSR            0x100U

/* Pocz¹tek obszaru GCSR. */
#define TSI148_CRG_GCSR            0x600U

/* Pocz¹tek obszaru CSR. */
#define TSI148_CRG_CSR             0xC00U

/**************************************************************/
/* Kody wyników zwracane przez funkcje biblioteki TSI148.     */
/**************************************************************/

/* Operacja zakoñczona powodzeniem. */
#define TSI148_SUCCESS             0

/* Wyst¹pi³ nieokreœlony b³¹d. */
#define TSI148_ERROR_GENERIC       (-1)

/* Przekazano nieprawid³owy parametr funkcji. */
#define TSI148_ERROR_INVALID_PARAM (-2)

/* Nie znaleziono urz¹dzenia TSI148 na magistrali PCI. */
#define TSI148_ERROR_NOT_FOUND     (-3)

/* Wyst¹pi³ b³¹d zwi¹zany z obs³ug¹ magistrali PCI. */
#define TSI148_ERROR_PCI           (-4)

/* Wyst¹pi³ b³¹d mapowania lub odmapowania pamiêci urz¹dzenia. */
#define TSI148_ERROR_MAPPING       (-5)

/* Obszar pamiêci urz¹dzenia jest ju¿ zmapowany. */
#define TSI148_ERROR_ALREADY_MAPPED (-6)

/* Obszar pamiêci urz¹dzenia nie jest zmapowany. */
#define TSI148_ERROR_NOT_MAPPED    (-7)

/* Rozmiar obszaru pamiêci jest niewystarczaj¹cy. */
#define TSI148_ERROR_WRONG_SIZE    (-8)

/* Urz¹dzenie nie ma dostêpnego przerwania przydzielonego przez system. */
#define TSI148_ERROR_IRQ_UNAVAILABLE (-9)

/**************************************************************/
/* struct Tsi148_PCFS_Map                                     */
/* Opis: Definiuje mapê rejestrów konfiguracji PCI/X (PCFS)   */
/*       w obszarze pamiêci CRG (offsety CRG + 0x000..0x0FF). */
/* Pola struktury:                                            */
/* - DEVI_VENI – Device ID / Vendor ID (0x000);               */
/* - STAT_CMMD – Status / Command (0x004);                    */
/* - CLAS_REVI – Class Code / Revision ID (0x008);            */
/* - HEAD_MLAT_CLSZ – Header Type / Master Latency Timer /    */
/*   Cache Line Size (0x00C);                                 */
/* - MBARL, MBARU – Memory Base Address Lower/Upper (0x010);  */
/* - SUBI_SUBV – Subsystem ID / Subsystem Vendor ID (0x02C);  */
/* - CAPP – Capabilities Pointer (0x034);                     */
/* - MXLA_MNGN_INTP_INTL – Max Latency / Min Grant /          */
/*   Interrupt Pin / Interrupt Line (0x03C);                  */
/* - PCIXCAP, PCIXSTAT – PCI-X Capabilities / Status (0x040); */
/* - RESERVED_* – obszary zarezerwowane przestrzeni PCFS.     */
/**************************************************************/
typedef struct Tsi148_PCFS_Map {
    volatile uint32_t DEVI_VENI;           /* CRG + 0x000 */
    volatile uint32_t STAT_CMMD;           /* CRG + 0x004 */
    volatile uint32_t CLAS_REVI;           /* CRG + 0x008 */
    volatile uint32_t HEAD_MLAT_CLSZ;      /* CRG + 0x00C */
    volatile uint32_t MBARL;               /* CRG + 0x010 */
    volatile uint32_t MBARU;               /* CRG + 0x014 */
    volatile uint32_t RESERVED_018[5];     /* CRG + 0x018..0x028 */
    volatile uint32_t SUBI_SUBV;           /* CRG + 0x02C */
    volatile uint32_t RESERVED_030;        /* CRG + 0x030 */
    volatile uint32_t CAPP;                /* CRG + 0x034 */
    volatile uint32_t RESERVED_038;        /* CRG + 0x038 */
    volatile uint32_t MXLA_MNGN_INTP_INTL; /* CRG + 0x03C */
    volatile uint32_t PCIXCAP;             /* CRG + 0x040 */
    volatile uint32_t PCIXSTAT;            /* CRG + 0x044 */
    volatile uint32_t RESERVED_048[(0x100U - 0x048U) / sizeof(uint32_t)];
} Tsi148_PCFS_Map;

/**************************************************************/
/* struct Tsi148_Outbound_Map                                 */
/* Opis: Definiuje rejestry pojedynczego okna translacji      */
/*       wychodz¹cej (Master, PCI/X -> VMEbus) w grupie LCSR. */
/* Pola struktury:                                            */
/* - OTSAU, OTSAL – Outbound Translation Starting Address;    */
/* - OTEAU, OTEAL – Outbound Translation Ending Address;      */
/* - OTOFU, OTOFL – Outbound Translation Offset;              */
/* - OTBS – Outbound Translation 2eSST Broadcast Select;      */
/* - OTAT – Outbound Translation Attribute.                   */
/**************************************************************/
typedef struct Tsi148_Outbound_Map {
    volatile uint32_t OTSAU; /* +0x00 */
    volatile uint32_t OTSAL; /* +0x04 */
    volatile uint32_t OTEAU; /* +0x08 */
    volatile uint32_t OTEAL; /* +0x0C */
    volatile uint32_t OTOFU; /* +0x10 */
    volatile uint32_t OTOFL; /* +0x14 */
    volatile uint32_t OTBS;  /* +0x18 */
    volatile uint32_t OTAT;  /* +0x1C */
} Tsi148_Outbound_Map;

/**************************************************************/
/* struct Tsi148_Inbound_Map                                  */
/* Opis: Definiuje rejestry pojedynczego okna translacji      */
/*       przychodz¹cej (Slave, VMEbus -> PCI/X) w grupie LCSR.*/
/* Pola struktury:                                            */
/* - ITSAU, ITSAL – Inbound Translation Starting Address;     */
/* - ITEAU, ITEAL – Inbound Translation Ending Address;       */
/* - ITOFU, ITOFL – Inbound Translation Offset;               */
/* - ITAT – Inbound Translation Attribute;                    */
/* - RESERVED – s³owo zarezerwowane na koñcu bloku (+0x1C).   */
/**************************************************************/
typedef struct Tsi148_Inbound_Map {
    volatile uint32_t ITSAU;    /* +0x00 */
    volatile uint32_t ITSAL;    /* +0x04 */
    volatile uint32_t ITEAU;    /* +0x08 */
    volatile uint32_t ITEAL;    /* +0x0C */
    volatile uint32_t ITOFU;    /* +0x10 */
    volatile uint32_t ITOFL;    /* +0x14 */
    volatile uint32_t ITAT;     /* +0x18 */
    volatile uint32_t RESERVED; /* +0x1C */
} Tsi148_Inbound_Map;

/**************************************************************/
/* struct Tsi148_DMA_Map                                      */
/* Opis: Definiuje rejestry pojedynczego kontrolera DMA (0-1) */
/*       w grupie LCSR (offsety bazowe 0x500 oraz 0x580).     */
/* Pola struktury:                                            */
/* - DCTL, DSTA – DMA Control i DMA Status;                   */
/* - DCSAU, DCSAL – bie¿¹cy adres Ÿród³owy DMA;               */
/* - DCDAU, DCDAL – bie¿¹cy adres docelowy DMA;               */
/* - DCLAU, DCLAL – bie¿¹cy adres deskryptora listy;          */
/* - DSAU, DSAL – adres Ÿród³owy DMA;                         */
/* - DDAU, DDAL – adres docelowy DMA;                         */
/* - DSAT, DDAT – atrybuty Ÿród³a i miejsca docelowego;       */
/* - DNLAU, DNLAL – adres kolejnego deskryptora listy;        */
/* - DCNT – licznik bajtów transferu DMA;                     */
/* - DDBS – DMA Destination Broadcast Select;                 */
/* - RESERVED – obszar zarezerwowany (+0x48..+0x7C).          */
/**************************************************************/
typedef struct Tsi148_DMA_Map {
    volatile uint32_t DCTL;  /* +0x00 */
    volatile uint32_t DSTA;  /* +0x04 */
    volatile uint32_t DCSAU; /* +0x08 */
    volatile uint32_t DCSAL; /* +0x0C */
    volatile uint32_t DCDAU; /* +0x10 */
    volatile uint32_t DCDAL; /* +0x14 */
    volatile uint32_t DCLAU; /* +0x18 */
    volatile uint32_t DCLAL; /* +0x1C */
    volatile uint32_t DSAU;  /* +0x20 */
    volatile uint32_t DSAL;  /* +0x24 */
    volatile uint32_t DDAU;  /* +0x28 */
    volatile uint32_t DDAL;  /* +0x2C */
    volatile uint32_t DSAT;  /* +0x30 */
    volatile uint32_t DDAT;  /* +0x34 */
    volatile uint32_t DNLAU; /* +0x38 */
    volatile uint32_t DNLAL; /* +0x3C */
    volatile uint32_t DCNT;  /* +0x40 */
    volatile uint32_t DDBS;  /* +0x44 */
    volatile uint32_t RESERVED[(0x80U - 0x48U) / sizeof(uint32_t)];
} Tsi148_DMA_Map;

/**************************************************************/
/* struct Tsi148_LCSR_Map                                     */
/* Opis: Definiuje mapê rejestrów Local Control and Status    */
/*       (LCSR) w obszarze CRG (offsety CRG + 0x100..0x5FF).  */
/* Pola struktury:                                            */
/* - OUTBOUND[8] – okna translacji wychodz¹cej 0-7 (Master);  */
/* - VIACK1..VIACK7 – rejestry VMEbus IACK 1-7;               */
/* - RMWAU..RMWS – rejestry cykli Read-Modify-Write VMEbus;   */
/* - VMCTRL, VCTRL, VSTAT – kontrola i status VMEbus;         */
/* - PCSR – PCI/X Control / Status;                           */
/* - VMEFL – VMEbus Filter;                                   */
/* - VEAU, VEAL, VEAT – diagnostyka wyj¹tków VMEbus;          */
/* - EDPAU..EDPAT – diagnostyka b³êdów PCI/X;                 */
/* - INBOUND[8] – okna translacji przychodz¹cej 0-7 (Slave);  */
/* - GBAU, GBAL, GCSRAT – mapowanie GCSR od strony VMEbus;    */
/* - CBAU, CBAL, CRGAT – mapowanie CRG od strony VMEbus;      */
/* - CROU, CROL, CRAT – translacja CR/CSR od strony VMEbus;   */
/* - LMBAU, LMBAL, LMAT – Location Monitor;                   */
/* - BCU64, BCL64 – 64-bit Counter (w dokumentacji: 64BCU/L); */
/* - BPGTR, BPCTR, VICR – timery i sterownik przerwañ VMEbus; */
/* - INTEN, INTEO, INTS, INTC, INTM1, INTM2 – przerwania PCI; */
/* - DMA[2] – kontrolery DMA 0 i 1;                           */
/* - RESERVED_* – obszary zarezerwowane przestrzeni LCSR.     */
/**************************************************************/
typedef struct Tsi148_LCSR_Map {
    Tsi148_Outbound_Map OUTBOUND[8]; /* CRG + 0x100..0x1FC */
    volatile uint32_t RESERVED_200;  /* CRG + 0x200 */
    volatile uint32_t VIACK1;        /* CRG + 0x204 */
    volatile uint32_t VIACK2;        /* CRG + 0x208 */
    volatile uint32_t VIACK3;        /* CRG + 0x20C */
    volatile uint32_t VIACK4;        /* CRG + 0x210 */
    volatile uint32_t VIACK5;        /* CRG + 0x214 */
    volatile uint32_t VIACK6;        /* CRG + 0x218 */
    volatile uint32_t VIACK7;        /* CRG + 0x21C */
    volatile uint32_t RMWAU;         /* CRG + 0x220 */
    volatile uint32_t RMWAL;         /* CRG + 0x224 */
    volatile uint32_t RMWEN;         /* CRG + 0x228 */
    volatile uint32_t RMWC;          /* CRG + 0x22C */
    volatile uint32_t RMWS;          /* CRG + 0x230 */
    volatile uint32_t VMCTRL;        /* CRG + 0x234 */
    volatile uint32_t VCTRL;         /* CRG + 0x238 */
    volatile uint32_t VSTAT;         /* CRG + 0x23C */
    volatile uint32_t PCSR;          /* CRG + 0x240 */
    volatile uint32_t RESERVED_244[3]; /* CRG + 0x244..0x24C */
    volatile uint32_t VMEFL;         /* CRG + 0x250 */
    volatile uint32_t RESERVED_254[3]; /* CRG + 0x254..0x25C */
    volatile uint32_t VEAU;          /* CRG + 0x260 */
    volatile uint32_t VEAL;          /* CRG + 0x264 */
    volatile uint32_t VEAT;          /* CRG + 0x268 */
    volatile uint32_t RESERVED_26C;  /* CRG + 0x26C */
    volatile uint32_t EDPAU;         /* CRG + 0x270 */
    volatile uint32_t EDPAL;         /* CRG + 0x274 */
    volatile uint32_t EDPXA;         /* CRG + 0x278 */
    volatile uint32_t EDPXS;         /* CRG + 0x27C */
    volatile uint32_t EDPAT;         /* CRG + 0x280 */
    volatile uint32_t RESERVED_284[(0x300U - 0x284U) / sizeof(uint32_t)];
    Tsi148_Inbound_Map INBOUND[8];   /* CRG + 0x300..0x3FC */
    volatile uint32_t GBAU;          /* CRG + 0x400 */
    volatile uint32_t GBAL;          /* CRG + 0x404 */
    volatile uint32_t GCSRAT;        /* CRG + 0x408 */
    volatile uint32_t CBAU;          /* CRG + 0x40C */
    volatile uint32_t CBAL;          /* CRG + 0x410 */
    volatile uint32_t CRGAT;         /* CRG + 0x414 */
    volatile uint32_t CROU;          /* CRG + 0x418 */
    volatile uint32_t CROL;          /* CRG + 0x41C */
    volatile uint32_t CRAT;          /* CRG + 0x420 */
    volatile uint32_t LMBAU;         /* CRG + 0x424 */
    volatile uint32_t LMBAL;         /* CRG + 0x428 */
    volatile uint32_t LMAT;          /* CRG + 0x42C */
    volatile uint32_t BCU64;         /* CRG + 0x430 (64BCU w manualu) */
    volatile uint32_t BCL64;         /* CRG + 0x434 (64BCL w manualu) */
    volatile uint32_t BPGTR;         /* CRG + 0x438 */
    volatile uint32_t BPCTR;         /* CRG + 0x43C */
    volatile uint32_t VICR;          /* CRG + 0x440 */
    volatile uint32_t RESERVED_444;  /* CRG + 0x444 */
    volatile uint32_t INTEN;         /* CRG + 0x448 */
    volatile uint32_t INTEO;         /* CRG + 0x44C */
    volatile uint32_t INTS;          /* CRG + 0x450 */
    volatile uint32_t INTC;          /* CRG + 0x454 */
    volatile uint32_t INTM1;         /* CRG + 0x458 */
    volatile uint32_t INTM2;         /* CRG + 0x45C */
    volatile uint32_t RESERVED_460[(0x500U - 0x460U) / sizeof(uint32_t)];
    Tsi148_DMA_Map DMA[2];           /* CRG + 0x500..0x5FC */
} Tsi148_LCSR_Map;

/**************************************************************/
/* struct Tsi148_GCSR_Map                                     */
/* Opis: Definiuje mapê rejestrów Global Control and Status   */
/*       (GCSR) w obszarze CRG (offsety CRG + 0x600..0x61F).  */
/* Pola struktury:                                            */
/* - DEVI_VENI – Device ID / Vendor ID (0x600);               */
/* - GCTRL – Control and Status / GA / REVID (0x604);         */
/* - SEMAR0 – Semaphore Registers 0-3 (0x608);                */
/* - SEMAR1 – Semaphore Registers 4-7 (0x60C);                */
/* - MBOX[4] – Mail Box Registers 0-3 (0x610..0x61C).         */
/**************************************************************/
typedef struct Tsi148_GCSR_Map {
    volatile uint32_t DEVI_VENI; /* CRG + 0x600 */
    volatile uint32_t GCTRL;     /* CRG + 0x604 */
    volatile uint32_t SEMAR0;    /* CRG + 0x608 */
    volatile uint32_t SEMAR1;    /* CRG + 0x60C */
    volatile uint32_t MBOX[4];   /* CRG + 0x610..0x61C */
} Tsi148_GCSR_Map;

/**************************************************************/
/* struct Tsi148_CSR_Map                                      */
/* Opis: Definiuje mapê rejestrów CR/CSR Control and Status   */
/*       (CSR) w obszarze CRG (offsety CRG + 0xC00..0xFFF).   */
/* Pola struktury:                                            */
/* - RESERVED – obszar zarezerwowany (0xC00..0xFF0);          */
/* - CSRBCR – CR/CSR Bit Clear Register (0xFF4);              */
/* - CSRBSR – CR/CSR Bit Set Register (0xFF8);                */
/* - CBAR – CR/CSR Base Address Register (0xFFC).             */
/**************************************************************/
typedef struct Tsi148_CSR_Map {
    volatile uint32_t RESERVED[(0xFF4U - 0xC00U) / sizeof(uint32_t)];
    volatile uint32_t CSRBCR; /* CRG + 0xFF4 */
    volatile uint32_t CSRBSR; /* CRG + 0xFF8 */
    volatile uint32_t CBAR;   /* CRG + 0xFFC */
} Tsi148_CSR_Map;

/**************************************************************/
/* struct Tsi148_Register_Map                                 */
/* Opis: Definiuje pe³n¹ mapê rejestrów mostka TSI148         */
/*       w 4 KB obszarze pamiêci CRG (0x000..0xFFF) zgodnie   */
/*       z rozdzia³em 10. dokumentacji Tsi148_User_Manual.pdf.*/
/* Pola struktury:                                            */
/* - PCFS – PCI/X Configuration Space (0x000..0x0FF);         */
/* - LCSR – Local Control and Status Registers (0x100..0x5FF);*/
/* - GCSR – Global Control and Status Registers (0x600..0x61F);*/
/* - RESERVED – obszar zarezerwowany (0x620..0xBFF);          */
/* - CSR – CR/CSR Control and Status Registers (0xC00..0xFFF).*/
/* Uwagi:                                                     */
/* - Pola oznaczone volatile umo¿liwiaj¹ bezpoœredni dostêp   */
/*   do rejestrów sprzêtowych bez u¿ycia rêcznych offsetów.   */
/**************************************************************/
typedef struct Tsi148_Register_Map {
    Tsi148_PCFS_Map PCFS; /* CRG + 0x000..0x0FF (256 B) */
    Tsi148_LCSR_Map LCSR; /* CRG + 0x100..0x5FF (1280 B) */
    Tsi148_GCSR_Map GCSR; /* CRG + 0x600..0x61F (32 B) */
    volatile uint32_t RESERVED[(0xC00U - 0x620U) / sizeof(uint32_t)];
    Tsi148_CSR_Map CSR;   /* CRG + 0xC00..0xFFF (1024 B) */
} Tsi148_Register_Map;

/**************************************************************/
/* struct Tsi148_Device                                       */
/* Opis: Przechowuje informacje o urz¹dzeniu TSI148 oraz      */
/*       zasoby potrzebne do komunikacji z urz¹dzeniem.       */
/* Pola struktury:                                            */
/* - tsi148_vendor_id – identyfikator producenta PCI;         */
/* - tsi148_device_id – identyfikator urz¹dzenia PCI;         */
/* - tsi148_pci_base_address – adres bazowy urz¹dzenia PCI;   */
/* - tsi148_cpu_base_address – fizyczny adres bazowy pamiêci  */
/*   urz¹dzenia widziany przez procesor;                      */
/* - tsi148_memory_size – rozmiar obszaru pamiêci urz¹dzenia; */
/* - tsi148_bar0_is_memory – informacja, czy BAR0 wskazuje    */
/*   obszar pamiêci;                                          */
/* - tsi148_qnx_irq – numer przerwania przydzielony przez QNX;*/
/* - tsi148_pci_interrupt_line – numer linii przerwania PCI;  */
/* - tsi148_interrupt_pin – numer pinu przerwania PCI;        */
/* - tsi148_pci_config_interrupt – zawartoœæ rejestru         */
/*   konfiguracji przerwañ PCI;                               */
/* - tsi148_bus_number – numer magistrali PCI;                */
/* - tsi148_dev_func – numer urz¹dzenia i funkcji PCI;        */
/* - tsi148_pci_handle – uchwyt do urz¹dzenia PCI;            */
/* - tsi148_pci_server_handle – uchwyt do serwera PCI;        */
/* - tsi148_pci_server_attached – informacja o po³¹czeniu     */
/*   z serwerem PCI;                                          */
/* - tsi148_mapping_base – adres pocz¹tku zmapowanej pamiêci; */
/* - tsi148_registers – wskaŸnik do mapy rejestrów TSI148;    */
/* - tsi148_mapped – informacja o stanie mapowania pamiêci;   */
/* - tsi148_last_errno – kod b³êdu systemowego errno          */
/*   z ostatniej nieudanej operacji mapowania lub odmapowania.*/
/**************************************************************/
typedef struct Tsi148_Device {
    uint16_t tsi148_vendor_id;
    uint16_t tsi148_device_id;

    /* PCI bus address and CPU physical address are not interchangeable. */
    uint64_t tsi148_pci_base_address;
    uint64_t tsi148_cpu_base_address;
    uint32_t tsi148_memory_size;
    int tsi148_bar0_is_memory;

    /* QNX-allocated interrupt number, and PCI config-space bytes. */
    uint32_t tsi148_qnx_irq;
    uint8_t tsi148_pci_interrupt_line;
    uint8_t tsi148_interrupt_pin;
    uint32_t tsi148_pci_config_interrupt;

    unsigned tsi148_bus_number;
    unsigned tsi148_dev_func;

    void* tsi148_pci_handle;
    unsigned tsi148_pci_server_handle;
    int tsi148_pci_server_attached;

    void* tsi148_mapping_base;
    volatile Tsi148_Register_Map* tsi148_registers;
    int tsi148_mapped;
    /* errno from the most recent map/unmap failure; zero otherwise. */
    int tsi148_last_errno;
} Tsi148_Device;

/**************************************************************/
/* void Tsi148_Init(Tsi148_Device *);                         */
/* Opis: Inicjalizuje strukturê urz¹dzenia TSI148 poprzez     */
/*       wyzerowanie wszystkich jej pól.                      */
/* Parametry wejœciowe:                                       */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia,      */
/*   która ma zostaæ zainicjalizowana.                        */
/* Parametry wyjœciowe:                                       */
/* - Tsi148_Device * – zainicjalizowana struktura urz¹dzenia. */
/* Wartoœæ zwracana:                                          */
/* - void – funkcja nie zwraca ¿adnej wartoœci.               */
/**************************************************************/
void Tsi148_Init(Tsi148_Device* tsi148_device);

/**************************************************************/
/* int32_t Tsi148_Find_Device(Tsi148_Device *);                */
/* Opis: Wyszukuje urz¹dzenie TSI148 na magistrali PCI na      */
/*       podstawie identyfikatorów producenta i urz¹dzenia.    */
/*       Zapisuje informacje o znalezionym urz¹dzeniu          */
/*       w przekazanej strukturze.                             */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia.       */
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura zawieraj¹ca informacje        */
/*   o znalezionym urz¹dzeniu i uchwyty PCI.                   */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – urz¹dzenie zosta³o znalezione;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr       */
/*                                lub stan struktury;          */
/*   TSI148_ERROR_PCI – b³¹d po³¹czenia z serwerem PCI;        */
/*   TSI148_ERROR_NOT_FOUND – nie znaleziono urz¹dzenia.       */
/**************************************************************/
int32_t Tsi148_Find_Device(Tsi148_Device* tsi148_device);

/**************************************************************/
/* int32_t Tsi148_Read_PCI_Config32(Tsi148_Device *,           */
/*                                  uint32_t, uint32_t *);     */
/* Opis: Odczytuje 32-bitow¹ wartoœæ z wybranego rejestru      */
/*       przestrzeni konfiguracyjnej urz¹dzenia PCI.           */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* - uint32_t – przesuniêcie (offset) rejestru w przestrzeni   */
/*   konfiguracyjnej PCI;                                      */
/* Parametry wyjœciowe:                                        */
/* - uint32_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisana odczytana wartoœæ 32-bitowa.                     */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owe parametry      */
/*                                lub offset;                  */
/*   TSI148_ERROR_PCI – b³¹d odczytu konfiguracji PCI.         */
/**************************************************************/
int32_t Tsi148_Read_PCI_Config32(
    Tsi148_Device* tsi148_device,
    uint32_t config_offset,
    uint32_t* config_value);

/**************************************************************/
/* int32_t Tsi148_Get_PCI_Base_Address(Tsi148_Device *,        */
/*                                     uint64_t *);            */
/* Opis: Odczytuje 64-bitowy adres bazowy PCI mostka TSI148    */
/*       z rejestrów konfiguracyjnych MBARL i MBARU.           */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* Parametry wyjœciowe:                                        */
/* - uint64_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisany odczytany adres bazowy PCI;                      */
/* - Tsi148_Device * – struktura z zaktualizowanym polem       */
/*   tsi148_pci_base_address.                                  */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   pozosta³e kody – b³êdy przekazane z funkcji               */
/*   Tsi148_Read_PCI_Config32.                                 */
/**************************************************************/
int32_t Tsi148_Get_PCI_Base_Address(
    Tsi148_Device* tsi148_device,
    uint64_t* pci_base_address);

/**************************************************************/
/* int32_t Tsi148_Get_IRQ(Tsi148_Device *, uint32_t *);        */
/* Opis: Odczytuje informacje o przerwaniu przypisanym         */
/*       urz¹dzeniu TSI148 oraz zwraca numer przerwania        */
/*       przydzielony przez system QNX.                        */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* Parametry wyjœciowe:                                        */
/* - uint32_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisany numer przerwania;                                */
/* - Tsi148_Device * – aktualizowane informacje o konfiguracji */
/*   przerwañ PCI.                                             */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   TSI148_ERROR_PCI – b³¹d dostêpu do urz¹dzenia PCI;        */
/*   TSI148_ERROR_IRQ_UNAVAILABLE – brak dostêpnego przerwania.*/
/**************************************************************/
int32_t Tsi148_Get_IRQ(
    Tsi148_Device* tsi148_device,
    uint32_t* irq_value);

/**************************************************************/
/* int32_t Tsi148_Map(Tsi148_Device *);                         */
/* Opis: Mapuje obszar pamiêci rejestrów mostka TSI148 do       */
/*       przestrzeni adresowej procesu, umo¿liwiaj¹c dostêp     */
/*       do rejestrów urz¹dzenia.                               */
/* Parametry wejœciowe:                                         */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148. */
/* Parametry wyjœciowe:                                         */
/* - Tsi148_Device * – struktura z zapisanym adresem mapowania  */
/*   i wskaŸnikiem do mapy rejestrów.                           */
/* Wartoœæ zwracana:                                            */
/* - int32_t – kod wyniku operacji:                             */
/*   TSI148_SUCCESS – mapowanie zakoñczone powodzeniem;         */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;       */
/*   TSI148_ERROR_ALREADY_MAPPED – pamiêæ jest ju¿ zmapowana;   */
/*   TSI148_ERROR_MAPPING – b³¹d mapowania pamiêci;             */
/*   TSI148_ERROR_WRONG_SIZE – niewystarczaj¹cy rozmiar pamiêci.*/
/**************************************************************/
int32_t Tsi148_Map(Tsi148_Device* tsi148_device);

/**************************************************************/
/* int32_t Tsi148_Unmap(Tsi148_Device *);                      */
/* Opis: Usuwa mapowanie obszaru pamiêci rejestrów mostka      */
/*       TSI148 z przestrzeni adresowej procesu.               */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148.*/
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura z wyzerowanymi wskaŸnikami    */
/*   mapowania oraz informacj¹ o jego usuniêciu.               */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odmapowanie zakoñczone powodzeniem;      */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   TSI148_ERROR_NOT_MAPPED – obszar nie jest zmapowany;      */
/*   TSI148_ERROR_MAPPING – b³¹d usuwania mapowania pamiêci.   */
/**************************************************************/
int32_t Tsi148_Unmap(Tsi148_Device* tsi148_device);

/**************************************************************/
/* int32_t Tsi148_Read32(Tsi148_Device *,                      */
/*                       volatile uint32_t *, uint32_t *);     */
/* Opis: Odczytuje 32-bitow¹ wartoœæ z rejestru mostka TSI148. */
/*       Przed odczytem sprawdza poprawnoœæ adresu rejestru.   */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* - volatile uint32_t * – adres rejestru, z którego zostanie  */
/*   odczytana wartoœæ.                                        */
/* Parametry wyjœciowe:                                        */
/* - uint32_t * – wskaŸnik na zmienn¹, do której zostanie      */
/*   zapisana odczytana wartoœæ rejestru.                      */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – odczyt zakoñczony powodzeniem;           */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr lub   */
/*                                adres rejestru;              */
/*   TSI148_ERROR_NOT_MAPPED – pamiêæ rejestrów nie jest       */
/*                             zmapowana.                      */
/**************************************************************/
int32_t Tsi148_Read32(
    Tsi148_Device* tsi148_device,
    volatile uint32_t* register_address,
    uint32_t* register_value);

/**************************************************************/
/* int32_t Tsi148_Write32(Tsi148_Device *,                     */
/*                        volatile uint32_t *, uint32_t);      */
/* Opis: Zapisuje 32-bitow¹ wartoœæ do wskazanego rejestru     */
/*       mostka TSI148. Przed zapisem sprawdza poprawnoœæ      */
/*       adresu rejestru.                                      */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148;*/
/* - volatile uint32_t * – adres rejestru, do którego zostanie */
/*   zapisana wartoœæ;                                         */
/* - uint32_t – 32-bitowa wartoœæ przeznaczona do zapisu.      */
/* Parametry wyjœciowe:                                        */
/* - brak.                                                     */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – zapis zakoñczony powodzeniem;            */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr lub   */
/*                                adres rejestru;              */
/*   TSI148_ERROR_NOT_MAPPED – pamiêæ rejestrów nie jest       */
/*                             zmapowana.                      */
/**************************************************************/
int32_t Tsi148_Write32(
    Tsi148_Device* tsi148_device,
    volatile uint32_t* register_address,
    uint32_t register_value);

/**************************************************************/
/* int32_t Tsi148_Close(Tsi148_Device *);                      */
/* Opis: Zamyka dostêp do urz¹dzenia TSI148. Usuwa mapowanie   */
/*       pamiêci rejestrów, od³¹cza urz¹dzenie PCI oraz        */
/*       od³¹cza serwer PCI.                                   */
/* Parametry wejœciowe:                                        */
/* - Tsi148_Device * – wskaŸnik do struktury urz¹dzenia TSI148,*/
/*   której zasoby maj¹ zostaæ zwolnione.                      */
/* Parametry wyjœciowe:                                        */
/* - Tsi148_Device * – struktura z wyzerowanymi uchwytami      */
/*   i wskaŸnikami zwolnionych zasobów.                        */
/* Wartoœæ zwracana:                                           */
/* - int32_t – kod wyniku operacji:                            */
/*   TSI148_SUCCESS – zamkniêcie zakoñczone powodzeniem;       */
/*   TSI148_ERROR_INVALID_PARAM – nieprawid³owy parametr;      */
/*   pozosta³e kody – b³êdy przekazane z funkcji Tsi148_Unmap. */
/**************************************************************/
int32_t Tsi148_Close(Tsi148_Device* tsi148_device);

#endif