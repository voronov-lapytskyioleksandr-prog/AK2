// SPDX-License-Identifier: Dual BSD/GPL
#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/moduleparam.h>
#include <linux/ktime.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/errno.h>

MODULE_AUTHOR("Oleksandr Voronov-Lapytskyi");
MODULE_DESCRIPTION("Hello, world module with parameter and ktime list");
MODULE_LICENSE("Dual BSD/GPL");

static unsigned int count = 1;
module_param(count, uint, 0444);
MODULE_PARM_DESC(count, "Number of times to print \"Hello, world!\"");

struct hello_event {
	struct list_head list;
	ktime_t time;
};

static LIST_HEAD(event_list);

static int __init hello_init(void)
{
	unsigned int i;
	struct hello_event *ev, *tmp;

	if (count == 0 || (count >= 5 && count <= 10))
		pr_warn("hello: count=%u is 0 or between 5 and 10\n", count);
	else if (count > 10) {
		pr_err("hello: count=%u is greater than 10, aborting\n", count);
		return -EINVAL;
	}

	for (i = 0; i < count; i++) {
		ev = kmalloc(sizeof(*ev), GFP_KERNEL);
		if (!ev)
			goto err_free;

		ev->time = ktime_get();
		list_add_tail(&ev->list, &event_list);
		pr_emerg("Hello, world!\n");
	}

	return 0;

err_free:
	list_for_each_entry_safe(ev, tmp, &event_list, list) {
		list_del(&ev->list);
		kfree(ev);
	}
	return -ENOMEM;
}

static void __exit hello_exit(void)
{
	struct hello_event *ev, *tmp;

	list_for_each_entry_safe(ev, tmp, &event_list, list) {
		pr_info("hello: event time = %lld ns\n", ktime_to_ns(ev->time));
		list_del(&ev->list);
		kfree(ev);
	}
}

module_init(hello_init);
module_exit(hello_exit);
