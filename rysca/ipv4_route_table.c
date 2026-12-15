#include "ipv4_route_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>


/* ipv4_route_t * ipv4_route_create
 * ( ipv4_addr_t subnet, ipv4_addr_t mask, char* iface, ipv4_addr_t gw );
 * 
 * DESCRIPCI�N: 
 *   Esta funci�n crea una ruta IPv4 con los par�metros especificados:
 *   direcci�n de subred, m�scara, nombre de interfaz y direcci�n de siguiente
 *   salto.
 *
 *   Esta funci�n reserva memoria para la estructura creada. Debe utilizar la
 *   funci�n 'ipv4_route_free()' para liberar dicha memoria.
 *
 * PAR�METROS:
 *   'subnet': Direcci�n IPv4 de la subred destino de la nueva ruta.
 *     'mask': M�scara de la subred destino de la nueva ruta.
 *    'iface': Nombre del interfaz empleado para llegar a la subred destino de
 *             la nueva  ruta.
 *             Debe tener una longitud m�xima de 'IFACE_NAME_LENGTH' caracteres.
 *       'gw': Direcci�n IPv4 del encaminador empleado para llegar a la subred
 *             destino de la nueva ruta.
 *
 * VALOR DEVUELTO:
 *   La funci�n devuelve un puntero a la ruta creada.
 * 
 * ERRORES:
 *   La funci�n devuelve 'NULL' si no ha sido posible reservar memoria para
 *   crear la ruta.
 */
ipv4_route_t * ipv4_route_create
( ipv4_addr_t subnet, ipv4_addr_t mask, char* iface, ipv4_addr_t gw )
{
  ipv4_route_t * route = (ipv4_route_t *) malloc(sizeof(struct ipv4_route));

  if ((route != NULL) && 
      (subnet != NULL) && (mask != NULL) && (iface != NULL) && (gw != NULL)) {
    memcpy(route->subnet_addr, subnet, IPv4_ADDR_SIZE);
    memcpy(route->subnet_mask, mask, IPv4_ADDR_SIZE);
    strncpy(route->iface, iface, IFACE_NAME_MAX_LENGTH);
    memcpy(route->gateway_addr, gw, IPv4_ADDR_SIZE);
  }
  
  return route;
}


/* int ipv4_route_lookup ( ipv4_route_t * route, ipv4_addr_t addr );
 *
 * DESCRIPCI�N:
 *   Esta funci�n indica si la direcci�n IPv4 especificada pertence a la
 *   subred indicada. En ese caso devuelve la longitud de la m�scara de la
 *   subred.
 *
 * ************************************************************************
 * * Esta funci�n NO est� implementada, debe implementarla usted para que *
 * * funcione correctamente la funci�n 'ipv4_route_table_lookup()'.       *
 * ************************************************************************
 * 
 * PAR�METROS:
 *   'route': Ruta a la subred que se quiere comprobar.
 *    'addr': Direcci�n IPv4 destino.
 *
 * VALOR DEVUELTO:
 *   Si la direcci�n IPv4 pertenece a la subred de la ruta especificada, debe
 *   devolver un n�mero positivo que indica la longitud del prefijo de
 *   subred. Esto es, el n�mero de bits a uno de la m�scara de subred.
 *   La funci�n devuelve '-1' si la direcci�n IPv4 no pertenece a la subred
 *   apuntada por la ruta especificada.
 */
int ipv4_route_lookup ( ipv4_route_t * route, ipv4_addr_t addr )
{
  int mask = 0;
  uint16_t res;
  uint16_t red;
  for(int i= 0; i < 4; i++){
    res = addr[i] & route->subnet_mask[i];
    red = route->subnet_addr[i];
    if(res == red)
    {
      switch(route->subnet_mask[i]){
        case 255: // 11111111 (8 bits)
        mask += 8;
        break;
        case 254: // 11111110 (7 bits)
        mask += 7;
        break;
        case 252: // 11111100 (6 bits)
        mask += 6;
        break;
        case 248: // 11111000 (5 bits)
        mask += 5;
        break;
        case 240: // 11110000 (4 bits)
        mask += 4;
        break;
        case 224: // 11100000 (3 bits)
        mask += 3;
        break;
        case 192: // 11000000 (2 bits)
        mask += 2;
        break;
        case 128: // 10000000 (1 bit)
        mask += 1;
        break;
        case 0:   // 00000000 (0 bits)
        mask += 0;
        break;
        default:
        mask +=0;
        break;
      }
    }
    else{
      return -1;
    }
  }
  return mask;
}

