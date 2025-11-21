#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "fs.h"
#include "sleeplock.h"
#include "file.h"
#include "net.h"

// xv6's static network configuration
// MAC address: 52:54:00:12:34:56
static uint8 local_mac[ETHADDR_LEN] = { 0x52, 0x54, 0x00, 0x12, 0x34, 0x56 };
// IP address: 10.0.2.15 (standard QEMU guest IP)
static uint32 local_ip = MAKE_IP_ADDR(10, 0, 2, 15);

// QEMU host's MAC address (where packets are sent)
static uint8 host_mac[ETHADDR_LEN] = { 0x52, 0x55, 0x0a, 0x00, 0x02, 0x02 };

// Global network lock for synchronization
static struct spinlock netlock;

// Maximum number of packets to queue per port (prevent memory exhaustion)
#define MAX_QUEUE 16

// Packet queue structure for storing received UDP packets
struct packet_queue {
  struct spinlock lock;        // Lock for thread-safe queue operations
  void *packets[MAX_QUEUE];    // Circular buffer of packet pointers
  int head;                   // Index of next packet to dequeue
  int tail;                   // Index of next slot to enqueue
  int count;                  // Number of packets currently in queue
};

// Port structure tracking bound ports and their packet queues
struct port {
  struct spinlock lock;       // Lock for port state changes
  int bound;                  // Whether this port is bound (1) or not (0)
  struct packet_queue queue;  // Queue for received packets on this port
};

// Global array of all possible ports (0-65535)
static struct port ports[65536];

/**
 * netinit - Initialize network subsystem
 * Sets up locks and initializes all port structures to unbound state
 */
void
netinit(void)
{
  initlock(&netlock, "netlock");

  // Initialize all possible ports to unbound state
  for (int i = 0; i < 65536; i++) {
    initlock(&ports[i].lock, "port_lock");
    ports[i].bound = 0;
  }
}

/**
 * sys_bind - Bind a port to receive UDP packets
 * @return: 0 on success, -1 on error (invalid port)
 * 
 * Prepares a port to receive UDP packets by initializing its packet queue.
 * Must be called before recv() can be used on that port.
 */
uint64
sys_bind(void)
{
  int port;
  argint(0, &port);

  // Validate port number range
  if (port < 0 || port > 65535)
    return -1;

  acquire(&ports[port].lock);
  ports[port].bound = 1;

  // Initialize the packet queue for this port
  initlock(&ports[port].queue.lock, "port_queue");
  ports[port].queue.head = 0;
  ports[port].queue.tail = 0;
  ports[port].queue.count = 0;

  release(&ports[port].lock);
  return 0;
}

/**
 * sys_unbind - Unbind a port and free associated resources
 * @return: 0 on success, -1 on error (invalid port)
 * 
 * Releases all packets in the port's queue and marks port as unbound.
 * Future packets to this port will be dropped.
 */
uint64
sys_unbind(void)
{
  int port;
  argint(0, &port);

  if (port < 0 || port > 65535)
    return -1;

  acquire(&ports[port].lock);

  if (ports[port].bound) {
    // Free all queued packets
    acquire(&ports[port].queue.lock);
    while (ports[port].queue.count > 0) {
      char *buf = ports[port].queue.packets[ports[port].queue.head];
      ports[port].queue.head = (ports[port].queue.head + 1) % MAX_QUEUE;
      ports[port].queue.count--;
      kfree(buf);
    }
    ports[port].bound = 0;
    release(&ports[port].queue.lock);
  }

  release(&ports[port].lock);
  return 0;
}

/**
 * sys_recv - Receive a UDP packet from a bound port
 * @return: number of bytes received, or -1 on error
 * 
 * Blocks until a packet arrives for the specified port, then returns
 * the packet payload along with source IP and port information.
 * Implements sleep/wakeup for efficient blocking.
 */
