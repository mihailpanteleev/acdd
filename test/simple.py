#! /usr/bin/python3
import os
import fcntl


FUNC_ECHO = 0
FUNC_TO_HEX = 1
FUNC_FROM_HEX = 2
FUNC_TO_BASE64 = 3
FUNC_FROM_BASE64 = 4
FUNC_TO_MD5 = 5
FUNC_TO_SHA256 = 6
FUNC_ENCRYPT_AES = 7
FUNC_DECRYPT_AES = 8

ACDD_SET_FUNC = 1074028800

ACDDevice = "/dev/acdd"

if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)

try:
	fd = os.open(ACDDevice, os.O_RDWR)
	
	fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_ECHO)
	
	a = b"1"*65
	os.write(fd, a)
	print(f"written[{len(a)}]:{a}")

	s = os.read(fd, 256)
	print(f"read[{len(s)}]:{s}")

except FileNotFoundError as e:
	print(e.strerror)
finally:
	os.close(fd)