/* void ipv4_route_print ( ipv4_route_t * route );
 *
 * DESCRIPCI�N:
 *   Esta funci�n imprime la ruta especificada por la salida est�ndar.
 *
 * PAR�METROS:
 *   'route': Ruta que se desea imprimir.
 */
void ipv4_route_print ( ipv4_route_t * route )
{
  if (route != NULL) {
    char subnet_str[IPv4_STR_MAX_LENGTH];
    ipv4_addr_str(route->subnet_addr, subnet_str);
    char mask_str[IPv4_STR_MAX_LENGTH];
    ipv4_addr_str(route->subnet_mask, mask_str);
    char* iface_str = route->iface;
    char gw_str[IPv4_STR_MAX_LENGTH];
    ipv4_addr_str(route->gateway_addr, gw_str);

    printf("%s/%s via %s dev %s", subnet_str, mask_str, gw_str, iface_str);
  }
}


/* void ipv4_route_free ( ipv4_route_t * route );
 *
 * DESCRIPCI�N:
 *   Esta funci�n libera la memoria reservada para la ruta especificada, que
 *   ha sido creada con 'ipv4_route_create()'.
 *
 * PAR�METROS:
 *   'route': Ruta que se desea liberar.
 */
void ipv4_route_free ( ipv4_route_t * route )
{
  if (route != NULL) {
    free(route);
  }
}

/* ipv4_route_t* ipv4_route_read ( char* filename, int linenum, char * line )
 *
 * DESCRIPCI�N:
 *   Esta funci�n crea una ruta IPv4 a partir de la l�nea del fichero
 *   de la tabla de rutas especificada.
 *
 * PAR�METROS:
 *   'filename': Nombre del fichero de la tabla de rutas
 *    'linenum': N�mero de l�nea del fichero de la tabal de rutas.
 *       'line': L�nea del fichero de la tabla de rutas a procesar.
 *
 * VALOR DEVUELTO:
 *   La ruta le�da, o NULL si no se ha leido ninguna ruta.
 *
 * ERRORES:
 *   La funci�n imprime un mensaje de error y devuelve NULL si se ha
 *   producido alg�n error al leer la ruta.
 */
ipv4_route_t* ipv4_route_read ( char* filename, int linenum, char * line )
{
  ipv4_route_t* route = NULL;

  char subnet_str[256];
  char mask_str[256];
  char iface_name[256];
  char gw_str[256];

  /* Parse line: Format "<subnet> <mask> <iface> <gw>\n" */
  int params = sscanf(line, "%s %s %s %s\n", 
	       subnet_str, mask_str, iface_name, gw_str);
  if (params != 4) {
    fprintf(stderr, "%s:%d: Invalid IPv4 Route format: '%s' (%d params)\n",
	    filename, linenum, line, params);
    fprintf(stderr, 
	    "%s:%d: Format must be: <subnet> <mask> <iface> <gw>\n",
	    filename, linenum);
    return NULL;
  }
    
  /* Parse IPv4 route subnet address */
  ipv4_addr_t subnet;
  int err = ipv4_str_addr(subnet_str, subnet);
  if (err == -1) {
    fprintf(stderr, "%s:%d: Invalid <subnet> value: '%s'\n", 
	    filename, linenum, subnet_str);
    return NULL;
  }
  
  /* Parse IPv4 route subnet mask */
  ipv4_addr_t mask;
  err = ipv4_str_addr(mask_str, mask);
  if (err == -1) {
    fprintf(stderr, "%s:%d: Invalid <mask> value: '%s'\n",
	    filename, linenum, mask_str);
    return NULL;
  }
  
  /* Parse IPv4 route gateway */
  ipv4_addr_t gateway;
  err = ipv4_str_addr(gw_str, gateway);
  if (err == -1) {
    fprintf(stderr, "%s:%d: Invalid <gw> value: '%s'\n",
	    filename, linenum, gw_str);
    return NULL;
  }
  
  /* Create new route with parsed parameters */
  route = ipv4_route_create(subnet, mask, iface_name, gateway);
  if (route == NULL) {
    fprintf(stderr, "%s:%d: Error creating the new route\n",
	    filename, linenum);    
  }
  
  return route;
}


