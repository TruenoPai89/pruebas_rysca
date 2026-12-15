#include "eth.h"
#include "arp.h"
#include "ipv4.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <libgen.h>

int main (int argc, char * argv[]) {
    /* Mostrar mensaje de ayuda si el número de argumentos es incorrecto */
    char * myself = basename(argv[0]);
    if (argc != 4) { //Deben recibirse 4 argumentos (ejecutable + iface + IP_origen + IP_destino)
        printf("Uso: %s <iface> <dir.IP_origen> <dir.IP_destino>\n", myself); 
        printf("           <iface>: Nombre de la interfaz Ethernet\n");
        printf("   <dir.IP_origen>: Dirección IPv4 origen\n");               
        printf("  <dir.IP_destino>: Dirección IPv4 a resolver\n");       
        exit(-1);
    }
    
    // Procesar los argumentos por línea de comandos
    char * iface_name = argv[1];
    char * src_str = argv[2];
    char * addr_str = argv[3];
    ipv4_addr_t addr;
    ipv4_addr_t src;
    
    int err = ipv4_str_addr(addr_str, addr);
    if (err != 0) {
        fprintf(stderr, "%s: Dirección IP incorrecta: `%s`\n", myself, argv[3]);
        exit(-1);
    }

    err = ipv4_str_addr(src_str, src);
    if (err != 0) {
        fprintf(stderr, "%s: Dirección IP incorrecta: `%s`\n", myself, argv[2]);
        exit(-1);
    }

    char ipv4_str_buffer[IPv4_STR_MAX_LENGTH]; 
    ipv4_addr_str(addr, ipv4_str_buffer);

    // Abrir la interfaz Ethernet
    eth_iface_t * interfaz = eth_open(iface_name);
    if (interfaz == NULL) {
        fprintf(stderr, "%s: Error en eth_open(%s)\n", myself, iface_name);
        exit(-1);
    }

    int error_code;
    mac_addr_t mac_addr;
    
    error_code = arp_resolve(interfaz,src, addr, mac_addr);
    
    if (error_code == -1) {
        fprintf(stderr, "%s: No se puede resolver la dirección IP %s\n", myself, ipv4_str_buffer);
        eth_close(interfaz);
        exit(-1);
    } else {
        char mac_str[MAC_STR_LENGTH];
        mac_addr_str(mac_addr, mac_str);
        
        printf("La MAC para la IP %s es %s\n", ipv4_str_buffer, mac_str);
    }
    
    eth_close(interfaz);

    return 0;
}