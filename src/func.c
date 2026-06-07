#define pr_fmt(fmt) KBUILD_MODNAME ": func: " fmt
#define DEBUG

#include <crypto/aes.h>
#include <crypto/hash.h>
#include <crypto/md5.h>
#include <crypto/sha2.h>
#include <crypto/skcipher.h>

#include <linux/completion.h>
#include <linux/ctype.h>
#include <linux/base64.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>
#include <linux/types.h>

#include "acd.h"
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
			return ((in_len + AES_BLOCK_SIZE - 1) / AES_BLOCK_SIZE) * AES_BLOCK_SIZE;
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
		pr_warn("crypto_alloc_shash() failed");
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


struct cb_data_t {
	struct completion comp;
	int error;
};
static void comptele_cb(struct crypto_async_request * req, int error) {
	if (error == -EINPROGRESS)
		return;
	struct cb_data_t * data = req->data;
	data->error = error;
	complete(&data->comp);
	//~ pr_debug("completed\n");
}
/*
void dmp(const char * data, size_t size) {
	if (size > 128)
		return;
	char buf[128*3+1];
	char * p = buf;
	for (unsigned int i=0; i<size; i++)
		p += scnprintf(p, 3, "%02x ", data[i]);
	*p = 0;
	pr_debug("%s\n", buf);
}
*/
static int encrypt_decrypt(const void * in, const  size_t in_len, void * out) {
	int res = 0;
	struct skcipher_request * req = NULL;
	char * buf = NULL;
	//~ struct crypto_skcipher * tfm = crypto_alloc_skcipher("ecb(aes)", 0, 0);
	struct crypto_skcipher * tfm = crypto_alloc_skcipher("cbc(aes)", 0, 0);
	if (IS_ERR(tfm)) {
		pr_warn("crypto_alloc_shash() failed");
		return(PTR_ERR(tfm));
	}
	//~ pr_debug("tfm allocated\n");

	// AES ECB, CBC requires padding when data size is not multiple block size
	size_t bufsize = ((in_len + AES_BLOCK_SIZE - 1) / AES_BLOCK_SIZE) * AES_BLOCK_SIZE;
	buf = kzalloc(bufsize, GFP_KERNEL);
	if (buf == NULL) {
		pr_warn("kmalloc(%zu) failed\n", bufsize);
		res = -ENOMEM;
		goto ed_failed;
	}
	memcpy(buf, in, in_len);
	
	//~ pr_debug("in_len=%zu bufsize=%zu\n", in_len, bufsize);
	//~ dmp(buf, bufsize);
	
	const char key[16] = "0123456789abcdef";
	//~ dmp(key, 16);
	if (crypto_skcipher_setkey(tfm, key, sizeof(key)) != 0) {
		pr_warn("crypto_skcipher_setkey() failed\n");
		goto ed_failed;
	}
	const char IV[16] = {0};
	//~ dmp(IV, 16);
	
	struct scatterlist sg;
	sg_init_one(&sg, buf, bufsize);

	req = skcipher_request_alloc(tfm, GFP_KERNEL);
	skcipher_request_set_crypt(req, &sg, &sg, bufsize, (void *)IV);

	struct cb_data_t cb_data;
	init_completion(&cb_data.comp);
	
	skcipher_request_set_callback(req, 0, comptele_cb, &cb_data);

	switch (g_func) {
		case  FUNC_ENCRYPT_AES:
			res = crypto_skcipher_encrypt(req);
			//~ pr_debug("crypto_skcipher_encrypt res=%d\n", res);
			break;
		case  FUNC_DECRYPT_AES:
			res = crypto_skcipher_decrypt(req);
			//~ pr_debug("crypto_skcipher_decrypt res=%d\n", res);
			break;
		default:
			pr_warn("default 1\n");
			goto ed_failed;
	}

	switch (res) {
		case 0:
			break;
		case -EINPROGRESS:
		case -EBUSY:
			//~ pr_debug("wait\n");
			wait_for_completion(&cb_data.comp);
			res = cb_data.error;
			if (res == 0)
				break;
			goto ed_failed;
		default:
			pr_warn("default 2\n");
			goto ed_failed;
	}
	
	// copy data to out
	memcpy(out, buf, bufsize);
	//~ pr_debug("data copied\n");
	//~ dmp(out, bufsize);
	
ed_failed:
	kfree(buf);
	if (req)
		skcipher_request_free(req);
	crypto_free_skcipher(tfm);
	return res;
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
			res = encrypt_decrypt(in, in_len, buf);
			break;
		default:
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
