#! /usr/bin/python3
import os

print("pid:", os.getpid())
ACDDevice = "/dev/acdd"
if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)
	
with open(ACDDevice, "r+b", buffering=0) as f:
	print(f"{ACDDevice} opened")
	f.write(b"test_test")
	s = f.read()
	print("s:", s)