/* void ipv4_route_output ( ipv4_route_t * route, FILE * out );
 *
 * DESCRIPCI�N:
 *   Esta funci�n imprime por la salida indicada la ruta IPv4
 *   especificada.
 *
 * PAR�METROS:
 *      'route': Ruta a imprimir.
 *     'header': '0' para imprimir una l�nea con la cabecera de la ruta.
 *        'out': Salida por la que imprimir la ruta.
 *
 * VALOR DEVUELTO:
 *   La funci�n devuelve '0' si la ruta se ha impreso correctamente.
 *
 * ERRORES:
 *   La funci�n devuelve '-1' si se ha producido alg�n error al escribir por
 *   la salida indicada.
 */
int ipv4_route_output ( ipv4_route_t * route, int header, FILE * out )
{
  int err;

  if (header == 0) {
    err = fprintf(out, "# SubnetAddr  \tSubnetMask    \tIface  \tGateway\n");
    if (err < 0) {
      return -1;
    }
  }
  
  char subnet_str[IPv4_STR_MAX_LENGTH];
  char mask_str[IPv4_STR_MAX_LENGTH];
  char* ifname = NULL;
  char gw_str[IPv4_STR_MAX_LENGTH];

  if (route != NULL) {
      ipv4_addr_str(route->subnet_addr, subnet_str);
      ipv4_addr_str(route->subnet_mask, mask_str);
      ifname = route->iface;
      ipv4_addr_str(route->gateway_addr, gw_str);

      err = fprintf(out, "%-15s\t%-15s\t%s\t%-15s\n",
		    subnet_str, mask_str, ifname, gw_str);
      if (err < 0) {
        return -1;
      }
  }

  return 0;
}



struct ipv4_route_table {
  ipv4_route_t * routes[IPv4_ROUTE_TABLE_SIZE];
};

/* ipv4_route_table_t * ipv4_route_table_create();
 * 
 * DESCRIPCI�N: 
 *   Esta funci�n crea una tabla de rutas IPv4 vac�a.
 *
 *   Esta funci�n reserva memoria para la tabla de rutas creada, para
 *   liberarla es necesario llamar a la funci�n 'ipv4_route_table_free()'.
 *
 * VALOR DEVUELTO:
 *   La funci�n devuelve un puntero a la tabla de rutas creada.
 *
 * ERRORES:
 *   La funci�n devuelve 'NULL' si no ha sido posible reservar memoria para
 *   crear la tabla de rutas.
 */
ipv4_route_table_t * ipv4_route_table_create()
{
  ipv4_route_table_t * table;

  table = (ipv4_route_table_t *) malloc(sizeof(struct ipv4_route_table));
  if (table != NULL) {
    int i;
    for (i=0; i<IPv4_ROUTE_TABLE_SIZE; i++) {
      table->routes[i] = NULL;
    }
  }

  return table;
}


/* int ipv4_route_table_add ( ipv4_route_table_t * table, 
 *                            ipv4_route_t * route );
 * DESCRIPCI�N: 
 *   Esta funci�n a�ade la ruta especificada en la primera posici�n libre de
 *   la tabla de rutas.
 *
 * PAR�METROS:
 *   'table': Tabla donde a�adir la ruta especificada.
 *   'route': Ruta a a�adir en la tabla de rutas.
 * 
 * VALOR DEVUELTO:
 *   La funci�n devuelve el indice de la posici�n [0,IPv4_ROUTE_TABLE_SIZE-1]
 *   donde se ha a�adido la ruta especificada.
 * 
 * ERRORES:
 *   La funci�n devuelve '-1' si no ha sido posible a�adir la ruta
 *   especificada.
 */
int ipv4_route_table_add ( ipv4_route_table_t * table, ipv4_route_t * route )
{
  int route_index = -1;

  if (table != NULL) {
    /* Find an empty place in the route table */
    int i;
    for (i=0; i<IPv4_ROUTE_TABLE_SIZE; i++) {
      if (table->routes[i] == NULL) {
        table->routes[i] = route;
        route_index = i;
        break;
      }
    }
  }

  return route_index;
}


