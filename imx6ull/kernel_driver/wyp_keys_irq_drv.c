#include <linux/module.h>
#include <linux/poll.h>

#include <linux/fs.h>
#include <linux/errno.h>

#include <linux/kernel.h>
#include <linux/major.h>

#include <linux/stat.h>
#include <linux/init.h>
#include <linux/device.h>
#include <linux/tty.h>
#include <linux/kmod.h>
#include <linux/gfp.h>
#include <linux/gpio/consumer.h>
#include <linux/platform_device.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/slab.h>
#include <linux/fcntl.h>
#include <linux/timer.h>
#include <linux/miscdevice.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include <linux/input.h>  // 输入子系统核心头文件


#define single_click_time  HZ/4
#define long_press_time  HZ
#define long_press_click_time HZ/40
#define max_time ~0


struct keys_gpio
{
    int gpio;
    struct gpio_desc *gpiod;
    int flag;
    int irq;
    struct timer_list key_timer;
    u_int8_t status;

    int key_code;  // 添加这行
    struct input_dev *input_dev;  // 新增：输入设备
};
static struct keys_gpio *wyp_keys_gpio;

static void timer_callback(unsigned long data)
{
    struct keys_gpio * keys = (struct keys_gpio *) data;
    if(keys->status==01)
    {
        printk("按键%d开始长按\n",keys->gpio);   //电平一直在下面
        keys->status=11;
        mod_timer(&keys->key_timer,jiffies+long_press_click_time);

    }

    else if(keys->status==11)
    {
        printk("按键%d还没松开\n",keys->gpio);   //电平一直在下面
        input_report_key(keys->input_dev, keys->key_code, 2);
        input_sync(keys->input_dev);  // 同步事件


        mod_timer(&keys->key_timer,jiffies+long_press_click_time);
    }

    else if(keys->status==10)
    {
        printk("按键%d单击\n",keys->gpio);   //电平下去上来然后超时
        keys->status=0;
        //mod_timer(&keys->key_timer,max_time);
        input_report_key(keys->input_dev, keys->key_code, 0);
        input_sync(keys->input_dev);  // 同步事件

        del_timer(&keys->key_timer);
    }

}

//参数，中断线号，自定义传入的数据参数指针，就是那个pdev
static irqreturn_t wyp_keys_irq_isr(int irq, void *dev_id)
{
    struct keys_gpio *keys = dev_id;
    int val;
    val = gpio_get_value(keys->gpio);
    //printk("按键中断：key%d,value:%d\n", keys->gpio, val);
    if((val==0)&&(keys->status==00))
    {
        //从新开始
        mod_timer(&keys->key_timer,jiffies+long_press_time);
        keys->status=01;

        input_report_key(keys->input_dev, keys->key_code, 1);
        input_sync(keys->input_dev);  // 同步事件
    }
    else if((val==1)&&(keys->status==01))
    {
        //已经点击一次了，重启定时器判断是否双击
        mod_timer(&keys->key_timer,jiffies+single_click_time);
        input_report_key(keys->input_dev, keys->key_code, 0);
        input_sync(keys->input_dev);  // 同步事件
        keys->status=10;   
    }
    else if ((val==0)&&(keys->status==10))
    {
        printk("按键%d双击\n",keys->gpio);   //电平下去上来又下去，判为双击
        del_timer(&keys->key_timer);
        input_report_key(keys->input_dev, keys->key_code, 1);
        input_sync(keys->input_dev);  // 同步事件

            // 上报按键事件
    }


    else if ((val==1)&&(keys->status==11))
    {
        printk("按键%d长按结束\n",keys->gpio);   
        del_timer(&keys->key_timer);
        input_report_key(keys->input_dev, keys->key_code, 1);
        input_sync(keys->input_dev);  // 同步事件
        keys->status =0;
    }
    else if ((val==1)&&(keys->status==10))
    {
        //printk("按键%d双击结束\n",keys->gpio);   
        input_report_key(keys->input_dev, keys->key_code, 0);
        input_sync(keys->input_dev);  // 同步事件
        keys->status =0;
    }


    return IRQ_HANDLED;   //宏，表示中断已经被正确处理
}

