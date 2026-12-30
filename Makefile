TARGET = blocolandia
OBJS = main.o
CFLAGS = -O3 -G0
BUILD_PRX = 1
LIBS = -lpspgum -lpspgu -lpspaudio -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Blocolandia PSP Edition
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