/* ipv4_route_t * ipv4_route_table_remove ( ipv4_route_table_t * table, 
 *                                          int index );
 *
 * DESCRIPCI�N:
 *   Esta funci�n borra la ruta almacenada en la posici�n de la tabla de rutas
 *   especificada.
 *   
 *   Esta funci�n NO libera la memoria reservada para la ruta borrada. Para
 *   ello es necesario utilizar la funci�n 'ipv4_route_free()' con la ruta
 *   devuelta.
 *
 * PAR�METROS:
 *   'table': Tabla de rutas de la que se desea borrar una ruta.
 *   'index': �ndice de la ruta a borrar. Debe tener un valor comprendido
 *            entre [0, IPv4_ROUTE_TABLE_SIZE-1].
 * 
 * VALOR DEVUELTO:
 *   Esta funci�n devuelve la ruta que estaba almacenada en la posici�n
 *   indicada.
 *
 * ERRORES:
 *   Esta funci�n devuelve 'NULL' si la ruta no ha podido ser borrada, o no
 *   exist�a ninguna ruta en dicha posici�n.
 */
ipv4_route_t * ipv4_route_table_remove ( ipv4_route_table_t * table, int index )
{
  ipv4_route_t * removed_route = NULL;
  
  if ((table != NULL) && (index >= 0) && (index < IPv4_ROUTE_TABLE_SIZE)) {
    removed_route = table->routes[index];
    table->routes[index] = NULL;
  }

  return removed_route;
}


/* ipv4_route_t * ipv4_route_table_lookup ( ipv4_route_table_t * table, 
 *                                          ipv4_addr_t addr );
 * 
 * DESCRIPCI�N:
 *   Esta funci�n devuelve la mejor ruta almacenada en la tabla de rutas para
 *   alcanzar la direcci�n IPv4 destino especificada.
 *
 *   Esta funci�n recorre toda la tabla de rutas buscando rutas que contengan
 *   a la direcci�n IPv4 indicada. Para ello emplea la funci�n
 *   'ipv4_route_lookup()'. De todas las rutas posibles se devuelve aquella
 *   con el prefijo m�s espec�fico, esto es, aquella con la m�scara de subred
 *   mayor.
 * 
 * PAR�METROS:
 *   'table': Tabla de rutas en la que buscar la direcci�n IPv4 destino.
 *    'addr': Direcci�n IPv4 destino a buscar.
 *
 * VALOR DEVUELTO:
 *   Esta funci�n devuelve la ruta m�s espec�fica para llegar a la direcci�n
 *   IPv4 indicada.
 *
 * ERRORES:
 *   Esta funci�n devuelve 'NULL' si no no existe ninguna ruta para alcanzar
 *   la direcci�n indicada, o si no ha sido posible realizar la b�squeda.
 */
ipv4_route_t * ipv4_route_table_lookup ( ipv4_route_table_t * table, 
                                         ipv4_addr_t addr )
{
  ipv4_route_t * best_route = NULL;
  int best_route_prefix = -1;

  if (table != NULL) {
    int i;
    for (i=0; i<IPv4_ROUTE_TABLE_SIZE; i++) {
      ipv4_route_t * route_i = table->routes[i];
      if (route_i != NULL) {
        int route_i_lookup = ipv4_route_lookup(route_i, addr);
        if (route_i_lookup > best_route_prefix) {
          best_route = route_i;
          best_route_prefix = route_i_lookup;
        }
      }
    }
  }
  
  return best_route;
}


/* ipv4_route_t * ipv4_route_table_get ( ipv4_route_table_t * table, int index );
 * 
 * DESCRIPCI�N:
 *   Esta funci�n devuelve la ruta almacenada en la posici�n de la tabla de
 *   rutas especificada.
 *
 * PAR�METROS:
 *   'table': Tabla de rutas de la que se desea obtener una ruta.
 *   'index': �ndice de la ruta consultada. Debe tener un valor comprendido
 *            entre [0, IPv4_ROUTE_TABLE_SIZE-1].
 * 
 * VALOR DEVUELTO:
 *   Esta funci�n devuelve la ruta almacenada en la posici�n de la tabla de
 *   rutas indicada.
 *
 * ERRORES:
 *   Esta funci�n devuelve 'NULL' si no ha sido posible consultar la tabla de
 *   rutas, o no existe ninguna ruta en dicha posici�n.
 */
