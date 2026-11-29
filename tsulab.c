#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>
#include <linux/errno.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/mm.h>
#include <linux/rcupdate.h>

static struct proc_dir_entry *tsulab_entry;

static int tsulab_show(struct seq_file *m, void *v)
{
    struct task_struct *task;
    struct mm_struct *mm;

    unsigned long vsz;
    unsigned long rss;

    char comm[TASK_COMM_LEN];
    pid_t pid;
    int count = 0;

    seq_printf(m, "%-7s %-16s %12s %12s\n",
               "PID", "NAME", "VSZ_KB", "RSS_KB");

    rcu_read_lock();

    for_each_process(task)
    {
        pid = task_pid_vnr(task);

        if (pid == 0)
            continue;

        task_lock(task);

        mm = task->mm;

        if (!mm)
        {
            task_unlock(task);
            continue;
        }

        vsz = READ_ONCE(mm->total_vm);
        rss = get_mm_rss(mm);

        task_unlock(task);

        get_task_comm(comm, task);

        seq_printf(m, "%-7d %-16s %12lu %12lu\n",
                   pid,
                   comm,
                   vsz * (PAGE_SIZE / 1024),
                   rss * (PAGE_SIZE / 1024));

        count++;
    }

    rcu_read_unlock();

    seq_printf(m, "\nProcesses: %d\n", count);

    return 0;
}

static int __init tsulab_init(void)
{
    tsulab_entry = proc_create_single(
        "tsulab",
        0400,
        NULL,
        tsulab_show
    );

    if (!tsulab_entry)
        return -ENOMEM;

    pr_info("Welcome to the Tomsk State University\n");

    return 0;
}

static void __exit tsulab_exit(void)
{
    proc_remove(tsulab_entry);

    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
