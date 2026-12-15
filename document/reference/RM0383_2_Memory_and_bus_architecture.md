# 2 Memory and bus architecture

## 2.1 System architecture

In STM32F411xC/E, the main system consists of 32-bit multilayer AHB bus matrix that interconnects:

- Six masters:
<br>- Cortex®-M4 with FPU core I-bus, D-bus and S-bus
<br>- DMA1 memory bus
<br>- DMA2 memory bus
<br>- DMA2 peripheral bus
- Five slaves:
<br>- Internal Flash memory ICode bus
<br>- Internal Flash memory DCode bus
<br>- Main internal SRAM
<br>- AHB1 peripherals including AHB to APB bridges and APB peripherals
<br>- AHB2 peripherals

The bus matrix provides access from a master to a slave, enabling concurrent access and efficient operation even when several high-speed peripherals work simultaneously. This architecture is shown in [Figure 1](#XREF_44967__Figure_3__System_architecture_for_STM32F400CC_devices1).

<a id="XREF_44967__Figure_3__System_architecture_for_STM32F400CC_devices1"></a>

#### Figure 1. System architecture![](RM0383_153.svg)

1.STM32F411xC/E: 256 KBytes / 512KBytes Flash with 128 KBytes SRAM

### 2.1.1 I-bus

This bus connects the Instruction bus of the Cortex®-M4 with FPU core to the BusMatrix. This bus is used by the core to fetch instructions. The target of this bus is a memory containing code (internal flash memory/SRAM).

### 2.1.2 D-bus

This bus connects the databus of the Cortex®-M4 with FPU to the BusMatrix. This bus is used by the core for literal load and debug access. The target of this bus is a memory containing code or data (internal flash memory/SRAM).

### 2.1.3 S-bus

This bus connects the system bus of the Cortex®-M4 with FPU core to a BusMatrix. This bus is used to access data located in a peripheral or in SRAM. Instructions may also be fetched on this bus (less efficient than ICode). The targets of this bus are the internal SRAM1, the AHB1 peripherals including the APB peripherals and the AHB2 peripherals.

### 2.1.4 DMA memory bus

This bus connects the DMA memory bus master interface to the BusMatrix. It is used by the DMA to perform transfer to/from memories. The targets of this bus are data memories: internal Flash memory, internal SRAM and additionally for S4 the AHB1/AHB2 peripherals including the APB peripherals.

### 2.1.5 DMA peripheral bus

This bus connects the DMA peripheral master bus interface to the BusMatrix. This bus is used by the DMA to access AHB peripherals or to perform memory-to-memory transfers. The targets of this bus are the AHB and APB peripherals plus data memories: Flash memory and internal SRAM.

### 2.1.6 BusMatrix

The BusMatrix manages the access arbitration between masters. The arbitration uses a round-robin algorithm.

### 2.1.7 AHB/APB bridges (APB)

The two AHB/APB bridges, APB1 and APB2, provide full synchronous connections between the AHB and the two APB buses, allowing flexible selection of the peripheral frequency.

Refer to the device datasheets for more details on APB1 and APB2 maximum frequencies, and to [Table 1](#XREF_81633__Table_2__STM32F411xC/E_register_boundary_addresses%111) for the address mapping of AHB and APB peripherals.

After each device reset, all peripheral clocks are disabled (except for the SRAM and flash memory interface). Before using a peripheral you have to enable its clock in the RCC\_AHBxENR or RCC\_APBxENR register.

**Note:**

When a 16- or an 8-bit access is performed on an APB register, the access is transformed into a 32-bit access: the bridge duplicates the 16- or 8-bit data to feed the 32-bit vector.

## 2.2 Memory organization

Program memory, data memory, registers and I/O ports are organized within the same linear 4 Gbyte address space.

The bytes are coded in memory in little endian format. The lowest numbered byte in a word is considered the word’s least significant byte and the highest numbered byte, the word’s most significant.

For the detailed mapping of peripheral registers, please refer to the related chapters.

The addressable memory space is divided into 8 main blocks, each of 512 MB.

All the memory areas that are not allocated to on-chip memories and peripherals are considered “Reserved”). Refer to the memory map figure in the product datasheet.

## 2.3 Memory map

See the datasheet corresponding to your device for a comprehensive diagram of the memory map. [Table 1](#XREF_81633__Table_2__STM32F411xC/E_register_boundary_addresses%111) gives the boundary addresses of the peripherals available in STM32F411xC/E device.


<div align="center" data-conditional="tinymantastm32f411"><table class="TableTitle"><caption class="TableCap"><h4 class="TableCap" id="8816849">Table 1. <a id="addresses%111" name="XREF_81633__Table_2__STM32F411xC_E_register_boundary_addresses%111"></a><span data-keyref="RPN7">STM32F411xC/E</span> register boundary addresses</h4></caption><col width="166.82px"/><col width="126.56px"/><col width="41.88px"/><col width="279.38px"/><thead><tr height="28.00px"><th><p class="TableHeadC">Boundary address</p></th><th><p class="TableHeadC">Peripheral</p></th><th><p class="TableHeadC">Bus</p></th><th><p class="TableHeadC">Register map</p></th></tr></thead><tr height="37.33px"><td><p class="TableBodyL">0x5000 0000 - 0x5003 FFFF</p></td><td><p class="TableBodyC">USB OTG FS</p></td><td><p class="TableBodyL">AHB2</p></td><td><p class="TableBodyL"><a href="USB_on-the-go_full-speed_%28OTG_FS%29.htm#XREF_26651__1_5_5_OTG_register_map2" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 22.16.6: OTG_FS register map on page 749</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 6400 - 0x4002 67FF</p></td><td><p class="TableBodyC">DMA2</p></td><td rowspan="11"><p class="TableBodyL">AHB1</p></td><td rowspan="2"><p class="TableBodyL"><a href="DMA_controller_%28DMA%29.htm#XREF_15561__9_5_11_DMA_register_map3" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 9.5.11: DMA register map on page 198</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 6000 - 0x4002 63FF</p></td><td><p class="TableBodyC">DMA1</p></td></tr><tr height="37.33px"><td><p class="TableBodyL">0x4002 3C00 - 0x4002 3FFF</p></td><td><p class="TableBodyC">Flash interface register</p></td><td><p class="TableBodyL"><a href="Embedded_flash_memory_interface.htm#XREF_18765__3_8_Flash_interface_registers1" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 3.8: Flash interface registers on page 59</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 3800 - 0x4002 3BFF</p></td><td><p class="TableBodyC">RCC</p></td><td><p class="TableBodyL"><a href="Reset_and_clock_control_%28RCC%29_for_STM32F411xC__47_E.htm#XREF_42496__5_3_23_RCC_register_map4" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 6.3.22: RCC register map on page 137</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 3000 - 0x4002 33FF</p></td><td><p class="TableBodyC">CRC</p></td><td><p class="TableBodyL"><a href="CRC_calculation_unit.htm#XREF_98288__25_5_CRC_register_map5" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 4.4.4: CRC register map on page 69</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 1C00 - 0x4002 1FFF</p></td><td><p class="TableBodyC">GPIOH</p></td><td rowspan="6"><p class="TableBodyL"><a href="General-purpose_I__47_Os_%28GPIO%29.htm#XREF_69410__6_5_GPIO_register_maps6" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 8.4.11: GPIO register map on page 164</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 1000 - 0x4002 13FF</p></td><td><p class="TableBodyC">GPIOE</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 0C00 - 0x4002 0FFF</p></td><td><p class="TableBodyC">GPIOD</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 0800 - 0x4002 0BFF</p></td><td><p class="TableBodyC">GPIOC</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 0400 - 0x4002 07FF</p></td><td><p class="TableBodyC">GPIOB</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4002 0000 - 0x4002 03FF</p></td><td><p class="TableBodyC">GPIOA</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 5000 - 0x4001 53FFF</p></td><td><p class="TableBodyC">SPI5/I2S5</p></td><td rowspan="13"><p class="TableBodyC">APB2</p></td><td><p class="TableBodyL"><a href="Serial_peripheral_interface_%28SPI%29.htm#XREF_58304__22_5_10_SPI_register_map7" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 20.5.10: SPI register map on page 607</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 4800 - 0x4001 4BFF</p></td><td><p class="TableBodyC">TIM11</p></td><td rowspan="2"><p class="TableBodyL"><a href="General-purpose_timers_%28TIM9_to_TIM11%29.htm#XREF_49614__14_6_11_TIM13_14_register_map8" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 14.5.12: TIM10/11 register map on page 416</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 4400 - 0x4001 47FF</p></td><td><p class="TableBodyC">TIM10</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 4000 - 0x4001 43FF</p></td><td><p class="TableBodyC">TIM9</p></td><td><p class="TableBodyL"><a href="General-purpose_timers_%28TIM9_to_TIM11%29.htm#XREF_61037__15_5_14_TIM9_12_register_map8" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 14.4.13: TIM9 register map on page 406</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 3C00 - 0x4001 3FFF</p></td><td><p class="TableBodyC">EXTI</p></td><td><p class="TableBodyL"><a href="Interrupts_and_events.htm#XREF_61806__3_10_7_EXTIT_Register_Map9" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 10.3.7: EXTI register map on page 212</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 3800 - 0x4001 3BFF</p></td><td><p class="TableBodyC">SYSCFG</p></td><td><p class="TableBodyL"><a href="System_configuration_controller_%28SYSCFG%29.htm#XREF_96250__1_10_AFIO_register_mapping10" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 7.2.8: SYSCFG register map</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 3400 - 0x4001 37FF</p></td><td><p class="TableBodyC">SPI4/I2S4</p></td><td rowspan="2"><p class="TableBodyL"><a href="Serial_peripheral_interface_%28SPI%29.htm#XREF_58304__22_5_10_SPI_register_map7" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 20.5.10: SPI register map on page 607</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 3000 - 0x4001 33FF</p></td><td><p class="TableBodyC">SPI1/I2S1</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 2C00 - 0x4001 2FFF</p></td><td><p class="TableBodyC">SDIO</p></td><td><p class="TableBodyL"><a href="Secure_digital_input__47_output_interface_%28SDIO%29.htm#XREF_91289__26_8_SDI_Register_map11" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 21.9.16: SDIO register map on page 662</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 2000 - 0x4001 23FF</p></td><td><p class="TableBodyC">ADC1</p></td><td><p class="TableBodyL"><a href="Analog-to-digital_converter_%28ADC%29.htm#XREF_89827__10_13_18_ADC_register_map12" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 11.12.16: ADC register map on page 240</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 1400 - 0x4001 17FF</p></td><td><p class="TableBodyC">USART6</p></td><td rowspan="2"><p class="TableBodyL"><a href="Universal_synchronous_asynchronous_receiver_transmitter_%28USART%29.htm#XREF_98152__16_6_USART_register_map13" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 19.6.8: USART register map on page 554</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 1000 - 0x4001 13FF</p></td><td><p class="TableBodyC">USART1</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4001 0000 - 0x4001 03FF</p></td><td><p class="TableBodyC">TIM1</p></td><td><p class="TableBodyL"><a href="Advanced-control_timer_%28TIM1%29.htm#XREF_73839__12_6_PWM_register_map14" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 12.4.21: TIM1 register map on page 311</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 7000 - 0x4000 73FF</p></td><td><p class="TableBodyC">PWR</p></td><td rowspan="16"><p class="TableBodyL">APB1</p></td><td><p class="TableBodyL"><a href="Power_controller_%28PWR%29.htm#XREF_37914__2_5_PWR_register_map15" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 5.5: PWR register map on page 89</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 5C00 - 0x4000 5FFF</p></td><td><p class="TableBodyC">I2C3</p></td><td rowspan="3"><p class="TableBodyL"><a href="Inter-integrated_circuit_%28I2C%29_interface.htm#XREF_62789__14_7_I2C_register_map16" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 18.6.11: I2C register map on page 501</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 5800 - 0x4000 5BFF</p></td><td><p class="TableBodyC">I2C2</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 5400 - 0x4000 57FF</p></td><td><p class="TableBodyC">I2C1</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 4400 - 0x4000 47FF</p></td><td><p class="TableBodyC">USART2</p></td><td><p class="TableBodyL"><a href="Universal_synchronous_asynchronous_receiver_transmitter_%28USART%29.htm#XREF_98152__16_6_USART_register_map13" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 19.6.8: USART register map on page 554</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 4000 - 0x4000 43FF</p></td><td><p class="TableBodyC">I2S3ext</p></td><td rowspan="4"><p class="TableBodyL"><a href="Serial_peripheral_interface_%28SPI%29.htm#XREF_58304__22_5_10_SPI_register_map7" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 20.5.10: SPI register map on page 607</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 3C00 - 0x4000 3FFF</p></td><td><p class="TableBodyC">SPI3 / I2S3</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 3800 - 0x4000 3BFF</p></td><td><p class="TableBodyC">SPI2 / I2S2</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 3400 - 0x4000 37FF</p></td><td><p class="TableBodyC">I2S2ext</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 3000 - 0x4000 33FF</p></td><td><p class="TableBodyC">IWDG</p></td><td><p class="TableBodyL"><a href="Independent_watchdog_%28IWDG%29.htm#XREF_73225__10_3_IWDG_register_map17" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 15.4.5: IWDG register map on page 422</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 2C00 - 0x4000 2FFF</p></td><td><p class="TableBodyC">WWDG</p></td><td><p class="TableBodyL"><a href="Window_watchdog_%28WWDG%29.htm#XREF_73225__10_3_IWDG_register_map18" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 16.6.4: WWDG register map on page 429</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 2800 - 0x4000 2BFF</p></td><td><p class="TableBodyC">RTC &amp; BKP Registers</p></td><td><p class="TableBodyL"><a href="Real-time_clock_%28RTC%29.htm#XREF_63721__17_7_Register_map19" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 17.6.21: RTC register map on page 467</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 0C00 - 0x4000 0FFF</p></td><td><p class="TableBodyC">TIM5</p></td><td rowspan="4"><p class="TableBodyL"><a href="General-purpose_timers_%28TIM2_to_TIM5%29.htm#XREF_50286__11_6_TIM_register_map20" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 9.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Section 13.4.21: TIMx register map on page 370</a></p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 0800 - 0x4000 0BFF</p></td><td><p class="TableBodyC">TIM4</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 0400 - 0x4000 07FF</p></td><td><p class="TableBodyC">TIM3</p></td></tr><tr height="22.67px"><td><p class="TableBodyL">0x4000 0000 - 0x4000 03FF</p></td><td><p class="TableBodyC">TIM2</p></td></tr></table></div>


### 2.3.1 Embedded SRAM

STM32F411xC/E devices feature 128 Kbytes of system SRAM.

The embedded SRAM can be accessed as bytes, half-words (16 bits) or full words (32 bits). Read and write operations are performed at CPU speed with 0 wait state.

The CPU can access the embedded SRAM1 through the System bus or through the I-Code/D-Code buses when boot from SRAM is selected or when physical remap is selected ([Section 7.2.1: SYSCFG memory remap register (SYSCFG\_MEMRMP)](RM0383_7_System_configuration_controller_SYSCFG.md#XREF_97000__2_1_1_SYSCFG_memory_remap_register_(SYSCFG_MEMRMP)10) in the SYSCFG controller). To get the max performance on SRAM execution, physical remap should be selected (boot or software selection).

### 2.3.2 Flash memory overview

The flash memory interface manages CPU AHB I-Code and D-Code accesses to the flash memory. It implements the erase and program flash memory operations and the read and write protection mechanisms. It accelerates code execution with a system of instruction prefetch and cache lines.

The flash memory is organized as follows:

- A main memory block divided into sectors.
- System memory from which the device boots in System memory boot mode
- 512 OTP (one-time programmable) bytes for user data.
- Option bytes to configure read and write protection, BOR level, watchdog software/hardware and reset when the device is in Standby or Stop mode.

Refer to [Section 3: Embedded flash memory interface](RM0383_3_Embedded_flash_memory_interface.md#XREF_84784__16_Analog_digital_converter_(ADC)1) for more details.

### 2.3.3 Bit banding

The Cortex®-M4 with FPU memory map includes two bit-band regions. These regions map each word in an alias region of memory to a bit in a bit-band region of memory. Writing to a word in the alias region has the same effect as a read-modify-write operation on the targeted bit in the bit-band region.

In the STM32F4xx devices both the peripheral registers and the SRAM are mapped to a bit-band region, so that single bit-band write and read operations are allowed. The operations are only available for Cortex®-M4 with FPU accesses, and not from other bus masters (e.g. DMA).

A mapping formula shows how to reference each word in the alias region to a corresponding bit in the bit-band region. The mapping formula is:

bit\_word\_addr = bit\_band\_base + (byte\_offset x 32) + (bit\_number × 4)

where:

<br>- bit\_word\_addr is the address of the word in the alias memory region that maps to the targeted bit
<br>- bit\_band\_base is the starting address of the alias region
<br>- byte\_offset is the number of the byte in the bit-band region that contains the targeted bit
<br>- bit\_number is the bit position (0-7) of the targeted bit

#### Example

The following example shows how to map bit 2 of the byte located at SRAM address 0x20000300 to the alias region:

0x22006008 = 0x22000000 + (0x300\*32) + (2\*4)

Writing to address 0x22006008 has the same effect as a read-modify-write operation on bit 2 of the byte at SRAM address 0x20000300.

Reading address 0x22006008 returns the value (0x01 or 0x00) of bit 2 of the byte at SRAM address 0x20000300 (0x01: bit set; 0x00: bit reset).

For more information on bit-banding, please refer to the Cortex®-M4 with FPU programming manual (see [Related documents on page 1](RM0368_Cover_1Col.md#XREF_40607__Related_documents)).

## 2.4 Boot configuration

Due to its fixed memory map, the code area starts from address 0x0000 0000 (accessed through the ICode/DCode buses) while the data area (SRAM) starts from address 0x2000 0000 (accessed through the system bus). The Cortex®-M4 with FPU CPU always fetches the reset vector on the ICode bus, which implies to have the boot space available only in the code area (typically, flash memory). STM32F4xx microcontrollers implement a special mechanism to be able to boot from other memories (like the internal SRAM).

In the STM32F4xx, three different boot modes can be selected through the BOOT[1:0] pins as shown in [Table 2](#XREF_72711__Table_6__Boot_modes1).

 


<div align="center"><table class="TableTitle"><caption class="TableTitle"><h4 class="TableCap" id="1074685">Table 2. <a id="modes1" name="XREF_72711__Table_6__Boot_modes1">Boot modes</a></h4></caption><col width="75.39px"/><col width="77.81px"/><col width="115.75px"/><col width="269.43px"/><thead><tr height="28.00px"><th colspan="2" style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableHeadC"><a id="1074693" name="12_TableHeadC_1074693"></a>Boot mode selection pins</p></th><th rowspan="2" style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:1.5pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableHeadC">Boot mode</p></th><th rowspan="2" style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:1.5pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableHeadC">Aliasing</p></th></tr><tr height="28.00px"><th style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:1.5pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableHeadC">BOOT1</p></th><th style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:1.5pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableHeadC">BOOT0</p></th></tr></thead><tr height="22.67px"><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:1.5pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyC">x</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:1.5pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyC">0</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:1.5pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyL">Main flash memory</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:1.5pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyL">Main flash memory is selected as the boot space</p></td></tr><tr height="22.67px"><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyC">0</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyC">1</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyL">System memory</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyL">System memory is selected as the boot space</p></td></tr><tr height="22.67px"><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyC">1</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyC">1</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyL">Embedded SRAM</p></td><td style="border-left-width:0.299988pt;border-left-style:solid;border-left-color:#000000;border-bottom-width:0.299988pt;border-bottom-style:solid;border-bottom-color:#000000;border-right-width:0.299988pt;border-right-style:solid;border-right-color:#000000;border-top-width:0.299988pt;border-top-style:solid;border-top-color:#000000;"><p class="TableBodyL">Embedded SRAM is selected as the boot space</p></td></tr></table></div>


The values on the BOOT pins are latched on the 4th rising edge of SYSCLK after a reset. It is up to the user to set the BOOT1 and BOOT0 pins after reset to select the required boot mode.

BOOT0 is a dedicated pin while BOOT1 is shared with a GPIO pin. Once BOOT1 has been sampled, the corresponding GPIO pin is free and can be used for other purposes.

The BOOT pins are also resampled when the device exits the Standby mode. Consequently, they must be kept in the required Boot mode configuration when the device is in the Standby mode. After this startup delay is over, the CPU fetches the top-of-stack value from address 0x0000 0000, then starts code execution from the boot memory starting from 0x0000 0004.

**Note:**

When the device boots from SRAM, in the application initialization code, you have to relocate the vector table in SRAM using the NVIC exception table and the offset register.

#### Embedded bootloader

The embedded bootloader mode is used to reprogram the flash memory using one of the following serial interfaces:

- USART1 (PA9/PA10)
- USART2 (PD5/PD6)
- I2C1 (PB6/PB7)
- I2C2 (PB10/PB3)
- I2C3 (PA8/PB4)
- SPI1 (PA4/PA5/PA6/PA7)
- SPI2 (PB12/PB13/PB14/PB15)
- SPI3 (PA15/PC10/PC11/PC12)
- USB OTG FS (PA11/12) in Device mode (DFU: device firmware upgrade).

The USART peripherals operate at the internal 16 MHz oscillator (HSI) frequency, while the USB OTG FS require an external clock (HSE) multiple of 1 MHz (ranging from 4 to 26 MHz).

The embedded bootloader code is located in system memory. It is programmed by ST during production. For additional information, refer to application note AN2606.

#### Physical remap in STM32F411xC/E

Once the boot pins are selected, the application software can modify the memory accessible in the code area (in this way the code can be executed through the ICode bus in place of the System bus). This modification is performed by programming the [Section 7.2.1: SYSCFG memory remap register (SYSCFG\_MEMRMP)](RM0383_7_System_configuration_controller_SYSCFG.md#XREF_97000__2_1_1_SYSCFG_memory_remap_register_(SYSCFG_MEMRMP)10) in the SYSCFG controller.

The following memories can thus be remapped:

- Main Flash memory
- System memory
- Embedded SRAM1


<div align="center"><table class="TableTitle"><caption class="TableCap"><h4 class="TableCap" id="8818199">Table 3. <a id="STM32F401xD1" name="XREF_62922__Table_5__Memory_mapping_vs__Boot_mode_physical_remap_in_STM32F401xD1">Memory mapping vs. Boot mode/physical remap in </a><span data-conditional="tinymantastm32f411"><span data-keyref="RPN7">STM32F411xC/E</span></span></h4></caption><col width="178.92px"/><col width="130.71px"/><col width="117.35px"/><col width="111.59px"/><thead><tr height="42.67px"><th><p class="TableHeadC"><a id="8818207" name="12_TableHeadC_8818207"></a>Addresses</p></th><th><p class="TableHeadC">Boot/Remap in main Flash memory</p></th><th><p class="TableHeadC">Boot/Remap in embedded SRAM</p></th><th><p class="TableHeadC">Boot/Remap in System memory</p></th></tr></thead><tr height="22.67px"><td><p class="TableBodyC">0x2000 0000 - 0x2002 0000</p></td><td><p class="TableBodyC">SRAM1 (128 KB)</p></td><td><p class="TableBodyC">SRAM1 (128KB)</p></td><td><p class="TableBodyC">SRAM1 (128KB)</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">0x1FFF 0000 - 0x1FFF 77FF</p></td><td><p class="TableBodyC">System memory</p></td><td><p class="TableBodyC">System memory</p></td><td><p class="TableBodyC">System memory</p></td></tr><tr height="22.67px"><td style="background-color:#e5e5e5;"><p class="TableBodyC">0x0808 0000 - 0x1FFE FFFF</p></td><td style="background-color:#e5e5e5;"><p class="TableBodyC">Reserved</p></td><td style="background-color:#e5e5e5;"><p class="TableBodyC">Reserved</p></td><td style="background-color:#e5e5e5;"><p class="TableBodyC">Reserved</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">0x0800 0000 - 0x0807 FFFF</p></td><td><p class="TableBodyC">Flash memory</p></td><td><p class="TableBodyC">Flash memory</p></td><td><p class="TableBodyC">Flash memory</p></td></tr><tr height="22.67px"><td style="background-color:#e5e5e5;"><p class="TableBodyC">0x0400 000 - 0x07FF FFFF</p></td><td style="background-color:#e5e5e5;"><p class="TableBodyC">Reserved</p></td><td style="background-color:#e5e5e5;"><p class="TableBodyC">Reserved</p></td><td style="background-color:#e5e5e5;"><p class="TableBodyC">Reserved</p></td></tr><tr height="37.33px"><td><p class="TableBodyC">0x0000 0000 - 0x0007 FFFF<a id="1" name="RM0090%20RM0368%20RM0383%20Body_Documentation%20conventions_FTB_1"></a><a href="#RM0090%20RM0368%20RM0383%20Body_Documentation%20conventions_FTH_1"><sup>1</sup></a></p></td><td><p class="TableBodyC">Flash (512 KB) Aliased</p></td><td><p class="TableBodyC">SRAM1 (128 KB) Aliased</p></td><td><p class="TableBodyC">System memory (30 KB) Aliased</p></td></tr></table><div class="Table_FootNotes"><p class="TableFootnote"><a id="1" name="RM0090%20RM0368%20RM0383%20Body_Documentation%20conventions_FTH_1"></a><a href="#RM0090%20RM0368%20RM0383%20Body_Documentation%20conventions_FTB_1">1.</a>Even when aliased in the boot memory space, the related memory is still accessible at its original memory space.</p></div></div>

