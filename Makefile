TARGET = EBOOT
OBJS = main.o

CFLAGS = -O2 -G0 -Wall
ASFLAGS = $(CFLAGS)
BUILD_PRX = 1
PSP_FW_VERSION = 660

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Adventure of the Kingdom

LIBS = -lpspgu -lpspgum -lpspge -lpspdisplay -lpspctrl -lm

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