uint64
sys_recv(void)
{
  struct proc *p = myproc();
  int dport;
  uint64 src_addr, sport_addr, buf_addr;
  int maxlen;

  // Extract system call arguments
  argint(0, &dport);
  argaddr(1, &src_addr);
  argaddr(2, &sport_addr);
  argaddr(3, &buf_addr);
  argint(4, &maxlen);

  // Validate port is bound
  if (dport < 0 || dport > 65535 || !ports[dport].bound)
    return -1;

  acquire(&ports[dport].queue.lock);

  // Wait for packet if queue is empty (sleep/wakeup pattern)
  while (ports[dport].queue.count == 0)
    sleep(&ports[dport].queue, &ports[dport].queue.lock);

  // Dequeue the next packet
  char *packet_buf = ports[dport].queue.packets[ports[dport].queue.head];
  ports[dport].queue.head = (ports[dport].queue.head + 1) % MAX_QUEUE;
  ports[dport].queue.count--;

  release(&ports[dport].queue.lock);

  // Parse packet headers to extract information
  struct eth *eth = (struct eth *)packet_buf;
  struct ip *ip = (struct ip *)(eth + 1);      // IP header after Ethernet
  struct udp *udp = (struct udp *)(ip + 1);    // UDP header after IP

  // Convert network byte order to host byte order
  uint32 src_ip = ntohl(ip->ip_src);
  uint16 sport = ntohs(udp->sport);

  // Calculate payload location and length
  uint16 udp_len = ntohs(udp->ulen);
  int payload_len = udp_len - sizeof(struct udp);
  char *payload = (char *)(udp + 1);

  // Determine how much data to copy to user space
  int copy_len = payload_len;
  if (copy_len > maxlen)
    copy_len = maxlen;

  // Copy source IP, source port, and payload to user space
  if (copyout(p->pagetable, src_addr, (char *)&src_ip, sizeof(src_ip)) < 0 ||
      copyout(p->pagetable, sport_addr, (char *)&sport, sizeof(sport)) < 0 ||
      copyout(p->pagetable, buf_addr, payload, copy_len) < 0) {
    kfree(packet_buf);
    return -1;
  }

  // Free the packet buffer now that we're done with it
  kfree(packet_buf);
  return copy_len;
}

/**
 * in_cksum - Compute Internet checksum (RFC 1071)
 * @addr: pointer to data to checksum
 * @len: length of data in bytes
 * @return: 16-bit checksum in network byte order
 * 
 * Used to compute IP header checksum for outgoing packets.
 * This implementation is from FreeBSD's ping.c.
 */
static unsigned short
in_cksum(const unsigned char *addr, int len)
{
  int nleft = len;
  const unsigned short *w = (const unsigned short *)addr;
  unsigned int sum = 0;
  unsigned short answer = 0;

  // Sum 16-bit words
  while (nleft > 1) {
    sum += *w++;
    nleft -= 2;
  }

  // Handle odd-length case (last byte)
  if (nleft == 1) {
    *(unsigned char *)(&answer) = *(const unsigned char *)w;
    sum += answer;
  }

  // Add carry bits
  sum = (sum & 0xffff) + (sum >> 16);
  sum += (sum >> 16);
  answer = ~sum;  // One's complement

  return answer;
}

/**
 * sys_send - Send a UDP packet
 * @return: 0 on success, -1 on error
 * 
 * Constructs a complete Ethernet/IP/UDP packet and transmits it
 * via the E1000 network driver.
 */
uint64
sys_send(void)
{
  struct proc *p = myproc();
  int sport, dst, dport, len;
  uint64 bufaddr;

  // Extract system call arguments
  argint(0, &sport);
  argint(1, &dst);
  argint(2, &dport);
  argaddr(3, &bufaddr);
  argint(4, &len);

  // Calculate total packet size and validate
  int total = len + sizeof(struct eth) + sizeof(struct ip) + sizeof(struct udp);
  if (total > PGSIZE)
    return -1;

  // Allocate buffer for the complete packet
  char *buf = kalloc();
  if (!buf)
    return -1;

  memset(buf, 0, PGSIZE);

  // Build Ethernet header
  struct eth *eth = (struct eth *)buf;
  memmove(eth->dhost, host_mac, ETHADDR_LEN);  // Destination: QEMU host
  memmove(eth->shost, local_mac, ETHADDR_LEN); // Source: xv6's MAC
  eth->type = htons(ETHTYPE_IP);               // Ethertype: IP

  // Build IP header (after Ethernet header)
  struct ip *ip = (struct ip *)(eth + 1);
  ip->ip_vhl = 0x45;                           // IPv4, 5*4=20 byte header
  ip->ip_tos = 0;                              // Type of service
  ip->ip_len = htons(sizeof(struct ip) + sizeof(struct udp) + len);
  ip->ip_id = 0;                               // Identification
  ip->ip_off = 0;                              // Fragment offset
  ip->ip_ttl = 100;                            // Time to live
  ip->ip_p = IPPROTO_UDP;                      // Protocol: UDP
  ip->ip_src = htonl(local_ip);                // Source IP: xv6
  ip->ip_dst = htonl(dst);                     // Destination IP: argument
  ip->ip_sum = in_cksum((unsigned char *)ip, sizeof(*ip)); // Header checksum

  // Build UDP header (after IP header)
  struct udp *udp = (struct udp *)(ip + 1);
  udp->sport = htons(sport);                   // Source port
  udp->dport = htons(dport);                   // Destination port  
  udp->ulen = htons(len + sizeof(struct udp)); // UDP length

  // Copy payload from user space (after UDP header)
  char *payload = (char *)(udp + 1);
  if (copyin(p->pagetable, payload, bufaddr, len) < 0) {
    kfree(buf);
    return -1;
  }

  // Transmit the complete packet
  e1000_transmit(buf, total);
  return 0;
}

