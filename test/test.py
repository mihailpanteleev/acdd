#! /usr/bin/python3
import os
import hashlib
import fcntl
import base64
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes


AES_BLOCKSIZE = 16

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
PARAM_FUNC = "/sys/module/acdd/parameters/func"
PARAM_RESET = "/sys/module/acdd/parameters/reset"


if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)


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


def test_1_echo():	
	TEST = "Test 1"
	print(f"{TEST}: simple write-then-read")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		
		a = b"1"*128
		write_with_check(fd, a)

		s = read_all(fd, 256)
		#~ print(f"read[{len(s)}]:{s}")
		if a == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

		a = b"123"*42
		write_with_check(fd, a)

		s = read_all(fd, 64)
		#~ print(f"read[{len(s)}]:{s}")
		if a == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_2_echo():	
	TEST = "Test 2"
	print(f"{TEST}: write-write-write-then-read")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)
		a = [b"0123456789abcd\n"*20, b"test_2_echo\n"*25, b"test_3\n"*50]
		write_with_check(fd, a[0])
		write_with_check(fd, a[1])
		write_with_check(fd, a[2])
		s = read_all(fd, 256)
		#~ print(f"read[{len(s)}]:{s}")
		if (a[0] + a[1] + a[2]) == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")
	finally:
		os.close(fd)


def test_3_md5():	
	TEST = "Test 3"
	print(f"{TEST}: to md5")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_TO_MD5) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "5 (to_md5)":
				print(f"{TEST} FAILED: {func_txt}")
				return

		a = b"hello world"
		write_with_check(fd, a)

		s = read_all(fd, 16)
		print(f"read[{len(s)}]:{s.hex()}")
		
		a_md5 = hashlib.md5(a).digest()
		print(f"calc[{len(a_md5)}]:{a_md5.hex()}")
		
		if a_md5 == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_4_sha256():	
	TEST = "Test 4"
	print(f"{TEST}: to sha256")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_TO_SHA256) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "6 (to_SHA256)":
				print(f"{TEST} FAILED: {func_txt}")
				return
		
		a = b"hello world"
		write_with_check(fd, a)

		s = read_all(fd, 8)
		print(f"read[{len(s)}]:{s.hex()}")
		
		a_sha256 = hashlib.sha256(a).digest()
		print(f"calc[{len(a_sha256)}]:{a_sha256.hex()}")
		
		if a_sha256 == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_5_to_hex():	
	TEST = "Test 5"
	print(f"{TEST}: text-to-hex")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_TO_HEX) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "1 (to_hex)":
				print(f"{TEST} FAILED: {func_txt}")
				return
		
		a = b"hello world"
		write_with_check(fd, a)

		s = read_all(fd, 32).decode("ascii")
		print(f"read[{len(s)}]:{s}")
		
		a_hex = a.hex()
		print(f"calc[{len(a_hex)}]:{a_hex}")
		
		if a_hex == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_6_to_base64():	
	TEST = "Test 6"
	print(f"{TEST}: to base64")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_TO_BASE64) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "3 (to_base64)":
				print(f"{TEST} FAILED: {func_txt}")
				return
		
		a = b"hello world"
		write_with_check(fd, a)

		s = read_all(fd, 32)
		print(f"read[{len(s)}]:{s}")
		
		a_b64 = base64.b64encode(a)
		print(f"calc[{len(a_b64)}]:{a_b64}")
		
		if a_b64 == s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_7_from_base64():	
	TEST = "Test 7"
	print(f"{TEST}: from base64")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_FROM_BASE64) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "4 (from_base64)":
				print(f"{TEST} FAILED: {func_txt}")
				return
		
		a = b"hello world"
		a_b64 = base64.b64encode(a)

		write_with_check(fd, a_b64)

		s = read_all(fd, 32)
		print(f"read[{len(s)}]:{s}")
		print(f"calc[{len(a)}]:{a}")
		
		if a== s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_8_from_hex():	
	TEST = "Test 8"
	print(f"{TEST}: from hex")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_FROM_HEX) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "2 (from_hex)":
				print(f"{TEST} FAILED: {func_txt}")
				return
		
		a = b"hello world"
		a_hex= a.hex()
		
		#~ print(a_hex)

		write_with_check(fd, a_hex.encode('ascii'))

		s = read_all(fd, 32)
		print(f"read[{len(s)}]:{s}")
		print(f"calc[{len(a)}]:{a}")
		
		if a== s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_9_encrypt():	
	TEST = "Test 9"
	print(f"{TEST}: encrypt AES")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_ENCRYPT_AES) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "7 (encrypt_AES)":
				print(f"{TEST} FAILED: {func_txt}")
				return
				
		a = b"hello world     "

		write_with_check(fd, a)
		
		# ECB requires padding!
		remainder = len(a) % AES_BLOCKSIZE
		if remainder != 0:
			padding = AES_BLOCKSIZE - remainder
			a += b"\0" * padding
			print(f"with padding [len(a)]:{a}")

		key = b"0123456789abcdef"
		IV = b"0" * 16
		cipher = Cipher(algorithms.AES(key), modes.CBC(IV))
		#~ cipher = Cipher(algorithms.AES(key), modes.ECB())

		encryptor = cipher.encryptor()
		a_enc = encryptor.update(a) + encryptor.finalize()
		print(f"enc [{len(a_enc)}]:{a_enc.hex()}")
		
		#~ decryptor = cipher.decryptor()
		#~ a_dec = decryptor.update(a_enc) + decryptor.finalize()
		#~ print(a_dec)


		s = read_all(fd, 32)
		print(f"read[{len(s)}]:{s.hex()}")
		
		decryptor = cipher.decryptor()
		s_dec = decryptor.update(s) + decryptor.finalize()
		print(f"dec [{len(s_dec)}]:{s_dec}")

		print(f"calc[{len(a_enc)}]:{a_enc.hex()}")


		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_DECRYPT_AES) != 0:
			print("ioctl() FAILED")
			return

		write_with_check(fd, s)
		d = read_all(fd, 32)
		print(f"read[{len(d)}]:{d}")

		
		#~ if a_enc == s:
			#~ print(f"{TEST}: passed")
		#~ else:
			#~ print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


