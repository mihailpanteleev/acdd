#define pr_fmt(fmt) KBUILD_MODNAME ": func: " fmt
#define DEBUG

#include <linux/types.h>
#include <linux/slab.h>
#include <crypto/hash.h>
#include <crypto/md5.h>
#include <crypto/sha2.h>
#include <linux/base64.h>
#include <linux/ctype.h>

#include "func.h"


enum e_func g_func = FUNC_ECHO;


static size_t get_buf_len(const  size_t in_len) {
	switch (g_func) {
		case FUNC_ECHO:
			return in_len;
		case FUNC_TO_HEX:
			return in_len * 2;
		case FUNC_FROM_HEX:
			return in_len / 2;
		case FUNC_TO_BASE64:
			return (in_len + 2) * 4 / 3;
		case FUNC_FROM_BASE64:
			return in_len * 3 / 4;
		case FUNC_TO_MD5:
			return MD5_DIGEST_SIZE;		// 16 - binary 32 - hex
		case FUNC_TO_SHA256:
			return SHA256_DIGEST_SIZE;	// 32 - binary 64 - hex
		case FUNC_ENCRYPT_AES:
			return ((in_len + 15) / 16) *16;
		case FUNC_DECRYPT_AES:
			return in_len;
	}
	return 0;
}

static int hex_to_int(char ch) {
	if ((ch >= '0') && (ch <= '9'))
		return ch - '0';
	ch = tolower(ch);
	if ((ch >= 'a') && (ch <= 'f'))
		return ch - 'a' + 10;
	return -1;
}

static int from_hex(const char * in, const  size_t in_len, char * out) {
	if ((in_len & 1) == 1)
		return -EINVAL;
	size_t cnt = in_len;
	while (cnt > 0) {
		int hi = hex_to_int(*in++);
		int lo = hex_to_int(*in++);
		if ((hi <0) || (lo<0))
			return -EINVAL;
		
		*out++ = (hi << 4) | lo;
		cnt -= 2;
	}
	return 0;
}
	
static int to_hex(const void * in, const  size_t in_len, void * out) {
	const char hex_chars[] = "0123456789abcdef";
	const char * in_char = (const char *)in;
	char * p = (char * )out;
	for (size_t i=0; i<in_len; i++) {
		*p++ = hex_chars[ in_char[i] >> 4];	// MSbits
		//~ pr_debug(hex_chars[ in_char[i] >> 4]);
		*p++ = hex_chars[ in_char[i] & 0x0F ];		// LSbits
	}
	return 0;
}

static int calc_hash(const void * in, const  size_t in_len, void * out) {
	struct crypto_shash * alg;
	switch (g_func) {
		default:
			return -EINVAL;
		case FUNC_TO_MD5:
			alg = crypto_alloc_shash("md5", 0, 0);
			break;
		case FUNC_TO_SHA256:
			alg = crypto_alloc_shash("sha256", 0, 0);
			break;
	}
	if (IS_ERR(alg)) {
		pr_warn("crypto_alloc_shash(md5) failed");
		return(PTR_ERR(alg));
	}
	struct shash_desc * desc = kmalloc(sizeof(struct shash_desc) + crypto_shash_descsize(alg), GFP_KERNEL);
	if (desc == NULL) {
		crypto_free_shash(alg);
		return -ENOMEM;
	}
		
	desc->tfm = alg;
	
	crypto_shash_init(desc);
	crypto_shash_update(desc, in, in_len);
	crypto_shash_final(desc, out);
	
	crypto_free_shash(alg);
	kfree(desc);
	return 0;
}

int convert(const void * in, const  size_t in_len, void ** out, size_t * out_len) {
	if (out == NULL || out_len == NULL) {
		pr_warn("out is NULL or out_len is NULL");
		return -EINVAL;
	}
	
	*out = NULL;
	*out_len = 0;

	size_t len = get_buf_len(in_len);
	if (len == 0) {
		return 0;
	}
		
	void * buf = kmalloc(len, GFP_KERNEL);
	if (buf == NULL) {
		return -ENOMEM;
	}
	
	int res = 0;
	switch (g_func) {
		case FUNC_ECHO:
			memcpy(buf, in, in_len);
			break;
		case FUNC_TO_MD5:
		case FUNC_TO_SHA256:
			res = calc_hash(in, in_len, buf);
			break;
		case FUNC_TO_HEX:
			res = to_hex(in, in_len, buf);
			break;
		case FUNC_TO_BASE64:
			len = base64_encode(in, in_len, buf);
			break;
		case FUNC_FROM_BASE64: {
				int res_fb64 = base64_decode(in, in_len, buf);
				if (res_fb64 < 0) {
					res = -EINVAL;
					break;
				}
				len = res_fb64;
				break;
			}
		case FUNC_FROM_HEX:
			res = from_hex(in, in_len, buf);
			break;
		case FUNC_ENCRYPT_AES:
		case FUNC_DECRYPT_AES:
			pr_warn("not implemented yet");
			res = -EPERM;
	}
	if (res != 0) {
		kfree(buf);
		return res;
	}

	*out = buf;
	*out_len = len;
	return 0;
}
