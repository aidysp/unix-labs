#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>

#define DEVICE_NAME "myzero"
#define DISK_SECTORS (10 * 1024 * 1024 / SECTOR_SIZE)

static int major_num = 0;
static struct gendisk *my_disk = NULL;
static struct blk_mq_tag_set tag_set;

static blk_status_t myzero_queue_rq(struct blk_mq_hw_ctx *hctx,
                                    const struct blk_mq_queue_data *bd)
{
    struct request *rq = bd->rq;
    struct bio_vec bvec;
    struct req_iterator iter;

    blk_mq_start_request(rq);

    if (rq_data_dir(rq) != READ) {
        blk_mq_end_request(rq, BLK_STS_IOERR);
        return BLK_STS_OK;
    }

    rq_for_each_segment(bvec, rq, iter) {
        void *buffer = kmap_local_page(bvec.bv_page) + bvec.bv_offset;
        memset(buffer, 0, bvec.bv_len);
        kunmap_local(buffer);
    }

    blk_mq_end_request(rq, BLK_STS_OK);
    return BLK_STS_OK;
}

static const struct blk_mq_ops myzero_mq_ops = {
    .queue_rq = myzero_queue_rq,
};

static const struct block_device_operations myzero_fops = {
    .owner = THIS_MODULE,
};

static int __init myzero_init(void)
{
    int err;

    major_num = register_blkdev(0, DEVICE_NAME);
    if (major_num < 0) {
        printk(KERN_ERR "%s: не удалось зарегистрировать blkdev\n", DEVICE_NAME);
        return major_num;
    }

    memset(&tag_set, 0, sizeof(tag_set));
    tag_set.ops = &myzero_mq_ops;
    tag_set.nr_hw_queues = 1;
    tag_set.queue_depth = 128;
    tag_set.numa_node = NUMA_NO_NODE;

    err = blk_mq_alloc_tag_set(&tag_set);
    if (err) {
        unregister_blkdev(major_num, DEVICE_NAME);
        return err;
    }

    my_disk = blk_mq_alloc_disk(&tag_set, NULL, NULL);
    if (IS_ERR(my_disk)) {
        blk_mq_free_tag_set(&tag_set);
        unregister_blkdev(major_num, DEVICE_NAME);
        return PTR_ERR(my_disk);
    }

    my_disk->major = major_num;
    my_disk->first_minor = 0;
    my_disk->minors = 1;
    my_disk->fops = &myzero_fops;
    snprintf(my_disk->disk_name, DISK_NAME_LEN, DEVICE_NAME);
    
    set_capacity(my_disk, DISK_SECTORS);
    set_disk_ro(my_disk, 1);

    err = add_disk(my_disk);
    if (err) {
        put_disk(my_disk);
        blk_mq_free_tag_set(&tag_set);
        unregister_blkdev(major_num, DEVICE_NAME);
        return err;
    }

    printk(KERN_INFO "%s: модуль загружен, устройство /dev/%s готово\n", DEVICE_NAME, DEVICE_NAME);
    return 0;
}

static void __exit myzero_exit(void)
{
    del_gendisk(my_disk);
    put_disk(my_disk);
    blk_mq_free_tag_set(&tag_set);
    unregister_blkdev(major_num, DEVICE_NAME);

    printk(KERN_INFO "%s: модуль выгружен\n", DEVICE_NAME);
}

module_init(myzero_init);
module_exit(myzero_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Block device /dev/zero emulator");

