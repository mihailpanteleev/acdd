#define pr_fmt(fmt) KBUILD_MODNAME ": encryption: " fmt
#define DEBUG

#include <crypto/aes.h>
#include <crypto/skcipher.h>

#include <linux/completion.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>
#include <linux/types.h>

#include "acd.h"
#include "e_func.h"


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
int encrypt_decrypt(enum e_func func, const void * in, const  size_t in_len, void * out) {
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

	switch (func) {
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