/**
 * ip_rx - Process incoming IP packets
 * @buf: packet buffer containing Ethernet + IP headers
 * @len: total length of the packet
 * 
 * Handles UDP packets by queuing them for the appropriate bound port.
 * Drops non-UDP packets and packets for unbound ports.
 */
void
ip_rx(char *buf, int len)
{
  static int seen_ip = 0;
  if (seen_ip == 0) {
    printf("ip_rx: received an IP packet\n");
    seen_ip = 1;
  }

  struct eth *eth = (struct eth *)buf;
  struct ip *ip = (struct ip *)(eth + 1);

  // Validate IP header length (must be 20 bytes for basic IPv4)
  if ((ip->ip_vhl & 0x0F) != 5) {
    kfree(buf);
    return;
  }

  // Only process UDP packets (protocol 17)
  if (ip->ip_p != IPPROTO_UDP) {
    kfree(buf);
    return;
  }

  // Extract destination port from UDP header
  struct udp *udp = (struct udp *)(ip + 1);
  uint16 dport = ntohs(udp->dport);

  // Check if port is bound
  if (!ports[dport].bound) {
    kfree(buf);
    return;
  }

  acquire(&ports[dport].queue.lock);

  // Drop packet if queue is full (flow control)
  if (ports[dport].queue.count >= MAX_QUEUE) {
    release(&ports[dport].queue.lock);
    kfree(buf);
    return;
  }

  // Allocate new buffer and copy packet (keep original for E1000 ring)
  char *newbuf = kalloc();
  if (!newbuf) {
    release(&ports[dport].queue.lock);
    kfree(buf);
    return;
  }

  memmove(newbuf, buf, len);
  
  // Enqueue the packet
  ports[dport].queue.packets[ports[dport].queue.tail] = newbuf;
  ports[dport].queue.tail = (ports[dport].queue.tail + 1) % MAX_QUEUE;
  ports[dport].queue.count++;

  // Wake up any process waiting in recv()
  wakeup(&ports[dport].queue);
  release(&ports[dport].queue.lock);

  // Free original buffer (we've copied it to our queue)
  kfree(buf);
}

/**
 * arp_rx - Process ARP requests and send replies
 * @inbuf: incoming ARP packet buffer
 * 
 * Handles ARP requests by sending ARP replies with xv6's MAC address.
 * This allows QEMU to learn xv6's MAC address for IP communication.
 */
void
arp_rx(char *inbuf)
{
  static int seen_arp = 0;
  if (seen_arp == 0) {
    printf("arp_rx: received an ARP packet\n");
    seen_arp = 1;
  }

  struct eth *ineth = (struct eth *)inbuf;
  struct arp *inarp = (struct arp *)(ineth + 1);

  // Allocate buffer for ARP reply
  char *buf = kalloc();
  if (!buf)
    panic("send_arp_reply");

  // Build Ethernet header for reply
  struct eth *eth = (struct eth *)buf;
  memmove(eth->dhost, ineth->shost, ETHADDR_LEN); // Reply to requester
  memmove(eth->shost, local_mac, ETHADDR_LEN);    // Our MAC address
  eth->type = htons(ETHTYPE_ARP);                 // Ethertype: ARP

  // Build ARP reply
  struct arp *arp = (struct arp *)(eth + 1);
  arp->hrd = htons(ARP_HRD_ETHER);               // Hardware type: Ethernet
  arp->pro = htons(ETHTYPE_IP);                  // Protocol type: IP
  arp->hln = ETHADDR_LEN;                        // Hardware address length
  arp->pln = sizeof(uint32);                     // Protocol address length
  arp->op = htons(ARP_OP_REPLY);                 // Operation: Reply

  // Fill in ARP payload
  memmove(arp->sha, local_mac, ETHADDR_LEN);     // Our MAC
  arp->sip = htonl(local_ip);                    // Our IP
  memmove(arp->tha, ineth->shost, ETHADDR_LEN);  // Requester's MAC
  arp->tip = inarp->sip;                         // Requester's IP

  // Send ARP reply
  e1000_transmit(buf, sizeof(*eth) + sizeof(*arp));
  kfree(inbuf);
}

/**
 * net_rx - Main network packet dispatcher
 * @buf: received packet buffer
 * @len: packet length
 * 
 * Examines Ethernet header and dispatches to appropriate protocol handler
 * (ARP or IP). Drops packets with unknown protocol types.
 */
void
net_rx(char *buf, int len)
{
  struct eth *eth = (struct eth *)buf;

  // Dispatch to ARP handler for ARP packets
  if (len >= sizeof(struct eth) + sizeof(struct arp) &&
      ntohs(eth->type) == ETHTYPE_ARP)
    arp_rx(buf);
  // Dispatch to IP handler for IP packets  
  else if (len >= sizeof(struct eth) + sizeof(struct ip) &&
           ntohs(eth->type) == ETHTYPE_IP)
    ip_rx(buf, len);
  // Drop unknown packet types
  else
    kfree(buf);
}
