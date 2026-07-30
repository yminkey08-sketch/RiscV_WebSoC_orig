#include "system.h"

#define BUILD_DATE  0x20260727
#define BUILD_TIME  0x00000001

// CPU FIFO 硬件地址 → 字节偏移 = addr * 4
#define FIFO_BASE    0x80000000
#define REG_RD_EMPTY     (*(volatile uint32_t*)(FIFO_BASE + 0x6000 * 4))
#define REG_RD_POP       (*(volatile uint32_t*)(FIFO_BASE + 0x6001 * 4))
#define REG_RD_LEN       (*(volatile uint32_t*)(FIFO_BASE + 0x6002 * 4))
#define REG_RD_REN       (*(volatile uint32_t*)(FIFO_BASE + 0x6003 * 4))
#define REG_RD_ADDR      (*(volatile uint32_t*)(FIFO_BASE + 0x6004 * 4))
#define REG_RD_DATA      (*(volatile uint32_t*)(FIFO_BASE + 0x6005 * 4))
#define REG_WR_FULL      (*(volatile uint32_t*)(FIFO_BASE + 0x6100 * 4))
#define REG_WR_WEN       (*(volatile uint32_t*)(FIFO_BASE + 0x6101 * 4))
#define REG_WR_ADDR      (*(volatile uint32_t*)(FIFO_BASE + 0x6102 * 4))
#define REG_WR_DATA      (*(volatile uint32_t*)(FIFO_BASE + 0x6103 * 4))
#define REG_WR_LEN       (*(volatile uint32_t*)(FIFO_BASE + 0x6104 * 4))
#define REG_WR_PUSH      (*(volatile uint32_t*)(FIFO_BASE + 0x6106 * 4))

#define PKT_BUF_SIZE  2048
static uint8_t pkt_buf[PKT_BUF_SIZE];
static uint32_t pkt_cnt = 0;

void designInit() {
    LCPU_REGS->my_reg.sw_build_date = BUILD_DATE;
    LCPU_REGS->my_reg.sw_build_time = BUILD_TIME;
    LCPU_REGS->my_reg.led_0 = 0x0;
}

void designApp() {
    // 1. 检查是否有收到的包
    if (REG_RD_EMPTY != 0)
        return;

    // 2. 读包长度
    uint32_t pkt_len = REG_RD_LEN;
    if (pkt_len == 0 || pkt_len > PKT_BUF_SIZE) {
        REG_RD_POP = 1;  // 丢弃异常包
        return;
    }

    // 3. 逐字节读包 (先设地址, 读两次: 第1次触发总线, 第2次取有效数据)
    for (uint32_t i = 0; i < pkt_len; i++) {
        REG_RD_ADDR = i;
        REG_RD_REN  = 1;
        (void)REG_RD_DATA;                // dummy read, 等总线稳定
        pkt_buf[i]  = REG_RD_DATA & 0xFF; // 有效数据
    }

    // 4. LED 翻转 — 收到一个包
    pkt_cnt++;
    LCPU_REGS->my_reg.led_0 = pkt_cnt & 0xF;

    // 5. 释放接收包
    REG_RD_POP = 1;

    // 6. 等发送 FIFO 就绪
    while (REG_WR_FULL != 0) { }

    // 7. 逐字节写回 (原样回发)
    for (uint32_t i = 0; i < pkt_len; i++) {
        REG_WR_ADDR = i;
        REG_WR_DATA = pkt_buf[i];
        REG_WR_WEN  = 1;
    }

    // 8. 推送发送
    REG_WR_LEN  = pkt_len;
    REG_WR_PUSH = 1;
}
