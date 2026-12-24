/**
  **************************************************************************
  * @file     net_port_uip_runtime.c
  * @version  v1.0
  * @date     2026-09-10
  * @brief    uIP runtime I/O and timer loop split from netconf_uip.c
  **************************************************************************
  */
#include "board_def.h"
#include "developer_conf.h"
#include "net_port_uip_boundary.h"
#include "uip.h"
#include "uip_arp.h"
#include "uip_keepalive.h"
#include "dm9051_config.h"
#include "dm9051.h"
#include "trans_level.h"
#include "trans_level2.h"
#include "dm9051_diag_o.h"

//#define EXTRA_RX_TASK_INPUT	1

#define EthBuff_rx  &uip_buf[0]
#define EthBuff_tx  &uip_buf[0]
#define BUF ((struct uip_eth_hdr *)&uip_buf[0])

#define NET_INPUT_BREAK(expression, handler) do { if ((expression)) { \
  handler;}} while(0)

//static 
struct timer periodic_timer, arp_timer, keepalive_timer;

void tapdev_init(void)
{
	timer_set(&periodic_timer, CLOCK_SECOND / 2);
	timer_set(&arp_timer, CLOCK_SECOND * 10);
	timer_set(&keepalive_timer, CLOCK_SECOND);	//1sec
	uip_init();
	EthernetInit_Start(0, SLIENCE_IPCONFIG); //more over than uip-init(), very init
	uip_arp_init();
	keepalive_init(); //Clear keepalive table
}

//static u16_t low_level_input(void)
//{
//	//uint8_t *buffer = EthBuff_rx;
//	//=return rx_manager_dispatch_w(buffer);
//	//=return dm9051_rx(buffer);
//	//=return dm9051_rx(EthBuff_rx);
//	return dm9051_rx(&uip_buf[0]);
//}

static err_t low_level_output(void)
{
	uint8_t *buffer = EthBuff_tx;
	uint16_t len = uip_len;
////udp_print("tx %u\r\n", uip_len);
//atm_print("tx %u\r\n", uip_len);
//dm_eth_output_hexdump(buffer, uip_len);
	dm9051_tx(buffer, len);
	return ERR_OK;
}

static int netdev_send_pending_packet(void)
{
	if (uip_len <= 0)
		return 0;

	uip_arp_out();
	ethernetif_output();
	return 1;
}

void tapdev_send(void)
{
	low_level_output();
}

//u16_t ethernetif_input(void)
//{
//	return low_level_input();
//}

err_t ethernetif_output(void)
{
	return low_level_output();
}

#if 1
uint16_t netdev_rx(void) //simu
{
	uint16_t read_len;

//	if (!flag)
//		return 0;
	
	//do {
		read_len = dm9051_rx(&uip_buf[0]); //_dm9051_cspi_rx_ready() insided
		if (read_len > 0)
		{
//atm_print(".");
dm_eth_input_hexdump(uip_buf, read_len);

			uip_len = read_len;
			if (BUF->type == htons(UIP_ETHTYPE_IP)) {
				uip_arp_ipin();
	#if 1
				/* keepalive 活動偵測：必須在 uip_input() 之前（uip_buf 尚未被
				 * 回覆封包覆寫），對端純 ACK（keepalive 回覆）只有這裡看得到。 */
				uip_keepalive_rx_hook();
	#endif
				uip_input();

				if (uip_len > 0) {
					netdev_send_pending_packet();
				}
			} else if (BUF->type == htons(UIP_ETHTYPE_ARP)) {
				uip_arp_arpin();
				if (uip_len > 0) {
					ethernetif_output();
				}
			}
	//		nRx++;
		}
		return read_len;
	//	if (read_len == 0)
	//		break;
	//} while(nRx < MAX_RX_PACKETS_PER_LOOP);
}
#endif

//		static uint32_t histc_max_rx_pkts_count = 0;
		/* 10s 窗口封包數 */
		static uint32_t win_total_packets = 0;
		static uint32_t win_nRx_by_irq = 0;

		static uint32_t application_total_packets = 0UL;

//void ndev_processrx_task(void)
//{
//	int nRx = 0;

//	dm9051_interrupt_continue = 0;
//	while (nRx < MAX_RX_PACKETS_PER_LOOP && _netdev_rx()) //_dm9051_cspi_rx_ready() insided
//		nRx++;

