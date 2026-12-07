#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "buttons.h"
static const int pins[] = {32, 33, 25, 26, 27, 19};
static int levels[40], pull[40];
static int64_t now;
int gpio_config(const gpio_config_t *c) {
    assert(c->mode == GPIO_MODE_INPUT && !c->pull_down_en && !c->intr_type);
    for (int i=0;i<6;i++) if (c->pin_bit_mask & (1ULL<<pins[i])) {
        assert(c->pull_up_en == GPIO_PULLUP_ENABLE);
        pull[pins[i]]=c->pull_up_en;
    }
    return 0;
}
int gpio_get_level(int pin) {
    assert(pull[pin]);
    return levels[pin];
}
int64_t esp_timer_get_time(void) { return now; }
static int poll(void) {
    int event=buttons_poll();
    for (int i=0;i<6;i++) assert(pull[pins[i]] == GPIO_PULLUP_ENABLE);
    return event;
}
static void edge(int i, int expected) {
    levels[pins[i]] ^= 1;
    now+=10000; assert(poll()==-1);
    now+=29999; assert(poll()==-1);
    now++; assert(poll()==expected);
    now+=1000000; assert(poll()==-1);
}
int main(void) {
    /* All boot combinations must be quiet, including buttons held down. */
    for(unsigned mask=0;mask<64;mask++) {
        for(int i=0;i<6;i++) levels[pins[i]]=((mask>>i)&1);
        buttons_init(); assert(poll()==-1); now+=100000; assert(poll()==-1);
    }
    for(int i=0;i<6;i++) for(int repeat=0;repeat<3;repeat++) {edge(i,i);edge(i,-1);}
    levels[32]=0; now+=10000; assert(poll()==-1);
    levels[32]=1; now+=10000; assert(poll()==-1);
    levels[32]=0; now+=10000; assert(poll()==-1);
    now+=29999; assert(poll()==-1);now++;assert(poll()==0);
    levels[32]=1;now+=10000;assert(poll()==-1);
    levels[32]=0;now+=10000;assert(poll()==-1);
    levels[32]=1;now+=10000;assert(poll()==-1);
    now+=30000;assert(poll()==-1);
    for(int i=0;i<6;i++) levels[pins[i]]=0;
    now+=10000;assert(poll()==-1);now+=30000;
    for(int i=0;i<6;i++) assert(poll()==i);
    assert(poll()==-1);
    buttons_init();now+=100000;assert(poll()==-1);
    for(int i=0;i<6;i++) levels[pins[i]]=1;
    now+=10000;assert(poll()==-1);now+=30000;
    assert(poll()==-1);
    puts("PASS: 64 boot states, six momentary press/release cycles, bounce rejection, no hold repeat or release events, simultaneous presses, continuous pull-ups");
}
