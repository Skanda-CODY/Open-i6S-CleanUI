/*
 This project is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 Multiprotocol is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with Multiprotocol.  If not, see <http://www.gnu.org/licenses/>.
 */
// Original FlySky AFHDS protocol (8 channels, one way, no telemetry).
// Ported from FlySky_a7105.ino of the DIY-Multiprotocol-TX-Module.
#include "iface_a7105.h"
#include "opentx.h"

#define AFHDS1_TXPACKET_SIZE 21
#define AFHDS1_CHANNELS      8
#define AFHDS1_BIND_CHANNEL  0x01

// Multiprotocol FLYSKY_A7105_regs, except 0B/0C which follow this board's
// wiring: GIO1 is the SPI data output (needed to read registers), GIO2 is WTR.
static const uint8_t AFHDS1_A7105_regs[] = {
  0xff, 0x42, 0x00, 0x14, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x19, 0x01, 0x05, 0x00, 0x50, // 00 - 0f
  0x9e, 0x4b, 0x00, 0x02, 0x16, 0x2b, 0x12, 0x00, 0x62, 0x80, 0x80, 0x00, 0x0a, 0x32, 0xc3, 0x0f, // 10 - 1f
  0x13, 0xc3, 0x00, 0xff, 0x00, 0x00, 0x3b, 0x00, 0x17, 0x47, 0x80, 0x03, 0x01, 0x45, 0x18, 0x00, // 20 - 2f
  0x01, 0x0f // 30 - 31
};

static const uint8_t AFHDS1_tx_channels[8][4] = {
  { 0x12, 0x34, 0x56, 0x78 },
  { 0x18, 0x27, 0x36, 0x45 },
  { 0x41, 0x82, 0x36, 0x57 },
  { 0x84, 0x13, 0x65, 0x72 },
  { 0x87, 0x64, 0x15, 0x32 },
  { 0x76, 0x84, 0x13, 0x52 },
  { 0x71, 0x62, 0x84, 0x35 },
  { 0x71, 0x86, 0x43, 0x52 }
};

static uint8_t currentRxNum;

// Transmitter ID and hop table. The RxNum is part of the ID, so a receiver
// only answers to the RxNum it was bound with.
static void AFHDS1_set_id(uint8_t rxNum)
{
  currentRxNum = rxNum;
  ID.MProtocol_id = GetUIDHash() + rxNum;

  // Offsets above 9 do not work with some receivers
  if (ID.rx_tx_addr[0] >= 0xA0)
    ID.rx_tx_addr[0] -= 0x70;

  uint8_t chanrow = ID.rx_tx_addr[0] & 0x0F;
  uint8_t chanoffset = ID.rx_tx_addr[0] >> 4;
  for (uint8_t i = 0; i < 16; i++) {
    uint8_t ch = AFHDS1_tx_channels[chanrow >> 1][i >> 2];
    if (i & 0x02)
      ch &= 0x0F;
    else
      ch >>= 4;
    ch *= 10;
    if (i & 0x01)
      ch += 80;
    hopping_frequency[(chanrow & 1) ? 15 - i : i] = ch - chanoffset;
  }
}

// Called every AFHDS1_PERIOD from the internal module timer interrupt
void AFHDS1_callback()
{
  uint8_t packet[AFHDS1_TXPACKET_SIZE];
  uint8_t channel;

  uint8_t rxNum = g_model.header.modelId[INTERNAL_MODULE];
  if (rxNum != currentRxNum)
    AFHDS1_set_id(rxNum);

  // The receiver never answers: bind packets are sent for as long as the
  // user keeps [Bind] active.
  if (moduleState[INTERNAL_MODULE].mode == MODULE_MODE_BIND) {
    BIND_IN_PROGRESS;
    packet[0] = 0xaa;
    channel = AFHDS1_BIND_CHANNEL;
  }
  else {
    BIND_DONE;
    packet[0] = 0x55;
    channel = hopping_frequency[hopping_frequency_no];
  }

  if (moduleState[INTERNAL_MODULE].mode == MODULE_MODE_RANGECHECK)
    RANGE_FLAG_on;
  else
    RANGE_FLAG_off;

  memcpy(&packet[1], ID.rx_tx_addr, 4);
  for (uint8_t ch = 0; ch < AFHDS1_CHANNELS; ch++) {
    uint16_t value = limit<int16_t>(860, channelOutputs[ch] / 2 + PPM_CH_CENTER(ch), 2140);
    packet[5 + ch * 2] = value & 0xFF;
    packet[6 + ch * 2] = value >> 8;
  }

  A7105_SetPower();
  // Skipped once per hop cycle, so that each frequency uses both antennas in turn
  if (hopping_frequency_no)
    A7105_AntSwitch();
  A7105_WriteData(packet, AFHDS1_TXPACKET_SIZE, channel);
  hopping_frequency_no = (hopping_frequency_no + 1) & 0x0F;
  packet_count++;
}

void AFHDS1_init()
{
  DisableGIO(); // transmit only, the AFHDS2A end of packet interrupt is not used
  AFHDS1_set_id(g_model.header.modelId[INTERNAL_MODULE]);
  hopping_frequency_no = 0;
  packet_count = 0;
  BIND_STOP;
  BIND_DONE;
  RANGE_FLAG_off;
  prev_power = 0xFD; // the reset below clears the power register
  A7105_Reset();
  A7105_Init(AFHDS1_A7105_regs);
  A7105_WriteReg(A7105_25_VCO_SBCAL_I, 0x08);
}
