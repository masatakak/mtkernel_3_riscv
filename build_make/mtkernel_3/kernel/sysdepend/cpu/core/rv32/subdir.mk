################################################################################
# micro T-Kernel 3.00  makefile
################################################################################

S_UPPER_DEPS += \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/reset_hdl.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/dispatch.d

C_DEPS += \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/reset_main.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/cpu_cntl.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/interrupt.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/exc_hdl.d

OBJS += \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/reset_hdl.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/dispatch.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/reset_main.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/cpu_cntl.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/interrupt.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32/exc_hdl.o

mtkernel_3/kernel/sysdepend/cpu/core/rv32/%.o: ../kernel/sysdepend/cpu/core/rv32/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mtkernel_3/kernel/sysdepend/cpu/core/rv32/%.o: ../kernel/sysdepend/cpu/core/rv32/%.S
	@echo 'Building file: $<'
	$(AS) $(ASFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
