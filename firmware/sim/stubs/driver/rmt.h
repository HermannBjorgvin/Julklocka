#pragma once
#include <stdint.h>
typedef int gpio_num_t;
enum rmt_channel_t { RMT_CHANNEL_0 };
enum { RMT_IDLE_LEVEL_LOW };
struct rmt_item32_t {
  union {
    struct { uint32_t duration0 : 15, level0 : 1, duration1 : 15, level1 : 1; };
    uint32_t val;
  };
};
struct rmt_config_t {
  int clk_div = 0, mem_block_num = 0;
  struct { bool idle_output_en = false; int idle_level = 0; } tx_config;
};
#define RMT_DEFAULT_CONFIG_TX(gpio, channel) rmt_config_t{}
inline int rmt_config(const rmt_config_t *) { return 0; }
inline int rmt_driver_install(rmt_channel_t, int, int) { return 0; }
inline int rmt_write_items(rmt_channel_t, const rmt_item32_t *, int, bool) { return 0; }