def test_10_decrypt():	
	TEST = "Test 9"
	print(f"{TEST}: decrypt AES ECB")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_DECRYPT_AES) != 0:
			print("ioctl() FAILED")
			return
		with open(PARAM_FUNC, "r") as func:
			func_txt = func.read()
			if func_txt != "8 (decrypt_AES)":
				print(f"{TEST} FAILED: {func_txt}")
				return
				
		a = b"hello world"
		
		# ECB requires padding!
		padding = AES_BLOCKSIZE - (len(a) % AES_BLOCKSIZE)
		if padding != 0:
			a += b"\0" * padding

		key = b"0123456789abcdef"
		cipher = Cipher(algorithms.AES(key), modes.ECB())

		encryptor = cipher.encryptor()
		a_enc = encryptor.update(a) + encryptor.finalize()
		print(a_enc.hex())
		
		#~ decryptor = cipher.decryptor()
		#~ a_dec = decryptor.update(a_enc) + decryptor.finalize()
		#~ print(a_dec)

		write_with_check(fd, a_enc)

		s = read_all(fd, 32)
		print(f"read[{len(s)}]:{s}")
		print(f"calc[{len(a)}]:{a}")
		
		if a== s:
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)

def test_11_encrypt_decrypt():	
	TEST = "Test 11"
	print(f"{TEST}: encrypt-decrypt AES")
	try:
		fd = os.open(ACDDevice, os.O_RDWR)

		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_ENCRYPT_AES) != 0:
			print("ioctl() FAILED")
			return
				
		a = b"hello world " * 2
		print(f"data[{len(a)}]:{a}")

		write_with_check(fd, a)
		
		s = read_all(fd, 32)
		print(f"enc [{len(s)}]:{s.hex()}")
		
		if fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_DECRYPT_AES) != 0:
			print("ioctl() FAILED")
			return

		write_with_check(fd, s)
		
		d = read_all(fd, 32)
		print(f"dec [{len(d)}]:{d}")

		
		if a in d:			# a can be smaller than d bkz of padding
			print(f"{TEST}: passed")
		else:
			print(f"{TEST}: FAILED")

	except FileNotFoundError as e:
		print(e.strerror)
	finally:
		os.close(fd)


with open(PARAM_RESET, "w") as f:
	f.write("1")

test_1_echo()
test_2_echo()
test_3_md5()
test_4_sha256()
test_5_to_hex()
test_6_to_base64()
test_7_from_base64()
test_8_from_hex()
#~ test_9_encrypt()
#~ test_10_decrypt()
test_11_encrypt_decrypt()