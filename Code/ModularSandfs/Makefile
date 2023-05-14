obj-m += sandfs.o
sandfs-objs := dentry.o file.o inode.o supporter.o bpf.o main.o super.o lookup.o mmap.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean