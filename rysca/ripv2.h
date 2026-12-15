#ifndef _RIPV2_H
#define _RIPV2_H

#include "ipv4.h"
#include <stdint.h>

#define RIPV2_PORT 520
#define RIPV2_MCAST_ADDR "224.0.0.9"
#define RIPV2_VERSION 2

// Tipos de mensaje RIPv2
#define RIPV2_REQUEST 1
#define RIPV2_RESPONSE 2

// Familia de direcciones
#define RIPV2_AF_UNSPEC 0
#define RIPV2_AF_INET 2

// Constantes de tamaño y temporizadores
#define RIPV2_MAX_ENTRIES 25
#define RIPV2_HEADER_SIZE 4
#define RIPV2_RTE_SIZE 20
#define RIPV2_METRIC_INF 16
#define RIPV2_TIMEOUT 180000

// Entrada de vector distancia (RTE) - 20 bytes
typedef struct entrada_rip {
    uint16_t familia_direcciones;
    uint16_t etiqueta_ruta;
    ipv4_addr_t subred;
    ipv4_addr_t mascara;
    ipv4_addr_t siguiente_salto;
    uint32_t metrica;
} entrada_rip_t;

// Mensaje RIPv2 - 4 bytes de cabecera + hasta 25 entradas
typedef struct ripv2_msg {
    uint8_t tipo;
    uint8_t version;
    uint16_t dominio_encaminamiento;
    entrada_rip_t vectores_distancia[RIPV2_MAX_ENTRIES];
} ripv2_msg_t;

#endif /* _RIPV2_H */