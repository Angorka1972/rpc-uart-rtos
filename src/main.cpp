
#include "transport.h"
#include "app.h"
#include "link_layer.h"
#include "uart_phys.h"
#include "rtos_port.h"
#include <stdio.h>
#include <string.h>
#include <vector>

int main() {
    transport_init();
    app_register_functions();

    // Demo: make a request to ourselves (loopback UART mock)
    vTaskDelay(50);
    const char* fname = "add_u16";
    uint8_t args[4] = { 5, 0, 10, 0 }; // 5 + 10
    uint8_t resp[256];
    size_t r = transport_call(fname, args, sizeof(args), resp, sizeof(resp), 500);
    if (r > 0 && resp[0] == 0x16 /*TL_RESP*/) {
        // resp: [type][seq][name...0][payload...]
        const char* name = (const char*)&resp[2];
        size_t name_len = strnlen(name, 64);
        const uint8_t* payload = &resp[2 + name_len + 1];
        uint16_t val = (uint16_t)payload[0] | ((uint16_t)payload[1] << 8);
        printf("RPC '%s' ok, result=%u\\n", name, (unsigned)val);
    } else {
        printf("RPC failed or timeout\\n");
    }

    // Keep threads alive a bit for demo
    vTaskDelay(100);
    return 0;
}
