
#ifndef _ARP_H 
#define _ARP_H 

#include "eth.h"
#include "ipv4.h"



int arp_resolve ( eth_iface_t * iface,ipv4_addr_t src,ipv4_addr_t dest, mac_addr_t mac );

#endif