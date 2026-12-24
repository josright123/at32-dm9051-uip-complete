//.\BoardApplications\DM9051_uip_app\Eth_app\debug_app

#include  <stdio.h>
#include "uip.h"

#define udp_print printf //self declaration!!

void debug_appcall(char *dbgHead)
{
 //struct httpd_state *s = (struct httpd_state *)&(uip_conn->appstate);
 //int i;

	 //[more for printing.]
	 if (uip_aborted()) {
		 udp_print("%s, ", dbgHead); //[headstr]
		 udp_print("[TCP.Client wanta abort 5002]b. uip_flags %02x\r\n", uip_flags); //[more for conns list.]//_tcp_conn_list("uip-aborted found", 3);
	 }
	
	 if(uip_closed() || uip_aborted() || uip_timedout()) {
		 udp_print("%s, ", dbgHead); //[headstr]
		 if (uip_poll()){
			 udp_print(";_dbg;found;uip-poll;");
		 } else {
			 udp_print(";_dbg;found;directly;");
		 }
		 if (uip_timedout()) udp_print(";uip-timedout");
		 if (uip_aborted()) udp_print(";uip-aborted");
		 if (uip_closed()) udp_print(";uip-closed");
		 udp_print("\r\n");
	 }
 
 if(uip_connected()) {
	//udp_print("%s, ", dbgHead); //[headstr]

	//uip_send("Hello",5);  
	//udp_print("NOT as uip_send(\"Hello\",5)\r\n");
	 
	//if (uip_newdata())
	//	udp_print("Unused before connected uip_len = %d\r\n",uip_len);
	return;
 }
 
 if(uip_newdata()) {
	//udp_print("%s, ", dbgHead); //[headstr]

	//udp_print("%s\r\n", uip_appdata);
    //uip_send(uip_appdata,uip_len);
	 
	//uip_send("Hello",5);  
		
  
 } /*else if(s != NULL) {
	//udp_print("%s, ", dbgHead); //[headstr]
    if(uip_poll()) {
      ++s->timer;
      if(s->timer >= 20) {
         uip_abort();	
      }
    } else {
      s->timer = 0;
    }
   } else {
	//udp_print("%s, ", dbgHead); //[headstr]
    uip_abort();
  }*/
  
}

void debug_appcall_after(char *dbgHead)
{
	char compose[50];
	if(uip_connected()){
		sprintf(compose, "%s%s", dbgHead, ",since Connected");
		tcp_conn_list(compose, 3); //e.g. compose lstrcat "Connected"
	}
 if(uip_closed() || uip_aborted() || uip_timedout()) {
	 //if (uip_poll()){
		// udp_print(";uip-poll;");
	 //} else {
		// udp_print(";directly;");
	 //}
	 //if (uip_timedout()) udp_print(";uip-timedout");
	 //if (uip_aborted()) udp_print(";uip-aborted");
	 //if (uip_closed()) udp_print(";uip-closed");
	 //udp_print("\r\n");

	 //[more for printing.]
	 if (uip_aborted())
		 udp_print("[TCP.Client wanta abort 5002]a. uip_flags %02x\r\n", uip_flags); //[more for conns list.] //_tcp_conn_list("uip-aborted found", 3);
 }
}