static int wyp_keys_probe(struct platform_device *pdev)
{
    int err;    
    int count;
    int i;
    enum of_gpio_flags flag;     
    struct device_node *node = pdev->dev.of_node;
    unsigned flags = GPIOF_IN;
    count  = of_gpio_count(node);

    char *phys_name;


    wyp_keys_gpio = kzalloc(count * sizeof(struct keys_gpio), GFP_KERNEL);  //动态分配内存，按需分配

    for(i =0;i<count;i++)
    {
        wyp_keys_gpio[i].gpio = of_get_gpio_flags(node,i,&flag);
        if (wyp_keys_gpio[i].gpio<0)
        {
            printk("%s %s %d:of_get_gpio_flags failed\n",__FILE__,__FUNCTION__,__LINE__);
            return -1;
        }
        wyp_keys_gpio[i].gpiod = gpio_to_desc(wyp_keys_gpio[i].gpio);
        wyp_keys_gpio[i].flag = flag&OF_GPIO_ACTIVE_LOW;

        wyp_keys_gpio[i].key_timer.expires = max_time;
        setup_timer(&wyp_keys_gpio[i].key_timer, timer_callback, &wyp_keys_gpio[i]);
        add_timer(&wyp_keys_gpio[i].key_timer);

        wyp_keys_gpio[i].status = 0;
    

        if (flag & OF_GPIO_ACTIVE_LOW)
            flags |= GPIOF_ACTIVE_LOW;  //检查和设置GPIO的配置标志，确保当GPIO需要在低电平时有效时，相应的标志位被正确设置。

        err = devm_gpio_request_one(&pdev->dev, wyp_keys_gpio[i].gpio, flags, NULL);

        wyp_keys_gpio[i].irq  = gpio_to_irq(wyp_keys_gpio[i].gpio);

    }

    for(i =0;i<count;i++)
    {
        //注册中断处理程序，中断编号，中断处理函数，边沿触发条件，名称参数，自定义传入处理函数的参数指针
        //pdev这是一个指向平台设备结构体 (struct platform_device) 的指针。它提供了关于设备的上下文信息，包括设备名称、设备树节点等。在中断处理函数中，可以通过这个指针访问设备的其他相关信息。
        err = request_irq(wyp_keys_gpio[i].irq,wyp_keys_irq_isr, IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, "wyp_keys_irq", &wyp_keys_gpio[i]);
        printk("%s %s %d:注册按键%d中断处理程序\n",__FILE__,__FUNCTION__,__LINE__,i);
    } 

    // 为每个按键创建输入设备
    for (i = 0; i < count; i++) {
        // 分配输入设备
        wyp_keys_gpio[i].input_dev = input_allocate_device();
        if (!wyp_keys_gpio[i].input_dev) {
            dev_err(&pdev->dev, "Failed to allocate input device\n");
            return -ENOMEM;    
        }

        // 设置输入设备属性


        //这是输入设备的名称，用于用户空间识别设备,会出现在/proc/bus/input/devices文件中
        wyp_keys_gpio[i].input_dev->name = "gpio-keys";    
        //表示设备的物理路径或位置,如果有多个输入设备，input后的数字会递增(input0, input1等),但是在这里写死了
        phys_name = kasprintf(GFP_KERNEL, "gpio-keys/input%d", i+1);
  
        wyp_keys_gpio[i].input_dev->phys = phys_name;

        //指定设备连接的总线类型
        //BUS_HOST (值为0x19)表示设备直接连接到主机(SoC)，没有通过外部总线
        //这是GPIO按键设备的典型设置，因为它们通常直接连接到处理器

        wyp_keys_gpio[i].input_dev->id.bustype = BUS_HOST;

        // 支持的事件类型（EV_KEY：按键事件）
        switch (i) {
            case 0: wyp_keys_gpio[i].key_code = KEY_1; break;
            case 1: wyp_keys_gpio[i].key_code = KEY_2; break;
            default: wyp_keys_gpio[i].key_code = KEY_RESERVED; break;
        }

        // EV_KEY  按键事件---
        input_set_capability(wyp_keys_gpio[i].input_dev, EV_KEY, wyp_keys_gpio[i].key_code);


        // 注册输入设备
        err = input_register_device(wyp_keys_gpio[i].input_dev);
        if (err) {
            dev_err(&pdev->dev, "Failed to register input device\n");
            input_free_device(wyp_keys_gpio[i].input_dev);
            return err;
        }


    }


    return 0;
}

static int wyp_keys_remove(struct platform_device *pdev)
{
    int count;
    int i;
    struct device_node *node = pdev->dev.of_node;
    count  = of_gpio_count(node);

    for (i = 0; i < count; i++) {
        input_unregister_device(wyp_keys_gpio[i].input_dev);
        input_free_device(wyp_keys_gpio[i].input_dev);
    }
    
    for(i =0;i<count;i++)
    {
        printk("%s %s %d:释放按键%d中断处理程序\n",__FILE__,__FUNCTION__,__LINE__,i);
        free_irq(wyp_keys_gpio[i].irq,&wyp_keys_gpio[i]);
    }
    kfree(wyp_keys_gpio);
    return 0;
}
static const struct of_device_id wyp_keys_driver_match_table[] = 
{
    {.compatible = "wyp,gpio_keys_irq"},
    {},
};
static struct platform_driver wyp_keys_driver = {
    .probe = wyp_keys_probe,
   .remove = wyp_keys_remove,
   .driver = {
    .name = "wyp,gpio_keys_irq",
    .of_match_table = wyp_keys_driver_match_table,
   }
};


static int __init wyp_keys_init(void){
    printk("%s %s %d:platform_driver_register\n",__FILE__,__FUNCTION__,__LINE__);
    platform_driver_register(&wyp_keys_driver);
    return 0;
}

static void wyp_keys_exit(void)
{
    printk("%s %s %d:platform_driver_unregister\n",__FILE__,__FUNCTION__,__LINE__);
    platform_driver_unregister(&wyp_keys_driver);
}
 
module_init(wyp_keys_init);
module_exit(wyp_keys_exit);
MODULE_LICENSE("GPL");