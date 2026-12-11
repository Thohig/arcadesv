/* The relay on the internet, built into every version so that nobody types an address. Its
   number is given when building (CMakeLists.txt: MSNT_RELAY_IP), never written here; "" when
   there is none, and then only the home relay and AppleTalk are offered. */
#ifndef MSNT_RELAY_ADDR_H
#define MSNT_RELAY_ADDR_H

#ifndef MSNT_RELAY_IP
#define MSNT_RELAY_IP ""
#endif
#define MSNT_RELAY_TCP_PORT 8661

#endif
