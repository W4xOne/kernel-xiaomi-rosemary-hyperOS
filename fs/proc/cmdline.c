// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/cred.h>
#include <asm/setup.h>

static char proc_cmdline_buf[COMMAND_LINE_SIZE];
static char proc_cmdline_app_buf[COMMAND_LINE_SIZE];

static void cmdline_replace(char *buf, size_t buf_size,
			    const char *from, const char *to)
{
	char *pos;
	size_t from_len = strlen(from);
	size_t to_len = strlen(to);
	size_t tail_len;

	while ((pos = strstr(buf, from)) != NULL) {
		tail_len = strlen(pos + from_len);
		if ((size_t)(pos - buf) + to_len + tail_len + 1 > buf_size)
			break;
		memmove(pos + to_len, pos + from_len, tail_len + 1);
		memcpy(pos, to, to_len);
	}
}

#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
extern struct static_key_false susfs_is_fake_cmdline_or_bootconfig_buffer_set;
extern int susfs_spoof_cmdline_or_bootconfig(struct seq_file *m);
#endif

static int cmdline_proc_show(struct seq_file *m, void *v)
{
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	if (static_branch_unlikely(&susfs_is_fake_cmdline_or_bootconfig_buffer_set)) {
		if (!susfs_spoof_cmdline_or_bootconfig(m)) {
			seq_putc(m, '\n');
			return 0;
		}
	}
#endif
	if (current_uid().val >= 10000)
		seq_puts(m, proc_cmdline_app_buf);
	else
		seq_puts(m, proc_cmdline_buf);
	seq_putc(m, '\n');
	return 0;
}

static int __init proc_cmdline_init(void)
{
	strlcpy(proc_cmdline_buf, saved_command_line, sizeof(proc_cmdline_buf));

	cmdline_replace(proc_cmdline_buf, sizeof(proc_cmdline_buf),
			"buildvariant=userdebug", "buildvariant=user");
	cmdline_replace(proc_cmdline_buf, sizeof(proc_cmdline_buf),
			"buildvariant=eng", "buildvariant=user");

	strlcpy(proc_cmdline_app_buf, proc_cmdline_buf,
		sizeof(proc_cmdline_app_buf));
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.verifiedbootstate=orange",
			"androidboot.verifiedbootstate=green");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.verifiedbootstate=yellow",
			"androidboot.verifiedbootstate=green");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.verifiedbootstate=red",
			"androidboot.verifiedbootstate=green");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.vbmeta.device_state=unlocked",
			"androidboot.vbmeta.device_state=locked");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.flash.locked=0",
			"androidboot.flash.locked=1");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.veritymode=disabled",
			"androidboot.veritymode=enforcing");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.veritymode=logging",
			"androidboot.veritymode=enforcing");
	cmdline_replace(proc_cmdline_app_buf, sizeof(proc_cmdline_app_buf),
			"androidboot.warranty_bit=1",
			"androidboot.warranty_bit=0");

	proc_create_single("cmdline", 0, NULL, cmdline_proc_show);
	return 0;
}
fs_initcall(proc_cmdline_init);
