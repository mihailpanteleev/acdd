#define pr_fmt(fmt) KBUILD_MODNAME ": hashing: " fmt
#define DEBUG

#include <crypto/hash.h>
#include <crypto/md5.h>
#include <crypto/sha2.h>

#include "e_func.h"


int calc_hash(enum e_func func, const void * in, const  size_t in_len, void * out) {
	struct crypto_shash * alg;
	switch (func) {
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
