KDIR= /lib/modules/$(shell uname -r)/build
PWD= $(shell pwd)

%.dtbo: %.dtso
	dtc -O dtb -o $@ -@ $<

all: $(dtbo-y)
	$(MAKE) -C $(KDIR) M=$(PWD) modules

install:
	$(MAKE) -C $(KDIR) M=$(PWD) modules_install
	depmod -a

clean:
	rm -f *~ Module.markers Modules.symvers
	rm -f *.dtbo
	$(MAKE) -C $(KDIR) M=$(PWD) clean

tempmon: tempmon.o
	$(LD) -o $@ $<
