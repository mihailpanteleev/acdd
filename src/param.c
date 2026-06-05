#define pr_fmt(fmt) KBUILD_MODNAME ": params: " fmt
#define DEBUG

#include <linux/moduleparam.h>
#include <linux/stat.h>


#include "func.h"
#include "acd.h"

static int set_func_cb(const char *val, const struct kernel_param *kp) 
{
	unsigned int value;
	int res = kstrtouint(val, 0, &value);
	if (res != 0) {
		pr_warn("failed to convert \"%s\" to uint\n", val);
		return -EINVAL;
	}
	
	return set_func(value);
}
static int get_func_cb(char *buffer, const struct kernel_param *kp)
{
	return scnprintf( buffer, PAGE_SIZE, "%d (%s)", g_func, func_to_str(g_func) );
}
static const struct kernel_param_ops set_func_ops = { .set = set_func_cb, .get = get_func_cb };
module_param_cb(func, &set_func_ops, NULL, S_IWUSR | S_IWGRP | S_IRUSR | S_IRGRP |S_IROTH);
MODULE_PARM_DESC(func, "write function number to select function");

static int reset_cb(const char *val, const struct kernel_param *kp) 
{
	unsigned int value;
	int res = kstrtouint(val, 0, &value);
	if (res != 0) {
		pr_warn("failed to convert \"%s\" to uint\n", val);
		return -EINVAL;
	}
	
	//~ pr_debug("value=%d\n", value);
	if (value != 1)
		return 0;	// reset != 1 => no need to reset

	g_func = FUNC_ECHO;
	
	pr_info("prarmeters reset\n");
	
	return 0;
}
static const struct kernel_param_ops reset_param_ops = { .set = reset_cb };
module_param_cb(reset, &reset_param_ops, NULL, S_IWUSR | S_IWGRP);
MODULE_PARM_DESC(reset, "write 1 to reset parameters");
