#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <stdint.h>

#ifndef EP2P_PWNAT_FICTIP
#define EP2P_PWNAT_FICTIP "1.2.3.4"
#endif

#ifndef EP2P_PWNAT

typedef unsigned char u_char;

unsigned short ep2p_chsum(unsigned short *ptr, int nbytes) {
    long sum;
    unsigned short oddbyte;
    short answer;

    sum = 0;
    while (nbytes > 1) {
        sum += *ptr++;
        nbytes -= 2;
    }
    if (nbytes == 1) {
        oddbyte = 0;
        *((u_char *)&oddbyte) = *(u_char *)ptr;
        sum += oddbyte;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);
    answer = (short)~sum;
    return answer;
}

#endif
#define EP2P_PWNAT