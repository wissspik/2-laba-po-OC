#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/random.h>

#define WORK_COUNT 5
#define MAX_ACTIVE 2

struct tsulab_work {
    struct work_struct work;
    int id;
    int stages;
    int delay;
};

static struct workqueue_struct *wq; // очередь
static struct tsulab_work works[WORK_COUNT]; // массив тасок

static void work_handler(struct work_struct *work)
{
    struct tsulab_work *job;
    int i;

    job = container_of(work, struct tsulab_work, work);

    for (i = 1; i <= job->stages; i++) {
        pr_info("tsulab: Work %d, stage %d/%d\n",
                job->id, i, job->stages);

        msleep(job->delay);
    }

    pr_info("tsulab: Work %d completed\n", job->id);
}

static int __init tsulab_init(void)
{
    int i;

    wq = alloc_workqueue("tsulab_wq", WQ_UNBOUND, MAX_ACTIVE);

    if (!wq)
        return -ENOMEM;

    for (i = 0; i < WORK_COUNT; i++) {
        works[i].id = i + 1;
        works[i].stages = 2 + get_random_u32() % 4;
        works[i].delay = 1000 + get_random_u32() % 2001;

        INIT_WORK(&works[i].work, work_handler);

        queue_work(wq, &works[i].work);
    }

    pr_info("tsulab: Module loaded\n");

    return 0;
}


static void __exit tsulab_exit(void)
{
    pr_info("tsulab: Waiting for all works\n");

    destroy_workqueue(wq);

    pr_info("tsulab: All works completed\n");
    pr_info("tsulab: Module unloaded\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Linux workqueue laboratory");