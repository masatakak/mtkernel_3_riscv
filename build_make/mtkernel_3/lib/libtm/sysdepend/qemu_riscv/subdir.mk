################################################################################
# micro T-Kernel 3.00  makefile
################################################################################

OBJS += \
./mtkernel_3/lib/libtm/sysdepend/qemu_riscv/tm_com.o

C_DEPS += \
./mtkernel_3/lib/libtm/sysdepend/qemu_riscv/tm_com.d

mtkernel_3/lib/libtm/sysdepend/qemu_riscv/%.o: ../lib/libtm/sysdepend/qemu_riscv/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
