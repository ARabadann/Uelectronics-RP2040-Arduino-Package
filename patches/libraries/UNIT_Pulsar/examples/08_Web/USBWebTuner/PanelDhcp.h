/*
    This file is part of the MicroPython project, http://micropython.org/

    The MIT License (MIT)

    Copyright (c) 2018-2019 Damien P. George

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
    THE SOFTWARE.

    Modified 2026 by Adrián Rabadán Ortiz for the UNIT Pulsar USB web examples:
    renamed to panel_dhcp_*, and no router or DNS is offered, so the
    computer keeps using its own Internet connection.
*/
#ifndef PULSAR_PANEL_DHCP_H
#define PULSAR_PANEL_DHCP_H
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus


#include "lwip/ip_addr.h"
#include "lwip/netif.h"

#define DHCPS_BASE_IP (16)
#define DHCPS_MAX_IP (8)

typedef struct _panel_dhcp_lease_t {
    uint8_t mac[6];
    uint16_t expiry;
} panel_dhcp_lease_t;

typedef struct _panel_dhcp_t {
    ip_addr_t ip;
    ip_addr_t nm;
    panel_dhcp_lease_t lease[DHCPS_MAX_IP];
    struct udp_pcb *udp;
    struct netif *netif; // If set, bind DHCP to this specific interface
} panel_dhcp_t;

void panel_dhcp_init(panel_dhcp_t *d, ip_addr_t *ip, ip_addr_t *nm, struct netif *netif);
void panel_dhcp_deinit(panel_dhcp_t *d);
#ifdef __cplusplus
}
#endif // __cplusplus


#endif // PULSAR_PANEL_DHCP_H
