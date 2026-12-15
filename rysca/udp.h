#ifndef _UDP_H_
#define _UDP_H_

#include "ipv4.h"
#include "eth.h" 
#include <stdint.h>

#define UDP_MTU 1472 

typedef struct udp_layer {
    uint16_t port;
    struct ipv4_layer *layer_ipv4;
} udp_layer_t;

udp_layer_t* udp_open(uint16_t port, char *file_conf, char *file_conf_route);

int udp_close(udp_layer_t *layer_udp);

int udp_send(udp_layer_t *layer_udp, uint16_t dst_port, ipv4_addr_t dst_ip, unsigned char *payload, int payload_len);

int udp_recv(udp_layer_t *layer_udp, ipv4_addr_t src_ip, uint16_t *src_port, unsigned char buffer[], int buf_len, long int timeout);

#endif