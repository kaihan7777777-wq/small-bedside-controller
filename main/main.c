#include "stdio.h"
#include "string.h"
#include "freertos/FreeRTOS.h"
#include "driver/usb_serial_jtag.h"
#include "freertos/task.h"
#include "Device_core.h"
#include "esp_timer.h"
#include "Servo_driver.h"

#define CMD_TEXT_OFF "OFF"
#define CMD_TEXT_ON "ON"
#define CMD_TEXT_ERRO "ERROR"

#define RUN_SERVO_WRAP_TEST 0

static void input_feed_byte(uint8_t byte)
{
    static uint8_t line[31];
    static size_t len = 0;
    static bool too_long = false;

    if (byte == '\r' || byte == '\n')
    {
        if (len == 0)
        {
            return;
        }
        if (too_long)
        {
            puts("ERR LINE_TOO_LONG");
        }
        else if (len == 3 && memcmp(line, CMD_TEXT_OFF, 3) == 0)
        {

            puts("PARSED OFF");

            if (device_core_submit(APP_CMD_OFF) == pdPASS)
            {
                puts("QUEUED OFF");
            }
            else
            {
                puts("QUEUE_FULL OFF");
            }
        }
        else if (len == 2 && memcmp(line, CMD_TEXT_ON, 2) == 0)
        {

            puts("PARSED ON");

            if (device_core_submit(APP_CMD_ON) == pdPASS)
            {
                puts("QUEUED ON");
            }
            else
            {
                puts("QUEUE_FULL ON");
            }
        }
        else if (len == 7 &&
                 memcmp(line, "RECOVER", 7) == 0)
        {
            puts("PARSED RECOVER");

            if (device_core_recover() == pdPASS)
            {
                puts("RECOVER OK");
            }
            else
            {
                puts("RECOVER REJECTED");
            }
        }
        else if (len == 6 && memcmp(line, "STATUS", 6) == 0)
        {
            puts("PARSED STATUS");

            // 1. 调用 L4 接口获取状态快照
            device_status_t device_status = device_core_get_status();
            // 2. 一次性打印四个状态成员
            printf("pending=%u, active=%u, unfinished=%u, fault=%u\n",
                   (unsigned)device_status.pending,
                   (unsigned)device_status.active,
                   (unsigned)device_status.unfinished,
                   (unsigned)device_status.fault);
        }
        else if (len == 5 && memcmp(line, "DRAIN", 5) == 0)
        {
            app_cmd_t cmd;
            while (device_core_debug_try_pop(&cmd) == pdPASS)
            {
                printf("POP %u\n", (unsigned)cmd);
            }
            puts("QUEUE_EMPTY");
        }
        else if (len > 0)
        {
            printf("UNKNOWN len=%u\n", (unsigned)len);
        }

        len = 0;
        too_long = false;
        return;
    }

    if (len < sizeof(line))
    {
        line[len++] = byte;
    }
    else
    {
        too_long = true;
    }
}

static void test_servo_step(uint32_t now_ms)
{
    servo_state_t before = servo_get_status();

    servo_step(now_ms);

    servo_state_t after = servo_get_status();

    printf("now=0x%08X  state=%d -> %d\n",
           (unsigned int)now_ms,
           before,
           after);
}

static void test_servo_wrap(void)
{
    printf("===== WRAP TEST START =====\n");

    if (servo_press_start(SERVO_PRESS_LEFT) != SERVO_START_ACCEPTED)
    {
        printf("START FAILED\n");
        return;
    }

    test_servo_step(0xFFFFFFF0u);
    test_servo_step(0x00000000u);
    test_servo_step(0x000000B7u);
    test_servo_step(0x000000B8u);
    test_servo_step(0x0000011Bu);
    test_servo_step(0x0000011Cu);

    printf("===== WRAP TEST END =====\n");
}

static void test_servo_late(void)
{
    printf("===== LATE TEST START =====\n");

    if (servo_press_start(SERVO_PRESS_LEFT) != SERVO_START_ACCEPTED)
    {
        printf("START FAILED\n");
        return;
    }

    test_servo_step(0xFFFFFFF0u);
    test_servo_step(0x000000B7u);
    test_servo_step(0x000000C2u);
    test_servo_step(0x0000011Cu);
    test_servo_step(0x00000125u);
    test_servo_step(0x00000126u);

    printf("===== LATE TEST END =====\n");
}

void app_main(void)
{
    if (RUN_SERVO_WRAP_TEST)
    {
        vTaskDelay(pdMS_TO_TICKS(2000));

        test_servo_wrap();
        test_servo_late();

        return;
    }

    if (device_core_init() != pdPASS)
    {
        printf("设备初始化失败\n");
        return;
    }

    app_cmd_t cmd = APP_CMD_ON;

    BaseType_t result = device_core_submit(cmd);

    if (result == pdPASS)
    {
        printf("命令已入队:%d\n", (int)cmd);
    }
    else
    {
        printf("队列满，命令未入队\n");
    }

    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    if (!usb_serial_jtag_is_driver_installed())
    {
        ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&config));
    }

    uint8_t bytes[16];
    for (;;)
    {
        int count = usb_serial_jtag_read_bytes(bytes, sizeof(bytes), 0);
        for (int i = 0; i < count; ++i)
        {
            printf("RX %02X\n", (unsigned)bytes[i]);
            input_feed_byte(bytes[i]);
        }
        static uint32_t step_count = 0;
        static int64_t step_sum_us = 0;
        static int64_t step_max_us = 0;

        // 业务时间
        uint32_t now_ms = pdTICKS_TO_MS(xTaskGetTickCount());

        // 测量起点
        int64_t start_us = esp_timer_get_time();

        device_step(now_ms);

        // 测量终点
        int64_t elapsed_us = esp_timer_get_time() - start_us;

        indicator_step(now_ms);

        // 累计统计
        step_count++;
        step_sum_us += elapsed_us;

        // 更新最大值
        if (elapsed_us > step_max_us)
        {
            step_max_us = elapsed_us;
        }

        // 每100次输出一次
        if (step_count >= 100u)
        {
            int64_t step_avg_us = step_sum_us / step_count;

            printf("STEP n=%u avg=%lld us max=%lld us\n",
                   (unsigned)step_count,
                   (long long)step_avg_us,
                   (long long)step_max_us);

            // 开始下一批统计
            step_count = 0;
            step_sum_us = 0;
            step_max_us = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
