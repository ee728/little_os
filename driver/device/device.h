#include <sys/queue.h>

#define MAX_DEVICES 256
#define MAX_DRIVERS 128

 struct os_device;
 typedef int (*probe)(struct os_device *dev);

struct os_device
{
	unsigned int main_id;
	unsigned int sub_id;
	void *data;
};

struct os_driver
{
	unsigned int main_id;
	unsigned int sub_id_mask;	/*一个驱动可以支持多个设备*/
	probe * probe;
	void *data;
};

 static const int g_current_device = 0;
 static const int g_current_driver = 0;

extern struct os_device * global_devices[MAX_DEVICES];
extern struct os_driver * global_drivers[MAX_DRIVERS];

#define CURRENT_DEVICE_ADD() 	g_current_device++
#define CURRENT_DRIVER_ADD()	g_current_driver++
