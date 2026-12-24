#ifndef __SSDK_APP_COMMAND_H__
#define __SSDK_APP_COMMAND_H__

#define AT_TMPSTR_LEN		110 //86
#define CMD_TMPSTR_LEN	26

extern char g_u8CmdData[AT_TMPSTR_LEN];
extern unsigned int gAtTmpLen;

char *trans_strtok(char *tmpstr, char *pattern);

void handle_app(char *tmpstr);
void util_handle_crlf(void);

void resp_current_app_mode(char *cmd);
void atcmd_resp_cmd1(const char *uartTXstr);

void pass_command_to_usart_pins_(char *str);
void util_pass_command(char *str);

void keyin_to_usart_pins_(char *data, int len);
void pass_to_usart_pins_(char *data, int len);

void handle_npat_version(char *tmpstr);

void npat_process_command_string(void);
void u2_process_command_or_pass_pins_(void);

void npat_cmdProcess(void);
void u2_cmdProcess_or_pass_pins_(void);

void new_setup_app_keyin_command_prompt(void);

void start_set_app_keyin_command_prompt(const char *stringprompt);
const char *start_if_app_keyin_command_prompt(void);
void start_eventual_app_keyin_command_prompt(char *head, int ms);
uint8_t iS_app_keyin_command(void);
uint8_t u2_is_app(void);
uint8_t L2_is_keyin(void);

extern uint8_t periodic_send_started;
extern uint8_t auto_send_started;

extern uint8_t util_start;
extern uint8_t keyin_mode;
extern uint8_t dscnnt_start;

void atcmd_request_reset(void);
void atcmd_handle_deferred_reset(void);

#endif //__SSDK_APP_COMMAND_H__