//	if (nRx == MAX_RX_PACKETS_PER_LOOP && _dm9051_cspi_rx_ready()) { //_dm9051_cspi_rx_ready() if also true // if we broke due to max loop
//		dm9051_interrupt_continue = 1;
//		histc_max_rx_pkts_count++;
//	} else
//		dm9051_interrupt_reset();
//	
//	histc_std_nRx += nRx; //nRx_rx_task += nRx;
//	nRx_rx_task++;
//	atm_print("processrx_task.called [max_rx_count/ std_rx/by_rxb/by_rx_ptrs] %u, %u %u %u (called nRx %d)\r\n", 
//		histc_max_rx_pkts_count, histc_std_nRx, histc_by_rxb, histc_by_ptrs_nequ, nRx);
//	
//	if (dm9051_interrupt_continue || (!(histc_by_ptrs_nequ % 100) && (histc_by_ptrs_nequ != histc_by_ptrs_nequ_save)) ) {
//		atm_print("processrx_task [max_rx_count/ std_rx/by_rxb/by_rx_ptrs] %u, %u %u %u, n %d / extra-n %d\r\n",
//			histc_max_rx_pkts_count, histc_std_nRx, histc_by_rxb, histc_by_ptrs_nequ,
//			nRx_rx_task, nPass_extra_rx_task);
//		histc_by_ptrs_nequ_save = histc_by_ptrs_nequ;
//	}
//}

//void netdev_process_rx_new_000(void)
//{
//	int flag = dm9051_interrupt_continue ? 1 : dm9051_interrupt_get();

//	if (flag) {
//		ndev_processrx_task();
//		return;
//	}

//#if _EXTRA_RX_TASK_INPUT
//	_ndev_process_rx_extra_task();
//	return;
//#endif
//}

//#if 1
struct timer rxlog_tm;
#define RXLOG_INTERVAL_TICKS	(CLOCK_SECOND * 10)

void rx_log_start(void)
{
	timer_set(&rxlog_tm, RXLOG_INTERVAL_TICKS);
}
//#endif

#if !defined(DMPLUG_SIMULATE_POLL) && defined(DMPLUG_INT)
//#if !defined(DMPLUG_SIMULATE_POLL) && defined(DMPLUG_INT)
//#endif

//int netdev_interrupt_get(void)
//{
//	if (dm9051_interrupt_get()) {
//		//.nRx_rx_task++;
//		return 1;
//	}
//	return 0;
//}

void netdev_process_rx_new(void)
{
	int by_irq;
	
	by_irq = dm9051_interrupt_get(); //netdev_interrupt_get();
	
	netdev_interrupt(by_irq);
}
#endif

#if 1
int rx_drain_loop(void) //simu
{
	int nRx = 0;
	while (netdev_rx()) //_dm9051_cspi_rx_ready() insided
		nRx++;

	return nRx;
}
#endif

void rx_log(int nRx)
{
	(void) nRx;
#if 1
	//[INT enter log]
//	if (has_rxb50) {
//		has_rxb50 = 0;
//		atm_print("rx_std_task.called [.] (called nRx %d)\r\n", nRx);
//	} else 
//	if (nRx >= 2) {
//		atm_print("rx_std_task.called [max_rx_count/ std_rx/by_rxb/by_rx_ptrs] %u, %u %u %u (called nRx %d)\r\n",
//			histc_max_rx_pkts_count, histc_std_nRx, histc_by_rxb, histc_by_ptrs_nequ, nRx);
//	}

	#if 1
	do {
		if (timer_expired(&rxlog_tm)) {
			clock_time_t elapsed = timer_get_current_exhaust(&rxlog_tm);
			timer_reset(&rxlog_tm);
#if RX_MACHINE_MSG
			application_total_packets += win_total_packets;
			if (win_total_packets == win_nRx_by_irq)
				atm_print("[10s-timer %ldms]: nRx_total %u irq %u drain %u / NetTotal %lu\r\n",
					(long)elapsed,
					win_total_packets, win_nRx_by_irq,
					win_total_packets - win_nRx_by_irq, application_total_packets);
			else
				atm_print("[10s-timer %ldms]: nRx_total %u irq %u etc. %u / NetTotal %lu\r\n",
					(long)elapsed,
					win_total_packets, win_nRx_by_irq,
					win_total_packets - win_nRx_by_irq, application_total_packets);
#endif
			win_nRx_by_irq = 0;
			win_total_packets = 0;
		}
	} while(0);
	#endif
#endif
}


