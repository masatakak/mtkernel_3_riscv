################################################################################
# micro T-Kernel 3.00  makefile
################################################################################

OBJS += \
./mtkernel_3/kernel/sysdepend/qemu_riscv/cpu_clock.o \
./mtkernel_3/kernel/sysdepend/qemu_riscv/hw_setting.o \
./mtkernel_3/kernel/sysdepend/qemu_riscv/devinit.o \
./mtkernel_3/kernel/sysdepend/qemu_riscv/power_save.o

C_DEPS += \
./mtkernel_3/kernel/sysdepend/qemu_riscv/cpu_clock.d \
./mtkernel_3/kernel/sysdepend/qemu_riscv/hw_setting.d \
./mtkernel_3/kernel/sysdepend/qemu_riscv/devinit.d \
./mtkernel_3/kernel/sysdepend/qemu_riscv/power_save.d


mtkernel_3/kernel/sysdepend/qemu_riscv/%.o: ../kernel/sysdepend/qemu_riscv/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
