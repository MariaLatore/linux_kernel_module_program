#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/interrupt.h>
#include <linux/init.h>

#define IRQ_NUM 1

static irqreturn_t my_interrupt_handler(int irq, void *dev_id)
{
	printk(KERN_INFO "Interrupt handler called for IRQ %d\n", irq);
	return IRQ_HANDLED;
}

static int __init my_module_init(void)
{
	int ret;

	ret = request_irq(IRQ_NUM, my_interrupt_handler, IRQF_SHARED,"my_device", (void*)my_interrupt_handler);
	if (ret) {
		printk(KERN_INFO "Failed to request IRQ %d, error %d\n", IRQ_NUM, ret);
		return ret;
	}

	printk(KERN_INFO "hello module!");
	return 0;
}

static void __exit my_module_exit(void)
{
	free_irq(IRQ_NUM, (void*)my_interrupt_handler);
	printk(KERN_INFO "goodbye module!");
}

module_init(my_module_init);
module_exit(my_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A simple kernel module example with IRQ handling.");
