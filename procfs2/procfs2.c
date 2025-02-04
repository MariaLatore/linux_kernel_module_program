/**
 * procfs2.c - create a "file" in /proc
 *
 */

#include <linux/module.h>  //Specifically, a module
#include <linux/kernel.h>  //We're doing kernel work
#include <linux/proc_fs.h>  //necessary because we use the proc fs
#include <linux/uaccess.h>  //for copy_from_user

#define PROCFS_MAX_SIZE  1024
#define PROCFS_NAME "bufferlk"

/**
 * This structure hold information about the /proc file
 *
 */
static struct proc_dir_entry *Our_Proc_File;

/**
 * The buffer used to store character for this module
 *
 */
static char procfs_buffer[PROCFS_MAX_SIZE];

/**
 * The size of the buffer
 *
 */
static unsigned long procfs_buffer_size = 0;



/**
 * The function is called when the /proc file is read
 *
 */
static ssize_t
procfile_read(struct file *filp,
              char *buffer,
              size_t length,
              loff_t *offset)
{
  int ret;
  printk(KERN_INFO "procfile_read (/proc/%s) called\n", PROCFS_NAME);
  
  if(0 == procfs_buffer_size) 
  {
     printk(KERN_INFO "%s procfile buffer size is 0. Please write some first.\n", PROCFS_NAME);
     return 0;
  }
  
  if(length >= procfs_buffer_size) 
  {
      printk(KERN_INFO "procfile_read(/proc/%s) %zu bytes.\n", PROCFS_NAME, procfs_buffer_size);
      ret = copy_to_user(buffer, procfs_buffer, procfs_buffer_size);
      if(ret != 0) return -EFAULT;
      length = procfs_buffer_size;
      procfs_buffer_size = 0;
      return length;
  }
  else
  {
      printk(KERN_INFO "procfile_read(/proc/%s) %zu bytes, user buffer not enough.\n", PROCFS_NAME, length);
      ret = copy_to_user(buffer, procfs_buffer, length);
      if(ret != 0) return -EFAULT;
      memmove(procfs_buffer, &procfs_buffer[length], procfs_buffer_size-length);
      procfs_buffer_size-=length;
      return length;
  }
}

/**
 * This function is called when the /proc file is written
 *
 */
static ssize_t
procfile_write(struct file *filp, const char *buffer, size_t len, loff_t *off)
{
  int ret;
  printk(KERN_ALERT "procfile_wrtie (/proc/%s) called\n", PROCFS_NAME);
  
  if(procfs_buffer_size + len < PROCFS_MAX_SIZE)
  {
      ret = copy_from_user(&procfs_buffer[procfs_buffer_size], buffer, len);
      return ret?-EFAULT:(procfs_buffer_size+=len,len);
  }
  else
  {
      printk(KERN_INFO "procfile write(/proc/%s) procfile buffer is not enough. Please read some first.\n", PROCFS_NAME);
      return 0;
  }
}

struct file_operations fops = {
    .read = procfile_read,
    .write = procfile_write
};

int init_module()
{
  Our_Proc_File = proc_create(PROCFS_NAME, 0666, NULL, &fops);

  if (NULL == Our_Proc_File) {
      printk(KERN_ALERT "Error, Could not initialize /proc/%s\n", PROCFS_NAME);
      return -ENOMEM;
  }

  printk(KERN_INFO "/proc/%s created\n", PROCFS_NAME);
  return 0; //everything is ok
}

void cleanup_module()
{
  proc_remove(Our_Proc_File);
  printk(KERN_INFO "/proc/%s removed.\n", PROCFS_NAME);
}

  
