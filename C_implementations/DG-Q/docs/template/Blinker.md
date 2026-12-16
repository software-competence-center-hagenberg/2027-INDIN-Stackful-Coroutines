Step Chain:

```c
enum LED_BLINKER_STATE { ENABLE, ON, DISABLE, OFF };
LED_BLINKER_STATE current_state = ENABLE;
time_t led_state_change_time;

void led_blinker() {
  switch (current_state) {
    case ENABLE:
      enable_led();
      current_state = ON;
      led_state_change_time = get_current_time();
      break;
    case ON:
      if (get_current_time() > led_state_change_time + 50) { current_state = DISABLE; }
      break;
    case DISABLE:
      disable_led();
      current_state = OFF;
      led_state_change_time = get_current_time();
      break;
    case OFF:
      if (get_current_time() > led_state_change_time + 50) { current_state = ENABLE; }
      break;
  }
}
```

Coroutine:

```c
void led_blinker() {
  while (true) {
    enable_led();
    wait(50);
    disable_led();
    wait(50);
  }
}