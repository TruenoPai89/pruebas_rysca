#include "eth.h"
#include "arp.h"
#include "ipv4.h"
#include <rawnet.h>
#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <timerms.h>


//MENSAJE ARP

struct arp_msg {
    uint16_t hardware_type;
    uint16_t protocol_type;
    uint8_t hardware_size;
    uint8_t protocol_size;

    uint16_t op_code;
    mac_addr_t sender_mac_addr; // Diereción mac origen
    ipv4_addr_t sender_ip_addr;

    mac_addr_t target_mac_addr; //Dirección mac destino
    ipv4_addr_t target_ip_addr;
};
// Función que implementa todo el protocolo ARP
int arp_resolve(eth_iface_t * iface,ipv4_addr_t src,ipv4_addr_t dest, mac_addr_t mac){

    //Validar que la interfaz, la IP destino y el buffer MAC de salida no sean NULL
    if (iface == NULL || dest == NULL || mac == NULL) {
        fprintf(stderr, "arp_resolve(): ERROR parámetros inválidos\n"); 
        return -1;                                                     
    }
    
    // Mensaje ARP enviado
    struct arp_msg msg;
    //Mensaje ARP recibido
    struct arp_msg * msg_rep = NULL;
    msg.hardware_type = htons(1);
    msg.protocol_type = htons(0x0800);
    msg.hardware_size = MAC_ADDR_SIZE;
    msg.protocol_size = IPv4_ADDR_SIZE;

    msg.op_code = htons(1);

    eth_getaddr(iface, msg.sender_mac_addr);
    
    if (src != NULL) {
        memcpy(msg.sender_ip_addr, src, IPv4_ADDR_SIZE);
    } else {
        memcpy(msg.sender_ip_addr, IPv4_ZERO_ADDR, IPv4_ADDR_SIZE);
    }
    memset(msg.target_mac_addr,0, MAC_ADDR_SIZE);
    memcpy(msg.target_ip_addr, dest, IPv4_ADDR_SIZE);
    
    int error = eth_send(iface, MAC_BCAST_ADDR, 0x0806, (unsigned char* ) &msg, sizeof(struct arp_msg));

    if(error < 0){
        fprintf(stderr, "arp_resolve(): ERROR en eth_send()\n");
        return -1;
    }
    timerms_t timer;
    timerms_reset(&timer, 2000);
    mac_addr_t src_addr_recv;
    unsigned char buffer[ETH_MTU];
    int err;
    int is_reply = 0;
    int is_myip=0;

    do{
        is_reply = 0;
        is_myip=0;
        long int time_left = timerms_left(&timer);
        err = eth_recv(iface, src_addr_recv, 0x0806, buffer, ETH_MTU, time_left);
        if(err < 0){
            fprintf(stderr, "arp_resolve(): ERROR en eth_recv\n");
            return -1;
        }
        else if(err == 0){
            fprintf(stderr, "arp_resolve: ERROR: timeout\n");
            return -1;
        }
        else if(err < (int)sizeof(struct arp_msg)){
            fprintf(stderr, "arp_resolve: ERROR en la longitud del mensaje\n");
            continue;
        }

            msg_rep = (struct arp_msg*) buffer;
            is_myip = memcmp(msg_rep->sender_ip_addr, msg.target_ip_addr, sizeof(ipv4_addr_t)) == 0; 
            is_reply = (ntohs(msg_rep->op_code) == 0x0002);     
    }
    while (!(is_myip && is_reply));

    //printf("bucle terminado\n");

    memcpy(mac, msg_rep->sender_mac_addr, sizeof(mac_addr_t));
    
    return 0;
    
}