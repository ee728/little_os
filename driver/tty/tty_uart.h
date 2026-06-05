#include "device.h"

 typedef void (*tty_send)(struct os_device * dev, const char *str, int len);
 typedef int (*tty_recv)(struct os_device * dev, char * buf);


struct tty_uart_ops
{
	tty_recv * recv;
	tty_send * send;
};


struct tty_uart_driver
{
	struct os_driver drv;
	const struct tty_uart_ops * ops;
	const char * name;
};



struct tty_uart_dev
{
	struct os_device dev;
	const struct tty_uart_driver * drv;
	const char * name;
};

