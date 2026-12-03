#include "VoltageMonitor.h"

#include "driver/rtc_io.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*ADC2_CH3, free on the pin sheet, has internal pull-down*/
#define ADC_GPIO GPIO_NUM_15
#define ADC_MAX_RAW 4095.0F
#define ADC_MAX_V 3.1F /* approx full scale at 12 dB attenuation */

#define BATTERY_MAX_V 8.4F
#define R_TOP_OHMS 81000.0F    /* external resistor, battery side */
#define R_BOTTOM_OHMS 15000.0F /* ESP32 internal pull-down (nominal) */

// Voltage reading period (ms)
#define PERIOD_MS 5000

// Task Parameters
#define VOLT_MONITOR_STACK_SIZE 4096
#define VOLT_MONITOR_PRIORITY 5

static const char *tag = "voltageMonitor";
static adc_oneshot_unit_handle_t adcHandle;
static adc_channel_t adcChannel;

static void voltageMonitorTask(void *arg)
{
  // ADC setup, really not sure exactly what its doing but it works
  adc_unit_t unit;
  adc_oneshot_io_to_channel(ADC_GPIO, &unit, &adcChannel);

  adc_oneshot_unit_init_cfg_t unitCfg = {.unit_id = unit};
  adc_oneshot_new_unit(&unitCfg, &adcHandle);

  adc_oneshot_chan_cfg_t chanCfg = {
      .atten = ADC_ATTEN_DB_12,
      .bitwidth = ADC_BITWIDTH_DEFAULT,
  };
  adc_oneshot_config_channel(adcHandle, adcChannel, &chanCfg);

  /* Internal pull-down acts as the bottom resistor of the divider */
  rtc_gpio_pulldown_en(ADC_GPIO);

  while (true)
  {
    int raw = 0;
    adc_oneshot_read(adcHandle, adcChannel, &raw);

    float pinVoltage = static_cast<float>(raw) / ADC_MAX_RAW * ADC_MAX_V;
    float batteryVoltage =
        pinVoltage * (R_TOP_OHMS + R_BOTTOM_OHMS) / R_BOTTOM_OHMS;
    float percent = batteryVoltage / BATTERY_MAX_V * 100.0F;

    ESP_LOGI(
        tag,
        "Pin: %.2f V, Battery: %.2f V (%.1f%%)",
        pinVoltage,
        batteryVoltage,
        percent);
    vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
  }
}

void voltageMonitorStart(void)
{
  xTaskCreate(
      voltageMonitorTask,
      "voltageMonitor",
      VOLT_MONITOR_STACK_SIZE,
      nullptr,
      VOLT_MONITOR_PRIORITY,
      nullptr);
}