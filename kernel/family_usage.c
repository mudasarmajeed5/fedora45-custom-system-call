#include <linux/kernel.h>
#include <linux/syscalls.h>          /* SYSCALL_DEFINEn */
#include <linux/sched.h>
#include <linux/sched/signal.h>      /* for_each_process, get_nr_threads */
#include <linux/sched/task.h>        /* tasklist_lock */
#include <linux/mm.h>                /* get_mm_rss */
#include <linux/uaccess.h>           /* copy_to_user */
#include <linux/family_usage.h>      /* our struct (found via include/uapi) */

/* Helper: is p the root process or one of its descendants? */
static bool in_family(struct task_struct *p, struct task_struct *root)
{
	while (1) {
		if (p == root)
			return true;                  /* reached the root: in the family */
		if (p->tgid <= 1)                   /* reached init or idle: not in family */
			return false;
		p = p->real_parent->group_leader;   /* step up to the parent process */
	}
}

SYSCALL_DEFINE2(family_usage, pid_t, pid,
		struct family_usage_info __user *, uinfo)
{
	struct family_usage_info info = {};   /* kernel-side copy, zero-filled */
	struct task_struct *root, *p;
	unsigned long pages = 0;              /* running total of resident pages */

	if (pid <= 0 || !uinfo)               /* reject bad input first */
		return -EINVAL;

	read_lock(&tasklist_lock);            /* freeze the process list; NO sleeping from here */
	root = find_task_by_vpid(pid);        /* PID number to task_struct (NULL if none) */
	if (!root) {
		read_unlock(&tasklist_lock);  /* always unlock before leaving */
		return -ESRCH;                /* "no such process" */
	}
	root = root->group_leader;            /* start from the process, not a thread */

	for_each_process(p) {                 /* visits one task per process */
		struct mm_struct *mm;

		if (!in_family(p, root))
			continue;             /* skip unrelated processes */

		info.nr_processes++;
		info.nr_threads += get_nr_threads(p);

		task_lock(p);                 /* keeps p->mm from changing under us */
		mm = p->mm;
		if (mm)                       /* kernel threads have no mm */
			pages += get_mm_rss(mm);   /* once per process, not per thread */
		task_unlock(p);
	}
	read_unlock(&tasklist_lock);          /* done: sleeping is allowed again */

	info.rss_kb = (__u64)pages << (PAGE_SHIFT - 10);   /* pages to KiB */

	if (copy_to_user(uinfo, &info, sizeof(info)))      /* safe copy out */
		return -EFAULT;               /* non-zero means bad user pointer */
	return 0;
}
