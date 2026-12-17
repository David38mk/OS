KDIR ?= /lib/modules/$(shell uname -r)/build
obj-m += Z1.o Z1_S.o

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
