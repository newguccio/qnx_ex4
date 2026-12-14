# Zadanie 4 - QNX Neutrino 6.5.0 (x86)
#
# Na QNX (Twoje prawdziwe ZAD1 + mock ZAD2/ZAD3):
#     make
# Gdy dopiszesz ZAD2 i ZAD3, podaj ich pliki zamiast mocka, np.:
#     make ZAD23="tsi148_windows.c tsi148_irq.c"
#
# Na zwyklym PC z Linuksem (mock wszystkich zadan 1-3):
#     make pc

CC      = qcc
CFLAGS  = -Vgcc_ntox86 -Wall -O2
LDLIBS  = -lm

ZAD1    = tsi148_api.c
ZAD23   = vme_mock_zad23.c
ZAD4    = avme9660.c cio32.c ip235.c test_zad4.c

test_zad4: $(ZAD4) $(ZAD1) $(ZAD23) *.h
	$(CC) $(CFLAGS) -o $@ $(ZAD4) $(ZAD1) $(ZAD23) $(LDLIBS)

pc:
	gcc -Wall -O2 -I. -Ipc_test -o test_zad4_pc $(ZAD4) pc_test/vme_mock_zad1.c \
	    vme_mock_zad23.c -lm -lpthread

clean:
	rm -f test_zad4 test_zad4_pc *.o
