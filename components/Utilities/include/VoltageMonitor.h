#ifndef VOLTAGE_MONITOR_H
#define VOLTAGE_MONITOR_H

/* Sets up the ADC on GPIO 39 and starts a task that prints the voltage every 5
 * s */
void voltageMonitorStart(void);

#endif