#define EXTRA_RX_TASK_INPUT_CORE	1

#if 0
	static uint8_t has_wier = 0;
	static uint8_t has_diff_rxptr = 0;
#endif

//static void atm_print_known(const char *format, ...)
//{
//}

#if 1 //#if _EXTRA_RX_TASK_INPUT
int rx_monitor_drain(void)
{
#if EXTRA_RX_TASK_INPUT_CORE
	#if 1
	#if 1
	if (dm9051_rx_rdy_reg()) {
		return 1;
	}
	#endif
	#if 0
	uint16_t isrs = 0x80;
	uint16_t imrs;
	if (hw_env_rx_ready()) {
		return 1;
	}

	if (hw_env_diff_rxptr()) {
		has_diff_rxptr = 1;
		return 1;
	}
	
	if (hw_env_isr_rt(&isrs)) {
		return 1;
	}

	if (has_wier == 0 && ((isrs != 0x80) && !(isrs & 0x01))) {
		has_wier = 1;
		atm_print_known("rx_extra_task [wier...] isrs %02x imrs %02x ...\r\n", isrs, imrs);
	}
	#endif
	#endif
#endif //EXTRA_RX_TASK_INPUT_CORE
	return 0;
}
#endif //_EXTRA_RX_TASK_INPUT

#if defined(DMPLUG_SIMULATE_POLL) || !defined(DMPLUG_INT)
int dm9051_interrupt_get_poll_simu(void) .................. mnvkjnkwr.........
{
  //if (1)
  //if (hal_interrupt_event_take(_run_inf->_ext_line))
  if (rx_monitor_drain()) {
	dm9051_interrupt_mask();
	return 1;
  }
  return 0;
}
#endif

//	* {
//	* same effect to : _dm9051_interrupt_reset();
//	* return 1;
//	* }
static uint8_t monitor_interrupt_reset(void)
{
	//[to do dm9051_isr_enab() from disable]
#if 1
#if 0
	uint16_t isrs;

	if (has_wier) {
		
	  dm9051_cspi_enable_irq(&isrs);
	  //=dm9051_isr_enab();
	  //uint16_t isrs = hal_bus_read_register(DM9051_ISR);
	  //hal_write_register(DM9051_ISR, (uint8_t)isrs);
	  //dm9051_imr_enab(); // dm9051_cspi_set_imr()
		
	  atm_print_known("rx_std_task [treat wier...] wr isrs %02x, wr imrs %02x ...\r\n", isrs, IMR_INT_DEFAULT);
		//if (has_wier) {
		has_wier = 0;
		has_diff_rxptr = 0;
		//}
		return 1;
	} else if (has_diff_rxptr) {
		
	  dm9051_cspi_enable_irq(&isrs);
	  //=dm9051_isr_enab();
	  //uint16_t isrs = hal_bus_read_register(DM9051_ISR);
	  //hal_write_register(DM9051_ISR, (uint8_t)isrs);
	  //dm9051_imr_enab(); // dm9051_cspi_set_imr()
		
	  atm_print_known("rx_std_task [treat diff_rxptr...] wr isrs %02x, wr imrs %02x ...\r\n", isrs, IMR_INT_DEFAULT);
	  has_diff_rxptr = 0;
	  return 1;
	}
#endif
#endif
	return 0;
}

void dm9051_interrupt_reset_poll_simu(void)
{
  if (!monitor_interrupt_reset()) //=such as a particular _dm9051_interrupt_reset.
	dm9051_interrupt_reset();
}

static int netdev_rx_monitor_drain(void)
{
#if !defined(DMPLUG_SIMULATE_POLL) && defined(DMPLUG_INT)
	return rx_monitor_drain();
#else
	return 0;
#endif
}

//static 
void rx_log_acc(int by_irq, int nRx)
{
	win_total_packets += (uint32_t)nRx;

	if (by_irq)
		win_nRx_by_irq += (uint32_t)nRx;
}

static void netdev_rx_restore_interrupt(void)
{
#if EARLY_CLEAR_ISR_MODEL == 1
	hal_interrupt_enable();
#else
	dm9051_interrupt_reset_poll_simu();
#endif
}

