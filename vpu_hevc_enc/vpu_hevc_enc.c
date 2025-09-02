// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (C) Telechips Inc.
 */

#include <linux/version.h>
#include <linux/mm.h>
#include <linux/moduleparam.h>
#include <linux/module.h>
#include <linux/io.h>

#ifndef CONFIG_VPU_UNUSE_AUTOCONFIG
# 	include <video/tcc/autoconf.h>
#endif

#ifdef CONFIG_VPU_PROCFS
# 	include <linux/proc_fs.h>
# 	include <linux/seq_file.h>
# 	define DEVICE_NAME "hevc_enc"
	static struct proc_dir_entry *vpu_hevc_enc_proc = NULL;

# 	if defined(CONFIG_TCC805X_CA53Q) || defined(CONFIG_TCC807X_CA55_SUB)
# 		define SHARE_POINT_ADDR_HEVC_ENC 0x50000000
# 	else
# 		define SHARE_POINT_ADDR_HEVC_ENC 0x30000000
# 	endif

# 	define SHARE_POINT_ORDER_HEVC_ENC 4U
# 	define SHARE_POINT_GAP_HEVC_ENC 128U
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5,6,0)
#define HAVE_PROC_OPS
#endif

typedef long codec_handle_t; 		//!< handle
typedef int codec_result_t; 		//!< return value

#if !defined(CONFIG_VPU_ALIGN_WITH_PAGE_SIZE)
	unsigned int g_nFrameBufferAlignSize = 1;
#else
	unsigned int g_nFrameBufferAlignSize = PAGE_SIZE;
#endif

codec_result_t TCC_VPU_HEVC_ENC(int Op, codec_handle_t * pHandle, void *pParam1, void *pParam2);
#ifdef CONF_TCC_VPU_EXIT_HEVC_ENC
codec_result_t TCC_VPU_HEVC_ENC_ESC(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2);
codec_result_t TCC_VPU_HEVC_ENC_EXT(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2);
#endif

void __ubsan_handle_cfi_check_do_nothing_vpu_hevc_enc(void *data, void *ptr, void *vtable);
int tcc_vpu_hevc_enc(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2);
int tcc_vpu_hevc_enc_esc(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2);
int tcc_vpu_hevc_enc_ext(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2);

#ifdef CONFIG_VPU_PROCFS
# 	define vpu_hevc_enc_fourcc(a, b, c, d)\
	((__u32)(a) | ((__u32)(b) << 8) | ((__u32)(c) << 16) | ((__u32)(d) << 24))

	typedef struct st_vpu_hevc_enc_func_t {
		int check_code1;
		int (*tccfp_vpu_hevc_dec)(int, codec_handle_t *, void *, void *);
		int check_code2;
		int (*tccfp_vpu_hevc_enc)(int, codec_handle_t *, void *, void *);
		int check_code3;
		int (*tccfp_vpu_hevc_enc_esc)(int, codec_handle_t *, void *, void *);
		int (*tccfp_vpu_hevc_enc_ext)(int, codec_handle_t *, void *, void *);
		int check_code4;
	} st_vpu_hevc_enc_func;

	st_vpu_hevc_enc_func vpu_hevc_enc_access_target;
#endif

#ifdef CONFIG_VPU_USE_CFI
void __ubsan_handle_cfi_check_do_nothing_vpu_hevc_enc(void *data, void *ptr, void *vtable)
{
	return;
}
EXPORT_SYMBOL(__ubsan_handle_cfi_check_do_nothing_vpu_hevc_enc);
#endif

int tcc_vpu_hevc_enc(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2)
{
	return TCC_VPU_HEVC_ENC(Op, pHandle, pParam1, pParam2);
}
EXPORT_SYMBOL(tcc_vpu_hevc_enc);

#ifdef CONF_TCC_VPU_EXIT_HEVC_ENC
int tcc_vpu_hevc_enc_esc(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2)
{
	return TCC_VPU_HEVC_ENC_ESC(Op, pHandle, pParam1, pParam2);
}
EXPORT_SYMBOL(tcc_vpu_hevc_enc_esc);

int tcc_vpu_hevc_enc_ext(int Op, codec_handle_t *pHandle, void *pParam1, void *pParam2)
{
	return TCC_VPU_HEVC_ENC_EXT(Op, pHandle, pParam1, pParam2);
}
EXPORT_SYMBOL(tcc_vpu_hevc_enc_ext);
#endif


#ifdef CONFIG_VPU_PROCFS
static void *vpu_hevc_enc_device_start(struct seq_file *sf, loff_t *pos)
{
	if (*pos >= 1)
		return NULL;
	return pos;
}

static void vpu_hevc_enc_device_stop(struct seq_file *sf, void *v)
{
	return;
}

static void *vpu_hevc_enc_device_next(struct seq_file *sf, void *v, loff_t *pos) {
	return NULL;
}