ipv4_route_t * ipv4_route_table_get ( ipv4_route_table_t * table, int index )
{
  ipv4_route_t * route = NULL;

  if ((table != NULL) && (index >= 0) && (index < IPv4_ROUTE_TABLE_SIZE)) {
    route = table->routes[index];
  }
  
  return route;
}


/* int ipv4_route_table_find ( ipv4_route_table_t * table, ipv4_addr_t subnet, 
 *                                                         ipv4_addr_t mask );
 *
 * DESCRIPCI�N:
 *   Esta funci�n devuelve el �ndice de la ruta para llegar a la subred
 *   especificada.
 *
 * PAR�METROS:
 *    'table': Tabla de rutas en la que buscar la subred.
 *   'subnet': Direcci�n de la subred a buscar.
 *     'mask': M�scara de la subred a buscar.
 * 
 * VALOR DEVUELTO:
 *   Esta funci�n devuelve la posici�n de la tabla de rutas donde se encuentra
 *   la ruta que apunta a la subred especificada.
 *
 * ERRORES:
 *   La funci�n devuelve '-1' si no se ha encontrado la ruta especificada o
 *   '-2' si no ha sido posible realizar la b�squeda.
 */
int ipv4_route_table_find
( ipv4_route_table_t * table, ipv4_addr_t subnet, ipv4_addr_t mask )
{
  int route_index = -2;

  if (table != NULL) {
    route_index = -1;
    int i;
    for (i=0; i<IPv4_ROUTE_TABLE_SIZE; i++) {
      ipv4_route_t * route_i = table->routes[i];
      if (route_i != NULL) {
        int same_subnet = 
          (memcmp(route_i->subnet_addr, subnet, IPv4_ADDR_SIZE) == 0);
        int same_mask = 
          (memcmp(route_i->subnet_mask, mask, IPv4_ADDR_SIZE) == 0);
        
        if (same_subnet && same_mask) {
          route_index = i;
          break;
        }
      }
    }
  }

  return route_index;
}


/* void ipv4_route_table_free ( ipv4_route_table_t * table );
 *
 * DESCRIPCI�N:
 *   Esta funci�n libera la memoria reservada para la tabla de rutas
 *   especificada, incluyendo todas las rutas almacenadas en la misma,
 *   mediante la funci�n 'ipv4_route_free()'.
 *
 * PAR�METROS:
 *   'table': Tabla de rutas a borrar.
 */
void ipv4_route_table_free ( ipv4_route_table_t * table )
{
  if (table != NULL) {
    int i;
    for (i=0; i<IPv4_ROUTE_TABLE_SIZE; i++) {
      ipv4_route_t * route_i = table->routes[i];
      if (route_i != NULL) {
        table->routes[i] = NULL;
        ipv4_route_free(route_i);
      }
    }
    free(table);
  }
}


/* int ipv4_route_table_read ( char * filename, ipv4_route_table_t * table );
 *
 * DESCRIPCI�N:
 *   Esta funci�n lee el fichero especificado y a�ade las rutas IPv4
 *   est�ticas le�das en la tabla de rutas indicada.
 *
 * PAR�METROS:
 *   'filename': Nombre del fichero con rutas IPv4 que se desea leer.
 *      'table': Tabla de rutas donde a�adir las rutas leidas.
 *
 * VALOR DEVUELTO:
 *   La funci�n devuelve el n�mero de rutas leidas y a�adidas en la tabla, o
 *   '0' si no se ha leido ninguna ruta.
 *
 * ERRORES:
 *   La funci�n devuelve '-1' si se ha producido alg�n error al leer el
 *   fichero de rutas.
 */
