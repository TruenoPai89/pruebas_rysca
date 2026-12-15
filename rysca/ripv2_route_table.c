#include "ripv2_route_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>


ripv2_route_t * ripv2_route_create
( ipv4_addr_t subnet, ipv4_addr_t mask, ipv4_addr_t gw,
  uint32_t metric, long int timeout )
{
  if ((subnet == NULL) || (mask == NULL) || (gw == NULL)) {
    return NULL;
  }

  ripv2_route_t * route = (ripv2_route_t *) malloc(sizeof(struct ripv2_route));
  if (route != NULL) {
    memcpy(route->subnet_addr, subnet, IPv4_ADDR_SIZE);
    memcpy(route->subnet_mask, mask, IPv4_ADDR_SIZE);
    memcpy(route->gateway_addr, gw, IPv4_ADDR_SIZE);
    route->metric = metric;
    timerms_reset(&(route->timer), timeout);
  }

  return route;
}


void ripv2_route_free ( ripv2_route_t * route )
{
  if (route != NULL) {
    free(route);
  }
}


ripv2_route_t * ripv2_route_read ( char * filename, int linenum, char * line )
{
  ripv2_route_t * route = NULL;

  char subnet_str[256];
  char mask_str[256];
  char gw_str[256];
  uint32_t metric;
  long int timeout;

  /* Formato: "<subnet> <mask> <gw> <metric> <timeout_ms>\n" */
  int params = sscanf(line, "%s %s %s %u %ld\n",
                      subnet_str, mask_str, gw_str, &metric, &timeout);
  if (params != 5) {
    fprintf(stderr, "%s:%d: Invalid RIPv2 Route format: '%s' (%d params)\n",
            filename, linenum, line, params);
    fprintf(stderr,
            "%s:%d: Format must be: <subnet> <mask> <gw> <metric> <timeout_ms>\n",
            filename, linenum);
    return NULL;
  }

  ipv4_addr_t subnet;
  int err = ipv4_str_addr(subnet_str, subnet);
  if (err == -1) {
    fprintf(stderr, "%s:%d: Invalid <subnet> value: '%s'\n",
            filename, linenum, subnet_str);
    return NULL;
  }

  ipv4_addr_t mask;
  err = ipv4_str_addr(mask_str, mask);
  if (err == -1) {
    fprintf(stderr, "%s:%d: Invalid <mask> value: '%s'\n",
            filename, linenum, mask_str);
    return NULL;
  }

  ipv4_addr_t gateway;
  err = ipv4_str_addr(gw_str, gateway);
  if (err == -1) {
    fprintf(stderr, "%s:%d: Invalid <gw> value: '%s'\n",
            filename, linenum, gw_str);
    return NULL;
  }

  route = ripv2_route_create(subnet, mask, gateway, metric, timeout);
  if (route == NULL) {
    fprintf(stderr, "%s:%d: Error creating the new route\n",
            filename, linenum);
  }

  return route;
}


int ripv2_route_output ( ripv2_route_t * route, int header, FILE * out )
{
  int err;

  if (header == 0) {
    err = fprintf(out, "# SubnetAddr  \tSubnetMask    \tGateway       \tMetric\tTimer(ms)\n");
    if (err < 0) {
      return -1;
    }
  }

  char subnet_str[IPv4_STR_MAX_LENGTH];
  char mask_str[IPv4_STR_MAX_LENGTH];
  char gw_str[IPv4_STR_MAX_LENGTH];

  if (route != NULL) {
    ipv4_addr_str(route->subnet_addr, subnet_str);
    ipv4_addr_str(route->subnet_mask, mask_str);
    ipv4_addr_str(route->gateway_addr, gw_str);
    long int time_left = timerms_left(&(route->timer));

    err = fprintf(out, "%-15s\t%-15s\t%-15s\t%u\t%ld\n",
                  subnet_str, mask_str, gw_str, route->metric, time_left);
    if (err < 0) {
      return -1;
    }
  }

  return 0;
}


struct ripv2_route_table {
  ripv2_route_t * routes[RIPV2_ROUTE_TABLE_SIZE];
};


