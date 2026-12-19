#ifndef __DN9051_DIAG_N_H__
#define __DN9051_DIAG_N_H__

/* dump_data.c */
void dm_eth_input_hexdump(const void *buf, size_t len);

/* dm9051_diag_n.h */
uint32_t dm9006_asked_current_duration(void);
void dm9006_tell_current_duration(void);

uint16_t dm9006_capture_matched_count(void);
void dm_reserve_input_head_and_time(uint8_t *headdata);
int dm9006_capture_matches(const uint8_t *p, uint16_t n, uint16_t wire_len);
void dm_reserve_input_hexdump(uint8_t *buff, uint16_t rx_len);

//.
int dm9006_capture_poll(uint32_t now);

#endif //__DN9051_DIAG_N_H__
