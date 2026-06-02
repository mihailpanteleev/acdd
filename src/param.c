#define pr_fmt(fmt) KBUILD_MODNAME ": params: " fmt
#define DEBUG

#include <linux/moduleparam.h>
#include <linux/stat.h>


#include "func.h"
#include "acd.h"

static const char * func_to_str(unsigned int val) {
	switch (val) {
		case FUNC_ECHO:
			return "echo";
		case FUNC_TO_HEX:
			return "to_hex";
		case FUNC_FROM_HEX:
			return "from_hex";
		case FUNC_TO_BASE64:
			return "to_base64";
		case FUNC_FROM_BASE64:
			return "from_base64";
		case FUNC_TO_MD5:
			return "to_md5";
		case FUNC_TO_SHA256:
			return "to_SHA256";
		case FUNC_ENCRYPT_AES:
			return "encrypt_AES";
		case FUNC_DECRYPT_AES:
			return "decrypt_AES";
	}
	return "";
}

static int set_func(const char *val, const struct kernel_param *kp) 
{
	unsigned int value;
	int res = kstrtouint(val, 0, &value);
	if (res != 0) {
		pr_warn("failed to convert \"%s\" to uint\n", val);
		return -EINVAL;
	}
	switch (value) {
		default:
			pr_warn("unknown func value: %d\n", value);
			return -EINVAL;
		case FUNC_ECHO:			
		case FUNC_TO_HEX:
		case FUNC_FROM_HEX:
		case FUNC_TO_BASE64:
		case FUNC_FROM_BASE64:
		case FUNC_TO_MD5:
		case FUNC_TO_SHA256:
		case FUNC_ENCRYPT_AES:
		case FUNC_DECRYPT_AES:
			g_func = value;
			pr_debug("func=%d (%s)\n", g_func, func_to_str(g_func));
			return 0;
	}
	return 0;
}
static int get_func(char *buffer, const struct kernel_param *kp)
{
	return scnprintf( buffer, PAGE_SIZE, "%d (%s)", g_func, func_to_str(g_func) );
}
static const struct kernel_param_ops set_func_ops = { .set = set_func, .get = get_func };
module_param_cb(func, &set_func_ops, NULL, S_IWUSR | S_IWGRP | S_IRUSR | S_IRGRP |S_IROTH);
MODULE_PARM_DESC(func, "write function number to select function");

static int reset(const char *val, const struct kernel_param *kp) 
{
	unsigned int value;
	int res = kstrtouint(val, 0, &value);
	if (res != 0) {
		pr_warn("failed to convert \"%s\" to uint\n", val);
		return -EINVAL;
	}
	
	if (value != 1)
		return 0;	// reset != 1 => no need to reset

	g_func = FUNC_ECHO;
	
	pr_info("prarmeters reset\n");
	
	return 0;
}
static const struct kernel_param_ops reset_param_ops = { .set = reset };
module_param_cb(reset, &reset_param_ops, NULL, S_IWUSR | S_IWGRP);
MODULE_PARM_DESC(reset, "write 1 to reset parameters");

static int get_buf_size(char *buffer, const struct kernel_param *kp)
{
	return scnprintf( buffer, PAGE_SIZE, "%zu", g_buf_size );
}
static const struct kernel_param_ops buf_size_param_ops = { .get = get_buf_size };
module_param_cb(buf_size, &buf_size_param_ops, NULL, S_IRUSR | S_IRGRP |S_IROTH);
MODULE_PARM_DESC(buf_size, "write 1 to reset parameters");