ripv2_route_table_t * ripv2_route_table_create()
{
  ripv2_route_table_t * table;

  table = (ripv2_route_table_t *) malloc(sizeof(struct ripv2_route_table));
  if (table != NULL) {
    int i;
    for (i = 0; i < RIPV2_ROUTE_TABLE_SIZE; i++) {
      table->routes[i] = NULL;
    }
  }

  return table;
}


int ripv2_route_table_add ( ripv2_route_table_t * table, ripv2_route_t * route )
{
  int route_index = -1;

  if (table != NULL) {
    int i;
    for (i = 0; i < RIPV2_ROUTE_TABLE_SIZE; i++) {
      if (table->routes[i] == NULL) {
        table->routes[i] = route;
        route_index = i;
        break;
      }
    }
  }

  return route_index;
}


ripv2_route_t * ripv2_route_table_remove ( ripv2_route_table_t * table, int index )
{
  ripv2_route_t * removed_route = NULL;

  if ((table != NULL) && (index >= 0) && (index < RIPV2_ROUTE_TABLE_SIZE)) {
    removed_route = table->routes[index];
    table->routes[index] = NULL;
  }

  return removed_route;
}


ripv2_route_t * ripv2_route_table_get ( ripv2_route_table_t * table, int index )
{
  ripv2_route_t * route = NULL;

  if ((table != NULL) && (index >= 0) && (index < RIPV2_ROUTE_TABLE_SIZE)) {
    route = table->routes[index];
  }

  return route;
}


int ripv2_route_table_find
( ripv2_route_table_t * table, ipv4_addr_t subnet, ipv4_addr_t mask )
{
  int route_index = -2;

  if (table != NULL) {
    route_index = -1;
    int i;
    for (i = 0; i < RIPV2_ROUTE_TABLE_SIZE; i++) {
      ripv2_route_t * route_i = table->routes[i];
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


void ripv2_route_table_free ( ripv2_route_table_t * table )
{
  if (table != NULL) {
    int i;
    for (i = 0; i < RIPV2_ROUTE_TABLE_SIZE; i++) {
      ripv2_route_t * route_i = table->routes[i];
      if (route_i != NULL) {
        table->routes[i] = NULL;
        ripv2_route_free(route_i);
      }
    }
    free(table);
  }
}


int ripv2_route_table_read ( char * filename, ripv2_route_table_t * table )
{
  int read_routes = 0;

  FILE * routes_file = fopen(filename, "r");
  if (routes_file == NULL) {
    fprintf(stderr, "Error opening input RIPv2 Routes file \"%s\": %s.\n",
            filename, strerror(errno));
    return -1;
  }

  int linenum = 0;
  char line_buf[1024];
  int err = 0;

  while ((!feof(routes_file)) && (err == 0)) {
    linenum++;

    char * line = fgets(line_buf, 1024, routes_file);
    if (line == NULL) {
      break;
    }

    if ((line_buf[0] == '\n') || (line_buf[0] == '#')) {
      err = 0;
      continue;
    }

    ripv2_route_t * new_route = ripv2_route_read(filename, linenum, line);
    if (new_route == NULL) {
      err = -1;
      break;
    }

    if (table != NULL) {
      err = ripv2_route_table_add(table, new_route);
      if (err >= 0) {
        err = 0;
        read_routes++;
      }
    }
  }

  if (err == -1) {
    read_routes = -1;
  }

  fclose(routes_file);

  return read_routes;
}


int ripv2_route_table_output ( ripv2_route_table_t * table, FILE * out )
{
  int err;
  int printed_header = 0;

  int i;
  for (i = 0; i < RIPV2_ROUTE_TABLE_SIZE; i++) {
    ripv2_route_t * route_i = ripv2_route_table_get(table, i);
    if (route_i != NULL) {
      err = ripv2_route_output(route_i, printed_header, out);
      if (err == -1) {
        return -1;
      }
      printed_header = 1;
    }
  }

  return 0;
}


void ripv2_route_table_print ( ripv2_route_table_t * table )
{
  if (table != NULL) {
    ripv2_route_table_output(table, stdout);
  }
}