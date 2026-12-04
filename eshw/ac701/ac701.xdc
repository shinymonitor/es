## AC701 (XC7A200T-2FBG676C) constraints for ac701_top
##
## Pins: UG952 tables, cross-checked against two working AC701 designs
## (analogdevicesinc/hdl projects/common/ac701 and hdl/constraints board/AC701).

## --- 200 MHz system clock (SiT9102), bank 34 ---
## Bank 34 is the 1.5 V DDR3 bank (CPU_RESET below is LVCMOS15 in the same bank), so the pair is DIFF_SSTL15.
## UG952's own listing uses LVDS_25, which Vivado also accepts as an input in a 1.5 V bank.
set_property -dict {PACKAGE_PIN R3 IOSTANDARD DIFF_SSTL15} [get_ports sysclk_p]
set_property -dict {PACKAGE_PIN P3 IOSTANDARD DIFF_SSTL15} [get_ports sysclk_n]
create_clock -period 5.000 -name sysclk [get_ports sysclk_p]

## The MMCM output (50 MHz), the free running BUFG (clk) and the gated BUFGCE (mcu_clk) are derived by Vivado.
## clk and mcu_clk come from the same MMCM output, so paths between io and mcu are timed as synchronous.

## --- CPU_RESET push button (SW8), active high, bank 34 ---
set_property -dict {PACKAGE_PIN U4 IOSTANDARD LVCMOS15} [get_ports cpu_reset]

## --- USB UART (CP2103, U44), bank 13, 1.8 V ---
## Net names are from the CP2103's side: USB_UART_TX is its TXD, so it is the FPGA input.
set_property -dict {PACKAGE_PIN T19 IOSTANDARD LVCMOS18} [get_ports uart_rxd]   ;# USB_UART_TX, CP2103 -> FPGA
set_property -dict {PACKAGE_PIN U19 IOSTANDARD LVCMOS18} [get_ports uart_txd]   ;# USB_UART_RX, FPGA -> CP2103

## --- user LEDs DS2..DS5 (GPIO_LED_0..3), active high, 3.3 V ---
set_property -dict {PACKAGE_PIN M26 IOSTANDARD LVCMOS33} [get_ports {led[0]}]
set_property -dict {PACKAGE_PIN T24 IOSTANDARD LVCMOS33} [get_ports {led[1]}]
set_property -dict {PACKAGE_PIN T25 IOSTANDARD LVCMOS33} [get_ports {led[2]}]
set_property -dict {PACKAGE_PIN R26 IOSTANDARD LVCMOS33} [get_ports {led[3]}]

## --- asynchronous I/O ---
## The button and the UART input go through 2-3 flop synchronizers (rst_q, rx_sync).
## The UART output comes straight from a flop (tx_shift[0]) and is far slower than any I/O timing.
## The LEDs are status only.
set_false_path -from [get_ports cpu_reset]
set_false_path -from [get_ports uart_rxd]
set_false_path -to   [get_ports uart_txd]
set_false_path -to   [get_ports {led[*]}]

## keep the synchronizer flops together and out of retiming
set_property ASYNC_REG TRUE [get_cells -hierarchical -filter {NAME =~ *rx_sync_reg*}]
set_property ASYNC_REG TRUE [get_cells -hierarchical -filter {NAME =~ *rst_q_reg*}]

## --- configuration ---
## Set these from UG952 (configuration bank 0 voltage) to silence the CFGBVS DRC warning:
# set_property CFGBVS VCCO [current_design]
# set_property CONFIG_VOLTAGE 3.3 [current_design]
