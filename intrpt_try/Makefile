obj-m+=basic_intrpt.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

claen:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
