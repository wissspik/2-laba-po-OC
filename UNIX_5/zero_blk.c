// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/version.h>
#include <linux/blkdev.h>
#include <linux/bio.h>

#define DEVICE_NAME "zero_blk"
#define DISK_SECTORS (16 * 1024 * 1024 / 512)

static struct gendisk *disk;
static int major;

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 16, 0)
static blk_qc_t zero_submit_bio(struct bio *bio)
#else
static void zero_submit_bio(struct bio *bio)
#endif
{
	if (bio_op(bio) == REQ_OP_READ) {
		zero_fill_bio(bio);
		bio_endio(bio);
	} else {
		bio_io_error(bio);
	}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 16, 0)
	return BLK_QC_T_NONE;
#endif
}

static const struct block_device_operations zero_ops = {
	.owner = THIS_MODULE,
	.submit_bio = zero_submit_bio,
};

static void zero_free_disk(void)
{
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 0, 0)
	blk_cleanup_disk(disk);
#else
	put_disk(disk);
#endif
}

static int __init zero_init(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
	struct queue_limits limits = { 0 };
#endif
	int err;

	major = register_blkdev(0, DEVICE_NAME);
	if (major < 0)
		return major;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
	disk = blk_alloc_disk(&limits, NUMA_NO_NODE);
	if (IS_ERR(disk)) {
		err = PTR_ERR(disk);
		goto unregister;
	}
#else
	disk = blk_alloc_disk(NUMA_NO_NODE);
	if (!disk) {
		err = -ENOMEM;
		goto unregister;
	}
#endif

	disk->major = major;
	disk->first_minor = 0;
	disk->minors = 1;
	disk->fops = &zero_ops;
	strscpy(disk->disk_name, DEVICE_NAME, sizeof(disk->disk_name));
	set_capacity(disk, DISK_SECTORS);
	set_disk_ro(disk, true);

	err = add_disk(disk);
	if (!err)
		return 0;

	zero_free_disk();
unregister:
	unregister_blkdev(major, DEVICE_NAME);
	return err;
}

static void __exit zero_exit(void)
{
	del_gendisk(disk);
	zero_free_disk();
	unregister_blkdev(major, DEVICE_NAME);
}

module_init(zero_init);
module_exit(zero_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only block device returning zeroes");
