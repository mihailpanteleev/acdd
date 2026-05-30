#! /usr/bin/python3
import os
import datetime
import time
import threading


def writer(fd: int, count:int, thr_nr):
	for i in range(count):
		now = datetime.datetime.now()
		print(f"#{thr_nr} {now}")
		os.write(fd, str(now).encode("utf-8"))
		time.sleep(1)
	

def reader(fd: int, count:int):
	for i in range(count):
		s = bytes()
		while True:
			s = os.read(fd, 256)
			if s:
				break
			time.sleep(0.1)
		print(s)	


def test_1():	
	print("Test 1: simple write-then-read")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		a = b"test_1\n"
		os.write(fd, a)
		s = os.read(fd, 256)
		#~ print(f"read[{len(s)}]:{s}")
		if a == s:
			print("Test 1: passed")
		else:
			print("Test 1: failed")
	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_2():	
	print("Test 2: write-write-write-then-read")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		a = [b"test_2 ", b"test_2 ", b"test\n"]
		os.write(fd, a[0])
		os.write(fd, a[1])
		os.write(fd, a[2])
		s = os.read(fd, 256)
		#~ print(f"read[{len(s)}]:{s}")
		if (a[0] + a[1] + a[2]) == s:
			print("Test 2: passed")
		else:
			print("Test 2: failed")
	finally:
		os.close(fd)


def test_3():	
	print("Test 3: producer-consumer threads")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		t_w1 = threading.Thread(target=writer, args=(fd,3, 1))
		t_w2 = threading.Thread(target=writer, args=(fd,3, 2))
		t_r = threading.Thread(target=reader, args=(fd,3))
		t_r.start()
		t_w1.start()
		t_w2.start()
		t_r.join()
		t_w1.join()
		t_w2.join()

	finally:
		os.close(fd)


#print("pid:", os.getpid())
ACDDevice = "/dev/acdd"
if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)

test_1()
test_2()
test_3()
