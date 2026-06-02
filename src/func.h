#pragma once

enum e_func{
	FUNC_ECHO = 0,
	FUNC_TO_HEX = 1,
	FUNC_FROM_HEX = 2,
	FUNC_TO_BASE64 = 3,
	FUNC_FROM_BASE64 = 4,
	FUNC_TO_MD5 = 5,
	FUNC_TO_SHA256 = 6,
	FUNC_ENCRYPT_AES = 7,
	FUNC_DECRYPT_AES = 8
};

extern enum e_func g_func;

extern int convert(const void * in, const  size_t in_len, void ** out, size_t * out_len);