#! /usr/bin/python3
import os
import datetime
import time
import hashlib
import fcntl


def write_with_check(fd, a):
	written = os.write(fd, a)
	if written != len(a):
		print(f"error: written={written}")

def read_all(fd, sz):
	s=b""
	while True:
		s1 = os.read(fd, sz)
		if not s1:
			break
		s += s1
	return s


def test_1():	
	print("Test 1: simple write-then-read")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		
		a = b"1"*128
		write_with_check(fd, a)

		s = read_all(fd, 256)
		#~ print(f"read[{len(s)}]:{s}")
		if a == s:
			print("Test 1a: passed")
		else:
			print("Test 1a: failed")

		a = b"123"*42
		write_with_check(fd, a)

		s = read_all(fd, 64)
		#~ print(f"read[{len(s)}]:{s}")
		if a == s:
			print("Test 1b: passed")
		else:
			print("Test 1b: failed")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_2():	
	print("Test 2: write-write-write-then-read")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		a = [b"0123456789abcd\n"*20, b"test_2\n"*25, b"test_3\n"*50]
		write_with_check(fd, a[0])
		write_with_check(fd, a[1])
		write_with_check(fd, a[2])
		s = read_all(fd, 256)
		print(f"read[{len(s)}]:{s}")
		if (a[0] + a[1] + a[2]) == s:
			print("Test 2: passed")
		else:
			print("Test 2: failed")
	finally:
		os.close(fd)


def test_4():	
	print("Test 4: text-to-md5")
	with open("/sys/module/acdd/parameters/func", "w") as func:
		func.write("5")
		func.flush()
	with open("/sys/module/acdd/parameters/func", "r") as func:
		func_txt = func.read()
		if func_txt != "5 (to_md5)":
			print(f"test_4 failed: {func_txt}")
			return
		
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		a = b"hello world"
		write_with_check(fd, a)

		s = read_all(fd, 16)
		print(f"read[{len(s)}]:{s.hex()}")
		
		a_md5 = hashlib.md5(a).digest()
		print(f"calc[{len(a_md5)}]:{a_md5.hex()}")
		
		if a_md5 == s:
			print("Test 4: passed")
		else:
			print("Test 4: failed")

		a = b"the world is mine!"
		write_with_check(fd, a)

		s = read_all(fd, 8)
		print(f"read[{len(s)}]:{s.hex()}")
		
		a_md5 = hashlib.md5(a).digest()
		print(f"calc[{len(a_md5)}]:{a_md5.hex()}")
		
		if a_md5 == s:
			print("Test 4: passed")
		else:
			print("Test 4: failed")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_5():	
	print("Test 5: text-to-sha256")
	with open("/sys/module/acdd/parameters/func", "w") as func:
		func.write("6")
		func.flush()
	with open("/sys/module/acdd/parameters/func", "r") as func:
		func_txt = func.read()
		if func_txt != "6 (to_SHA256)":
			print(f"test_5 failed: {func_txt}")
			return
		
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		a = b"hello world"
		write_with_check(fd, a)

		s = read_all(fd, 8)
		print(f"read[{len(s)}]:{s.hex()}")
		
		a_sha256 = hashlib.sha256(a).digest()
		print(f"calc[{len(a_sha256)}]:{a_sha256.hex()}")
		
		if a_sha256 == s:
			print("Test 5: passed")
		else:
			print("Test 5: failed")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_6():	
	print("Test 6: ioctl")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		res = fcntl.fcntl(fd, 10, 0)
		print(res)

	except FileNotFoundError as e:
		print(e.strerror)
	except OSError as e:
		print(e.strerror)
	finally:
		os.close(fd)


ACDDevice = "/dev/acdd"
if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)

#~ test_1()
#~ test_2()
#~ test_4()
#~ test_5()
test_6()