int ipv4_route_table_read ( char * filename, ipv4_route_table_t * table )
{
  int read_routes = 0;

  FILE * routes_file = fopen(filename, "r");
  if (routes_file == NULL) {
    fprintf(stderr, "Error opening input IPv4 Routes file \"%s\": %s.\n",
            filename, strerror(errno));
    return -1;
  }

  int linenum = 0;
  char line_buf[1024];
  int err = 0;

  while ((! feof(routes_file)) && (err==0)) {

    linenum++;

    /* Read next line of file */
    char* line = fgets(line_buf, 1024, routes_file);
    if (line == NULL) {
      break;
    }

    /* If this line is empty or a comment, just ignore it */
    if ((line_buf[0] == '\n') || (line_buf[0] == '#')) {
      err = 0;
      continue;
    }

    /* Parse route from line */
    ipv4_route_t* new_route = ipv4_route_read(filename, linenum, line);
    if (new_route == NULL) {
      err = -1;
      break;
    }
      
    /* Add new route to Route Table */
    if (table != NULL) {
      err = ipv4_route_table_add(table, new_route);
      if (err >= 0) {
	err = 0;
	read_routes++;
      }
    }
  } /* while() */

  if (err == -1) {
    read_routes = -1;
  }

  /* Close IP Route Table file */
  fclose(routes_file);

  return read_routes;
}


/* void ipv4_route_table_output ( ipv4_route_table_t * table, FILE * out );
 *
 * DESCRIPCI�N:
 *   Esta funci�n imprime por la salida indicada la tabla de rutas IPv4
 *   especificada.
 *
 * PAR�METROS:
 *      'table': Tabla de rutas a imprimir.
 *        'out': Salida por la que imprimir la tabla de rutas.
 *
 * VALOR DEVUELTO:
 *   La funci�n devuelve el n�mero de rutas impresas por la salida indicada, o
 *   '0' si la tabla de rutas estaba vacia.
 *
 * ERRORES:
 *   La funci�n devuelve '-1' si se ha producido alg�n error al escribir por
 *   la salida indicada.
 */
int ipv4_route_table_output ( ipv4_route_table_t * table, FILE * out )
{
  int err;

  int i;
  for (i=0; i<IPv4_ROUTE_TABLE_SIZE; i++) {
    ipv4_route_t * route_i = ipv4_route_table_get(table, i);
    if (route_i != NULL) {
      err = ipv4_route_output(route_i, i, out);
      if (err == -1) {
	return -1;
      }
    }
  }

  return 0;
}


/* int ipv4_route_table_write ( ipv4_route_table_t * table, char * filename );
 *
 * DESCRIPCI�N:
 *   Esta funci�n almacena en el fichero especificado la tabla de rutas IPv4
 *   indicada.
 *
 * PAR�METROS:
 *      'table': Tabla de rutas a almacenar.
 *   'filename': Nombre del fichero donde se desea almacenar la tabla de
 *               rutas.
 *
 * VALOR DEVUELTO:
 *   La funci�n devuelve el n�mero de rutas almacenadas en el fichero de
 *   rutas, o '0' si la tabla de rutas estaba vacia.
 *
 * ERRORES:
 *   La funci�n devuelve '-1' si se ha producido alg�n error al escribir el
 *   fichero de rutas.
 */
int ipv4_route_table_write ( ipv4_route_table_t * table, char * filename )
{
  int num_routes = 0;

  FILE * routes_file = fopen(filename, "w");
  if (routes_file == NULL) {
    fprintf(stderr, "Error opening output IPv4 Routes file \"%s\": %s.\n",
            filename, strerror(errno));
    return -1;
  }

  fprintf(routes_file, "# %s\n", filename);
  fprintf(routes_file, "#\n");

  if (table != NULL) {
    num_routes = ipv4_route_table_output (table, routes_file);
    if (num_routes == -1) {
      fprintf(stderr, "Error writing IPv4 Routes file \"%s\": %s.\n",
              filename, strerror(errno));
      return -1;
    }
  }

  fclose(routes_file);
  
  return num_routes;
}


/* void ipv4_route_table_print ( ipv4_route_table_t * table );
 *
 * DESCRIPCI�N:
 *   Esta funci�n imprime por la salida est�ndar la tabla de rutas IPv4
 *   especificada.
 *
 * PAR�METROS:
 *      'table': Tabla de rutas a imprimir.
 */
void ipv4_route_table_print ( ipv4_route_table_t * table )
{
  if (table != NULL) {
    ipv4_route_table_output (table, stdout);
  }
}
