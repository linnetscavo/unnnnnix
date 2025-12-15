#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/time.h>

#define PROC_NAME "tsulab"

static int day_of_year(int year, int month, int day)
{
    static const int days_in_month[] =
        {31,28,31,30,31,30,31,31,30,31,30,31};
    int i, days = day - 1;

    for (i = 0; i < month - 1; i++)
        days += days_in_month[i];

    if (month > 2 &&
        ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
        days++;

    return days;
}


static int days_from_summer_to_winter(int year, int month, int day)
{
    int doy = day_of_year(year, month, day);

    int jun21 = day_of_year(year, 6, 21);
    int dec22 = day_of_year(year, 12, 22);

    if (doy <= jun21)
        return 0;              
    if (doy >= dec22)
        return dec22 - jun21;  

    return doy - jun21;        
}

static int tsulab_proc_show(struct seq_file *m, void *v)
{
    struct timespec64 ts;
    struct tm tm;
    int year, month, day;
    int elapsed;
    const int total = day_of_year(0, 12, 22) - day_of_year(0, 6, 21); 
    int64_t percent_milli;

    ktime_get_real_ts64(&ts);           
    time64_to_tm(ts.tv_sec, 0, &tm);    

    year  = tm.tm_year + 1900;
    month = tm.tm_mon + 1;
    day   = tm.tm_mday;

    elapsed = days_from_summer_to_winter(year, month, day);

    if (elapsed < 0) elapsed = 0;
    if (elapsed > total) elapsed = total;

    percent_milli = (int64_t)elapsed * 100000 / total;

    seq_printf(m, "%lld\n", percent_milli);
    return 0;
}

static int tsulab_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, tsulab_proc_show, NULL);
}

static const struct proc_ops tsulab_proc_ops = {
    .proc_open    = tsulab_proc_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static int __init tsulab_init(void)
{
    if (!proc_create(PROC_NAME, 0444, NULL, &tsulab_proc_ops))
        return -ENOMEM;

    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void)
{
    remove_proc_entry(PROC_NAME, NULL);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
