#include <stdint.h>
#include <arpa/inet.h>

// Константы протокола STUN
#define STUN_BINDING_REQUEST  0x0001
#define STUN_BINDING_RESPONSE 0x0101
#define STUN_MAGIC_COOKIE     0x2112A442
#define ATTR_XOR_MAPPED_ADDR  0x0020

struct stun_header {
    uint16_t type;
    uint16_t length;
    uint32_t magic;
    uint8_t  id[12];
};

struct stun_attr {
    uint16_t type;
    uint16_t length;
};