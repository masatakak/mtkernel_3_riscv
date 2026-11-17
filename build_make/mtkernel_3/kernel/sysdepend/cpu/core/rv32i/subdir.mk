################################################################################
# micro T-Kernel 3.00.07  makefile — kernel/sysdepend/cpu/core/rv32i
################################################################################

S_UPPER_SRCS += \
../mtkernel_3/kernel/sysdepend/cpu/core/rv32i/dispatch.S \
../mtkernel_3/kernel/sysdepend/cpu/core/rv32i/reset_hdl.S \
../mtkernel_3/kernel/sysdepend/cpu/core/rv32i/svc_hook.S

OBJS += \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/dispatch.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/reset_hdl.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/svc_hook.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/cpu_cntl.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/interrupt.o \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/exc_hdr.o

S_UPPER_DEPS += \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/dispatch.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/reset_hdl.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/svc_hook.d

C_DEPS += \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/cpu_cntl.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/interrupt.d \
./mtkernel_3/kernel/sysdepend/cpu/core/rv32i/exc_hdr.d


mtkernel_3/kernel/sysdepend/cpu/core/rv32i/%.o: ../kernel/sysdepend/cpu/core/rv32i/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

mtkernel_3/kernel/sysdepend/cpu/core/rv32i/%.o: ../kernel/sysdepend/cpu/core/rv32i/%.S
	@echo 'Building file: $<'
	$(AS) $(ASFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
