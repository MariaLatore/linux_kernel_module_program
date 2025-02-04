/*
 * sched.c - scheduale a function to be called on every timer interrupt.
 *
 * Copyright (C) 2001 by Peter Jay Salzman
 */

/*
 * The necessary header files
 */

/*
 * Standard in kernel modules
 */
#include <linux/kernel.h>  //We're doing kernel work
#include <linux/module.h>  //Specifically, a module
#include <linux/proc_fs.h>  //Necessary because we use the proc fs
#include <linux/workqueue.h>  //We need to put ourselves to sleep
                              //and wake up later
#include <linux/init.h>  //For __init and __exit
#include <linux/interrupt.h>  //For irqrenturn_t

struct proc_dir_entry *Our_Proc_File;
#define PROC_ENTRY_FILENAME "sched"
#define MY_WORK_QUEUE_NAME "WQsched.c"

/*
 * The number of times the timer interrupt has been called so far
 */
static int TimerIntrpt = 0;
static void intrpt_routine(struct work_struct *);

static int die = 0;  //set this to 1 for shutdown

/*
 * The work queue structure for this task, from workqueue.h
 */
static struct workqueue_struct *my_workqueue;

static DECLARE_DELAYED_WORK(Task, intrpt_routine);

/*
 * This function will be called on every timer interrupt. Notice the void*
 * pointer - task functions can be used for more than one purpose, each time
 * getting a different parameter.
 */
static void intrpt_routine(struct work_struct *work)
{
	/*
 	 * Increment the counter
 	 */
	TimerIntrpt++;

	/*
 	 * If cleanup wants us to die
 	 */
	if(die==0)
		queue_delayed_work(my_workqueue, &Task, 1000);
}

/*
 * Put data int the proc fs file.
 */
static ssize_t
procfile_read(struct file *file,
	      char *buffer,
	      size_t length,
              loff_t *offset)
{
	int len=0;  //The number of bytes actually used
	int ret=-1;

	/*
 	 * It's static so it will still be in memory
 	 * when we leave this function
 	 */
	static char my_buffer[80];
	static int finished=0;

	/*
 	 * We give all of our information in one go, so if anybody asks us
 	 * if we have more information the answer should always be no.
 	 */
	if (finished){
		finished = 0;
		return 0;
	}

	/*
 	 * Fill the buffer and get its length
 	 */
	len = sprintf(my_buffer, "Timer called %d times so far\n", TimerIntrpt);
	len = len>length?length:len;

	/*
 	 * Tell the function which called us where the buffer is
 	 */
	ret = copy_to_user(buffer, my_buffer, len);
	if(ret != 0) 
		return -EFAULT;
	else
		finished=1;

	/*
 	 * Return the length
 	 */
	return len;
}

struct file_operations fops = {
    .read = procfile_read
};

/*
 * Initialize the module - register the proc file
 */
int __init init_module()
{

	/*
 	 * Create our /proc file
 	 */
	Our_Proc_File = proc_create(PROC_ENTRY_FILENAME, 0666, NULL, &fops);

	if(Our_Proc_File == NULL) {
		proc_remove(Our_Proc_File);
		printk(KERN_ALERT "Error: Could not initialize /proc/%s\n",
		       PROC_ENTRY_FILENAME);
		return -ENOMEM;
	}

	/*
 	 * Put the task in the work_timer task queue, so it will be executed at
 	 * next timer interrupt
 	 */
	my_workqueue = create_workqueue(MY_WORK_QUEUE_NAME);
	queue_delayed_work(my_workqueue, &Task, 1000);

	printk(KERN_INFO "/proc/%s created\n", PROC_ENTRY_FILENAME);
	return 0;
}

/*
 * Cleanup
 */
void __exit cleanup_module()
{
	/*
 	 * Unregister our /proc file
 	 */
	proc_remove(Our_Proc_File);
	printk(KERN_INFO "/proc/%s removed\n", PROC_ENTRY_FILENAME);

	die = 1;  //keep intrp_routine from queueing itself
	cancel_delayed_work(&Task);  //no "new ones"
	flush_workqueue(my_workqueue);  //wait till all "old ones" finished
	destroy_workqueue(my_workqueue);

	/*
 	 * Sleep until intrpt_routine is called one last time. This is
 	 * necessary, because otherwise we'll deallocate the memory holding
 	 * intrpt_routine and Task while work_timer still references them.
 	 * Notice that here we don't allow signals to interrupt us.
 	 *
 	 * Since WaitQ is now not NULL, this automatically tells the interrupt
 	 * routine it's time to die.
 	 */
}

/*
 * some work_queue related functions
 * are just avaliable to GPL licensed Modules
 */
MODULE_LICENSE("GPL");