/* Interrupt Accessing */
#if defined(DMPLUG_SIMULATE_POLL) || !defined(DMPLUG_INT)
void netdev_process_rx_poll_simu(void) ............................. dmv lmvs............
{
	int by_irq = dm9051_interrupt_get_poll_simu();
	if (!by_irq)
		return;

	netdev_interrupt(by_irq); ............................. dmv lmvs............
}
#endif

void netdev_interrupt(int by_irq)
{
	int by_monitor_drain = 0;
	int nRx;

	if (!by_irq)
		by_monitor_drain = netdev_rx_monitor_drain();
	if (!by_irq && !by_monitor_drain) {
		/* not entered; count as other (for visibility) */
		//.win_enter_other++;
		return;
	}

#if EARLY_CLEAR_ISR_MODEL == 1
	//.Enable chip to allow NEXT int, here!
	dm9051_interrupt_reset_poll_simu(); //..H,HJ,H...............
#endif
	
	nRx = rx_drain_loop(); //simu

	rx_log_acc(by_irq, nRx);

	if (dm9051_tier1_reset()) {
		atm_print("rx_drain_loop got tier1 reset!\r\n");
		return;
	}

	netdev_rx_restore_interrupt();

	rx_log(nRx);
	return;
}

#if 1
uint16_t netdev_process_rx(void) //main
{
	uip_len = dm9051_rx(&uip_buf[0]); //low_level_input();
	NET_INPUT_BREAK(uip_len == 0, return 0);

dm_eth_input_hexdump(uip_buf, uip_len);

	if (uip_len > 0)
	{
		if (BUF->type == htons(UIP_ETHTYPE_IP)) {
			uip_arp_ipin();
#if 1
			/* keepalive 活動偵測：必須在 uip_input() 之前（uip_buf 尚未被
			 * 回覆封包覆寫），對端純 ACK（keepalive 回覆）只有這裡看得到。 */
			uip_keepalive_rx_hook();
#endif
			uip_input();

			if (uip_len > 0) {
				netdev_send_pending_packet();
			}
		} else if (BUF->type == htons(UIP_ETHTYPE_ARP)) {
			uip_arp_arpin();
			if (uip_len > 0) {
				ethernetif_output();
			}
		}
	}
	return uip_len;
}
#endif

static int do_uip_periodic(void)
{
	int i, sending = 0;

	for (i = 0; i < UIP_CONNS; ++i) {
		uip_periodic(i);
		if (uip_len > 0) {
#if 0
			_atm_print("To send certain packet!!\r\n"); UIP_SYN_SENT to check ...!
#endif		
			netdev_send_pending_packet();
			sending = 1;
		}
	}

#if UIP_UDP
	for (i = 0; i < UIP_UDP_CONNS; ++i) {
		uip_udp_periodic(i);
		if (uip_len > 0) {
			netdev_send_pending_packet();
			sending = 1;
		}
	}
#endif
	return sending;
}

void netdev_process_timers(void)
{
	if (timer_expired(&periodic_timer)
	  /*|| ((atcmd_flag & _ATCMD_FLAG_TRANS_DATA) && on_trans_out_mode())*/
	  /* already handled in main-loop, which is by 'netdev_flush_tx_app()' */) {
		int sending;
		timer_reset(&periodic_timer);

		sending = do_uip_periodic();

		if (timer_expired(&arp_timer)) {
			timer_reset(&arp_timer);
			uip_arp_timer();
		}

		if (sending) /* exit as sending has happened. */
			return;
	}
}

void netdev_flush_tx_app(void)
{
	timer_reset(&periodic_timer);
	do_uip_periodic();
}

//int netdev_rx_ready(void) //already in _dm9051_rx
//{
//	if (dm9051_interrupt_get()) {
//		static int intgetc = 0;
//		if (intgetc < 3) {
//			intgetc++;
//			BSP_IRQ_INDICATE();
//		}
//		return 1;
//	}
//	#if 1
//	/* extra rx task */
//	netdev_process_rx(); //insuerence safty
//	#endif
//	return 0;
//}

//void netdev_rx_complete(int nRxctl, int nRx)
//{
//	dm9051_interrupt_reset(); //dm9051_interrupt_reset_info("uip", nRx);
//}
