#! /usr/bin/python3
import os

#print("pid:", os.getpid())
ACDDevice = "/dev/acdd"
if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)
	
try:
	fd = os.open(ACDDevice, os.O_RDWR)
	print(f"{ACDDevice} opened")
	os.write(fd, b"test_1_")
	#~ s = os.read(fd, 4)
	#~ s += os.read(fd, 4)
	#~ print(f"read[{len(s)}]:{s}")
	os.write(fd, b"test\n")
	s = os.read(fd, 256)
	print(f"read[{len(s)}]:{s}")
finally:
	os.close(fd)