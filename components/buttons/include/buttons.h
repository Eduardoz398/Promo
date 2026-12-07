#pragma once
/* Six momentary contacts to GND with continuous internal pull-ups.
 * One press event after 30 ms debounce; no event on release or hold repeat.
 * Returns 0..5 (up/down/left/right/OK/back), or -1 when idle.
 */
void buttons_init(void);
int buttons_poll(void);
