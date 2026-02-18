#include <esocks/abs_layer.h>
#include <ebinds/udp_binds.h>
#include <netinet/in.h>
#include <stdio.h>

#ifndef EP2P_NAT_STUN

typedef struct {
    esock_abs abs;
    esock_ev_system *evsys;
} ep2p_stun_server;

int ep2p_stun_init(
    ep2p_stun_server *stun,
    esock_ev_system  *evsys,
    eaddr_t           bind_addr
){
    const esock_vtable UDP_OPT = {
        .create    = udp_create,
        .s_bind    = udp_bind,
        .s_newcli  = udp_newcli,
        .s_recv    = udp_srecv,
        .s_send    = udp_ssend,
        .c_connect = udp_connect,
        .c_recv    = udp_crecv,
        .c_send    = udp_csend
    };

    esock_abs_init(&stun->abs, evsys, ESOCK_SERVER);
    esock_abs_set_opts(&stun->abs, UDP_OPT, bind_addr);
    stun->evsys = evsys;

    return esock_abs_bind(&stun->abs);
}

void ep2p_stun_end(
    ep2p_stun_server *stun
){
    esock_abs_end(&stun->abs);
}

void ep2p_stun_run(
    ep2p_stun_server *stun,
    void (*conn_callback)(eaddr_t connected_ip)
){
    esock_abs_run(&stun->abs);

    while (atomic_load(&stun->abs.is_running)){
        esock_wait_events(stun->evsys, -1);
        
        for (size_t n = 0; n < stun->evsys->events_n; n++){
            esock_ev ev = stun->evsys->events[n];
            esock_abs_pdest *dest = ev.data_ptr;
            eaddr_t addr = eaddr_nfd2str(dest->nfd);
            
            switch (ev.type) {
                case EV_CONNECT:{
                    if (addr.t != EADDR_IPV4) continue;

                    char out[INET_ADDRSTRLEN + 7] = {0};
                    snprintf(out, INET_ADDRSTRLEN + 7, "%s:%u", addr.ip.v4.ip, addr.ip.v4.port);

                    mfd_write(dest->tx_fd, out, INET_ADDRSTRLEN + 7);
                    conn_callback(addr);
                    esock_abs_reqdisconn(&stun->abs, dest->nfd.rfd);
                } break;
                default: break;
            }

            free(dest);
        }
        esock_ev_clear(stun->evsys);
    }
}

#endif
#define EP2P_NAT_STUN