static int vpu_hevc_enc_device_show(struct seq_file *sf, void *v) {
	seq_printf(sf, "0x%lx\n", (long)&vpu_hevc_enc_access_target);
	return 0;
}

static const struct seq_operations vpu_hevc_enc_s_ops = {
	.start = vpu_hevc_enc_device_start,
	.next = vpu_hevc_enc_device_next,
	.stop = vpu_hevc_enc_device_stop,
	.show = vpu_hevc_enc_device_show
};

static int vpu_hevc_enc_device_open(struct inode *inode, struct file *file) {
	/* open using seq_file interface */
#ifdef HAVE_PROC_OPS
	return single_open(file, vpu_hevc_enc_device_show, NULL);
#else
	/* open using seq_file interface */
	return seq_open(file, &vpu_hevc_enc_s_ops);
#endif
}

/* read, lseek, release is processed by seq_file interface */
#ifdef HAVE_PROC_OPS
static void FormatOutput(char* dst, size_t dst_size, char* formatstring, ...)
{
    va_list args;
    va_start(args, formatstring);
    vsnprintf(dst, dst_size, formatstring, args);
    va_end(args);
}

static ssize_t	vpu_hevc_enc_device_read_kernel_buffer(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	if((buf != NULL) && (count > 0)) {
		FormatOutput(buf, 20, "0x%lx\n", (long)&vpu_hevc_enc_access_target);
	}
	return 0;
}
static const struct proc_ops vpu_hevc_enc_p_ops = {
	.proc_open = vpu_hevc_enc_device_open,
	.proc_read = vpu_hevc_enc_device_read_kernel_buffer,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};
#else
static const struct file_operations vpu_hevc_enc_p_ops = {
	.open = vpu_hevc_enc_device_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = seq_release,
};
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5,10,0)
static void hevc_enc_create_access_pointer_by_mem(void)
{
	int ret = 0;
	void *va = NULL;
	unsigned long pa_base = SHARE_POINT_ADDR_HEVC_ENC +
		(SHARE_POINT_GAP_HEVC_ENC * SHARE_POINT_ORDER_HEVC_ENC);

	{
		va = ioremap(pa_base, SHARE_POINT_GAP_HEVC_ENC);

		if (va == NULL) {
			printk(KERN_ALERT "[%s] %s - ioremap failed\n",
					DEVICE_NAME, __func__);
			ret = -ENOMEM;
		}
		else
		{
			memcpy(va, &vpu_hevc_enc_access_target, sizeof(vpu_hevc_enc_access_target));
			iounmap(va);
		}
	}
}
#endif

static int vpu_hevc_enc_libm_init(void)
{
	int ret = 0;

	vpu_hevc_enc_access_target.tccfp_vpu_hevc_dec= NULL;
	vpu_hevc_enc_access_target.tccfp_vpu_hevc_enc= &TCC_VPU_HEVC_ENC;
#ifdef CONF_TCC_VPU_EXIT_HEVC_ENC
	vpu_hevc_enc_access_target.tccfp_vpu_hevc_enc_esc = &TCC_VPU_HEVC_ENC_ESC;
	vpu_hevc_enc_access_target.tccfp_vpu_hevc_enc_ext = &TCC_VPU_HEVC_ENC_EXT;
#else
	vpu_hevc_enc_access_target.tccfp_vpu_hevc_enc_esc = NULL;
	vpu_hevc_enc_access_target.tccfp_vpu_hevc_enc_ext = NULL;
#endif

	vpu_hevc_enc_access_target.check_code1 = vpu_hevc_enc_fourcc('T', 'e', 'l', 'e');
	vpu_hevc_enc_access_target.check_code2 = vpu_hevc_enc_fourcc('c', 'h', 'i', 'p');
	vpu_hevc_enc_access_target.check_code3 = vpu_hevc_enc_fourcc('s', 'V', 'i', 'd');
	vpu_hevc_enc_access_target.check_code4 = vpu_hevc_enc_fourcc('e', 'o', '0', '1');

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5,10,0)
	hevc_enc_create_access_pointer_by_mem();
#endif

	if ((vpu_hevc_enc_proc = proc_create(DEVICE_NAME, 0666, NULL, &vpu_hevc_enc_p_ops)) == NULL) {
		printk(KERN_ALERT "[%s] %s - proc_create failed\n",
				DEVICE_NAME, __func__);
		ret = -ENOMEM;
	}

	return ret;
}

static void vpu_hevc_enc_libm_cleanup(void)
{
	proc_remove(vpu_hevc_enc_proc);
}

module_init(vpu_hevc_enc_libm_init);
module_exit(vpu_hevc_enc_libm_cleanup);
#endif //#ifdef CONFIG_VPU_PROCFS

#ifdef LIB_VERSION
MODULE_VERSION(LIB_VERSION);
#else
MODULE_VERSION("unknown");
#endif

MODULE_AUTHOR("Telechips.");
MODULE_DESCRIPTION("TCC vpu_hevc_enc library");
MODULE_LICENSE("Proprietary");
