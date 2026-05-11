PWD := $(shell pwd)
KERNEL_DIR ?= /lib/modules/$(shell uname -r)/build
MOD_NAME := acdd

build:
	$(MAKE) -C $(KERNEL_DIR) M=$(PWD)
	
clean:
	$(MAKE) -C $(KERNEL_DIR) M=$(PWD) clean

start:
	insmod $(MOD_NAME).ko

stop:
	rmmod $(MOD_NAME)
