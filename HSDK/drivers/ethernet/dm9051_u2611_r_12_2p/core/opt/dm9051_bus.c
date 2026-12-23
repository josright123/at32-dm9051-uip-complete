#include <stdarg.h>
#include <stdlib.h>
#include "dm9051_internal.h"
#include "dm9051.h"
#include "dm9051_phc.h"
//#include "main_control.h"
//#include "trans_level.h"
//#include "dm9051_diag_n.h"

void dm9051_cspi_write_regs(uint8_t reg, const uint8_t *buf, uint16_t len)
{
  uint16_t i;

  for (i = 0; i < len; i++, reg++)
  {
    hal_write_register(reg, buf[i]);
  }
}

void dm9051_cspi_read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
  uint16_t i;

  for (i = 0; i < len; i++, reg++)
  {
    buf[i] = hal_read_register(reg);
  }
}

uint16_t dm9051_cspi_get_chipid(void)
{
  uint8_t buff[2];

  dm9051_cspi_read_regs(DM9051_PIDL, buff, 2);
  return buff[0] | buff[1] << 8;
}

uint16_t dm9051_cspi_get_status(void)
{
  uint8_t buff[2];

  dm9051_cspi_read_regs(DM9051_NCR, buff, 2);
  return buff[0] | buff[1] << 8;
}

uint16_t dm9051_cspi_get_rwpa(void) // wt
{
  return (uint16_t)hal_read_register(DM9051_RWPAL) |     /* 0x24 */
         (uint16_t)hal_read_register(DM9051_RWPAH) << 8; /* 0x25 */
}

uint16_t dm9051_cspi_get_mrrl(void) // rd
{
  return (uint16_t)hal_read_register(DM9051_MRRL) |     /* 0x74 */
         (uint16_t)hal_read_register(DM9051_MRRH) << 8; /* 0x75 */
}

void dm9051_cspi_get_par(uint8_t *adr)
{
  dm9051_cspi_read_regs(DM9051_PAR, adr, 6);
}

void dm9051_cspi_set_par(const uint8_t *adr)
{
  dm9051_cspi_write_regs(DM9051_PAR, adr, 6);
}

uint16_t dm9051_cspi_phy_read(uint16_t uReg)
{ //HAL_phy_read
  int w = 0;
  uint16_t uData;

  hal_write_register(DM9051_EPAR, DM9051_PHY | uReg);
  hal_write_register(DM9051_EPCR, 0xc);
  hal_sw_delay_us(1);

  while (hal_read_register(DM9051_EPCR) & 0x1)
  {
    hal_sw_delay_us(1);
    if (++w >= 500)
      break; // Timeout
  }

  hal_write_register(DM9051_EPCR, 0x0);
  uData = (hal_read_register(DM9051_EPDRH) << 8) | hal_read_register(DM9051_EPDRL);
  return uData;
}

void dm9051_cspi_phy_write(uint16_t reg, uint16_t value)
{
  int w = 0;

  hal_write_register(DM9051_EPAR, DM9051_PHY | reg);
  hal_write_register(DM9051_EPDRL, (value & 0xff));
  hal_write_register(DM9051_EPDRH, ((value >> 8) & 0xff));
  hal_write_register(DM9051_EPCR, 0xa);
  hal_sw_delay_us(1);

  while (hal_read_register(DM9051_EPCR) & 0x1)
  {
    hal_sw_delay_us(1);
    if (++w >= 500)
      break; // Timeout
  }

  hal_write_register(DM9051_EPCR, 0x0);
}

void dm9051_read_rx_pointers(uint16_t *rwpa_wt, uint16_t *mdra_rd)
{
  *rwpa_wt = dm9051_cspi_get_rwpa();
  *mdra_rd = dm9051_cspi_get_mrrl();
}

void dm9051_phy_write(uint16_t reg, uint16_t value)
{
	dm9051_cspi_phy_write(reg, value);
}

void dm9051_read_regs_info(uint8_t *stat)
{
  uint16_t cs;
  uint32_t pbm;

  pbm = dm9051_cspi_phy_read(PHY_STATUS_REG);
  pbm |= dm9051_cspi_get_chipid() << 16;
  cs = dm9051_cspi_get_status();

  stat[0] = cs & 0xff;
  stat[1] = (cs >> 8) & 0xff;
  stat[2] = (pbm >> 24) & 0xff;
  stat[3] = (pbm >> 16) & 0xff;
  stat[4] = (pbm >> 8) & 0xff;
  stat[5] = pbm & 0xff;
}
