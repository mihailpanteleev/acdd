#pragma once

enum e_func{
	FUNC_ECHO,
	FUNC_TO_HEX,
	FUNC_FROM_HEX,
	FUNC_TO_BASE64,
	FUNC_FROM_BASE64,
	FUNC_TO_MD5,
	FUNC_TO_SHA256,
	FUNC_ENCRYPT_AES,
	FUNC_DECRYPT_AES
};

extern enum e_func g_func;

extern int convert(const void * in, const  size_t in_len, void ** out, size_t * out_len);